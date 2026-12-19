// Copyright Epic Games, Inc. All Rights Reserved.

#include "Ship/ShipPlank.h"
#include "Character/SailorCharacterBase.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/CrazySailorsGameState.h"
#include "Core/CrazySailorsTuningDataAsset.h"
#include "Core/ECrazySailorsTypes.h"
#include "CrazySailorsDuel.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "Net/UnrealNetwork.h"
#include "Ship/ShipActor.h"
#include "Ship/ShipHullComponent.h"

AShipPlank::AShipPlank()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	SetReplicateMovement(false);

	PlankRoot = CreateDefaultSubobject<USceneComponent>(TEXT("PlankRoot"));
	RootComponent = PlankRoot;

	PlankMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PlankMesh"));
	PlankMesh->SetupAttachment(PlankRoot);

	InteractBounds = CreateDefaultSubobject<UBoxComponent>(TEXT("InteractBounds"));
	InteractBounds->SetupAttachment(PlankRoot);
	InteractBounds->SetBoxExtent(FVector(60.f, 20.f, 60.f));
	InteractBounds->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	InteractBounds->SetCollisionResponseToAllChannels(ECR_Ignore);
	InteractBounds->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
}

void AShipPlank::BeginPlay()
{
	Super::BeginPlay();

	if (AssignedShip)
	{
		OwningShip = AssignedShip;
	}
	else if (AShipActor* ParentShip = Cast<AShipActor>(GetAttachParentActor()))
	{
		OwningShip = ParentShip;
	}

	if (HasAuthority())
	{
		MaxPlankHP = FMath::Max(1.f, MaxPlankHP);
		PlankHP = bIsBroken ? 0.f : MaxPlankHP;
	}

	OnRep_IsBroken();
}

void AShipPlank::SetOwningShip(AShipActor* InShip)
{
	OwningShip = InShip;
}

AShipActor* AShipPlank::GetOwningShip() const
{
	return OwningShip.Get();
}

bool AShipPlank::IsDamaged() const
{
	return bIsBroken || PlankHP < (MaxPlankHP - KINDA_SMALL_NUMBER);
}

void AShipPlank::SetActiveRepairer(ASailorCharacterBase* InRepairer)
{
	if (!HasAuthority())
	{
		return;
	}

	ActiveRepairer = InRepairer;
}

void AShipPlank::ClearActiveRepairer(ASailorCharacterBase* InRepairer)
{
	if (!HasAuthority())
	{
		return;
	}

	if (!InRepairer || !ActiveRepairer.IsValid() || ActiveRepairer.Get() == InRepairer)
	{
		ActiveRepairer.Reset();
	}
}

ASailorCharacterBase* AShipPlank::GetActiveRepairer() const
{
	return ActiveRepairer.Get();
}

void AShipPlank::DamagePlank(float RawDamage)
{
	if (!HasAuthority() || RawDamage <= 0.f)
	{
		return;
	}

	float FinalDamage = RawDamage;

	// TODO(SUMIT_PILOT_GATE): Implement 1.5x Punish Interrupt when a Shipwright is actively repairing this plank:
	//   - Available variables / helpers:
	//       ActiveRepairer (TWeakObjectPtr<ASailorCharacterBase>)
	//       GetRepairInterruptPunishMultiplier() (float from DA_DuelTuning, default 1.5f)
	//       GetRepairInterruptStunDuration() (float from DA_DuelTuning, default 1.0f)
	//   - Steps:
	//       if (ActiveRepairer.IsValid() && ActiveRepairer->IsRepairing())
	//       {
	//           FinalDamage = RawDamage * GetRepairInterruptPunishMultiplier();
	//           ActiveRepairer->InterruptRepair(GetRepairInterruptStunDuration());
	//           ClearActiveRepairer(ActiveRepairer.Get());
	//           NetMulticast_PlayPunishInterruptFX();
	//       }

	if (ActiveRepairer.IsValid())
	{
		ASailorCharacterBase* Repairer = ActiveRepairer.Get();
		if (Repairer && Repairer->IsRepairing())
		{
			FinalDamage = RawDamage * GetRepairInterruptPunishMultiplier();
			const float StunDuration = GetRepairInterruptStunDuration();
			ClearActiveRepairer(Repairer);
			Repairer->InterruptRepair(StunDuration);
			NetMulticast_PlayPunishInterruptFX();
		}
		else
		{
			ClearActiveRepairer(Repairer);
		}
	}

	PlankHP = FMath::Max(0.f, PlankHP - FinalDamage);

	if (PlankHP <= 0.f && !bIsBroken)
	{
		bIsBroken = true;
		OnRep_IsBroken();
	}

	if (AShipActor* Ship = OwningShip.Get())
	{
		Ship->ApplyShipHit(FinalDamage);
	}
}

void AShipPlank::RepairPlank(float RestoreAmount)
{
	if (!HasAuthority() || RestoreAmount <= 0.f)
	{
		return;
	}

	AShipActor* Ship = OwningShip.Get();
	UShipHullComponent* Hull = Ship ? Ship->GetHullComponent() : nullptr;
	if (Hull && Hull->IsSunk())
	{
		return;
	}

	const float ClampedMaxHP = FMath::Max(1.f, MaxPlankHP);
	const float PreviousHP = PlankHP;
	PlankHP = FMath::Clamp(PlankHP + RestoreAmount, 0.f, ClampedMaxHP);

	if (bIsBroken && PlankHP > 0.f)
	{
		bIsBroken = false;
		OnRep_IsBroken();
	}

	UE_LOG(LogCrazySailorsDuel, Log, TEXT("[ShipPlank] %s repaired +%.1f -> PlankHP %.1f -> %.1f / %.1f (Broken=%s)"),
		*GetName(),
		RestoreAmount,
		PreviousHP,
		PlankHP,
		ClampedMaxHP,
		bIsBroken ? TEXT("true") : TEXT("false"));

	if (Hull)
	{
		Hull->ApplyPlankRepair(RestoreAmount);
	}
}

void AShipPlank::NetMulticast_PlayPunishInterruptFX_Implementation()
{
	UE_LOG(LogCrazySailorsDuel, Warning, TEXT("[ShipPlank] %s: 1.5x PUNISH INTERRUPT!"), *GetName());

#if !UE_BUILD_SHIPPING
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 3.0f, FColor::Red, TEXT("1.5x PUNISH INTERRUPT!"));
	}
#endif

	BP_OnPunishInterruptFX();
}

void AShipPlank::OnRep_IsBroken()
{
	if (PlankMesh)
	{
		PlankMesh->SetVisibility(!bIsBroken, true);
		PlankMesh->SetCollisionEnabled(bIsBroken ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryAndPhysics);
	}
}

FText AShipPlank::GetInteractPrompt_Implementation(ACharacter* Interactor) const
{
	const ASailorCharacterBase* Sailor = Cast<ASailorCharacterBase>(Interactor);
	const AShipActor* Ship = OwningShip.Get();
	if (!Sailor || !Ship || Ship->GetShipTeam() == ESailorTeam::None)
	{
		return FText::GetEmpty();
	}

	if (const UShipHullComponent* Hull = Ship->GetHullComponent())
	{
		if (Hull->IsSunk())
		{
			return FText::GetEmpty();
		}
	}

	if (Sailor->GetSailorTeam() != Ship->GetShipTeam() || !IsDamaged())
	{
		return FText::GetEmpty();
	}

	if (Sailor->GetSailorRole() != ESailorRole::Shipwright)
	{
		return NSLOCTEXT("ShipPlank", "ShipwrightOnlyPrompt", "Shipwright Only");
	}

	if (Sailor->IsStunned())
	{
		return FText::GetEmpty();
	}

	const float RoundedPlankHP = FMath::Max(0.f, FMath::RoundToFloat(PlankHP));
	const float RoundedMaxPlankHP = FMath::Max(1.f, FMath::RoundToFloat(MaxPlankHP));

	if (Sailor->IsRepairing())
	{
		return FText::FromString(FString::Printf(
			TEXT("Repairing... (%.0f/%.0f HP) [E] Cancel"),
			RoundedPlankHP,
			RoundedMaxPlankHP));
	}

	return FText::FromString(FString::Printf(
		TEXT("Press [E] to Hammer Repair (%.0f/%.0f HP)"),
		RoundedPlankHP,
		RoundedMaxPlankHP));
}

bool AShipPlank::CanInteract_Implementation(ACharacter* Interactor) const
{
	const ASailorCharacterBase* Sailor = Cast<ASailorCharacterBase>(Interactor);
	const AShipActor* Ship = OwningShip.Get();
	if (!Sailor || !Ship || Ship->GetShipTeam() == ESailorTeam::None)
	{
		return false;
	}

	if (const UShipHullComponent* Hull = Ship->GetHullComponent())
	{
		if (Hull->IsSunk())
		{
			return false;
		}
	}

	if (!IsDamaged() || Sailor->IsStunned())
	{
		return false;
	}

	if (Sailor->GetSailorTeam() != Ship->GetShipTeam())
	{
		return false;
	}

	if (Sailor->GetSailorRole() != ESailorRole::Shipwright)
	{
		return false;
	}

	if (HasAuthority() && ActiveRepairer.IsValid() && ActiveRepairer.Get() != Sailor && ActiveRepairer->IsRepairing())
	{
		return false;
	}

	return true;
}

void AShipPlank::OnInteract_Implementation(ACharacter* Interactor)
{
	if (!HasAuthority() || !CanInteract_Implementation(Interactor))
	{
		return;
	}

	ASailorCharacterBase* Sailor = Cast<ASailorCharacterBase>(Interactor);
	if (!Sailor)
	{
		return;
	}

	if (Sailor->IsRepairing())
	{
		const bool bWasRepairingThisPlank = (Sailor->GetActiveRepairPlank() == this) || (ActiveRepairer.Get() == Sailor);
		Sailor->CancelRepair();
		if (bWasRepairingThisPlank)
		{
			return;
		}
	}

	Sailor->StartHammerRepair(this);
}

void AShipPlank::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AShipPlank, PlankHP);
	DOREPLIFETIME(AShipPlank, bIsBroken);
}

const UCrazySailorsTuningDataAsset* AShipPlank::GetDuelTuning() const
{
	const UWorld* World = GetWorld();
	const ACrazySailorsGameState* CSGameState = World ? World->GetGameState<ACrazySailorsGameState>() : nullptr;
	return CSGameState ? CSGameState->DuelTuning.Get() : nullptr;
}

float AShipPlank::GetRepairInterruptPunishMultiplier() const
{
	if (const UCrazySailorsTuningDataAsset* Tuning = GetDuelTuning())
	{
		return FMath::Max(1.0f, Tuning->RepairInterruptPunishMultiplier);
	}

	return 1.5f;
}

float AShipPlank::GetRepairInterruptStunDuration() const
{
	if (const UCrazySailorsTuningDataAsset* Tuning = GetDuelTuning())
	{
		return FMath::Max(0.f, Tuning->RepairInterruptStunDuration);
	}

	return 1.0f;
}
