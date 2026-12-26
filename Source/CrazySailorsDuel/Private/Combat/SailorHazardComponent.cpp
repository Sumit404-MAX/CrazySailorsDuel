// Copyright Epic Games, Inc. All Rights Reserved.

#include "Combat/SailorHazardComponent.h"
#include "Character/SailorCharacterBase.h"
#include "Core/CrazySailorsGameState.h"
#include "Core/CrazySailorsTuningDataAsset.h"
#include "Core/ECrazySailorsTypes.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Actor.h"
#include "Net/UnrealNetwork.h"
#include "Ship/ShipActor.h"
#include "TimerManager.h"
#include "GameFramework/CharacterMovementComponent.h"

USailorHazardComponent::USailorHazardComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void USailorHazardComponent::BeginPlay()
{
	Super::BeginPlay();

	const AActor* OwnerActor = GetOwner();
	UWorld* World = GetWorld();
	if (OwnerActor && OwnerActor->HasAuthority() && World)
	{
		World->GetTimerManager().SetTimer(
			WaterCheckTimerHandle,
			this,
			&USailorHazardComponent::PollWaterHazard,
			0.15f,
			true);
	}
}

void USailorHazardComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		FTimerManager& TimerManager = World->GetTimerManager();
		TimerManager.ClearTimer(WaterCheckTimerHandle);
		TimerManager.ClearTimer(LadderReturnTimerHandle);
	}

	Super::EndPlay(EndPlayReason);
}

void USailorHazardComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(USailorHazardComponent, bIsOverboard);
	DOREPLIFETIME(USailorHazardComponent, OverboardReturnEndServerTime);
}

void USailorHazardComponent::ApplyBlastStun(const FVector& LaunchVelocity, float StunDuration)
{
	// TODO(Sumit): Gate 2 Core Logic
	ASailorCharacterBase* OwnerSailor = Cast<ASailorCharacterBase>(GetOwner());
	if (!OwnerSailor || !OwnerSailor->HasAuthority() || bIsOverboard)
		return;
	OwnerSailor->ApplyStunForDuration(StunDuration);
	OwnerSailor->LaunchCharacter(LaunchVelocity, true, true);
}

void USailorHazardComponent::EnterOverboard()
{
	// TODO(Sumit): Gate 2 Core Logic
	ASailorCharacterBase* OwnerSailor = Cast<ASailorCharacterBase>(GetOwner());
	if (!OwnerSailor || !OwnerSailor->HasAuthority() || bIsOverboard)
		return;
	OwnerSailor->CancelRepair();
	bIsOverboard = true;
	const UCrazySailorsTuningDataAsset* Tuning = GetDuelTuning();
	const float ReturnDuration = Tuning
		? FMath::Max(0.5f, Tuning->AutoLadderReturnSeconds)
		: 7.0f;

	UWorld* World = GetWorld();
	AGameStateBase* GS = World
		? World->GetGameState()
		: nullptr;
	OverboardReturnEndServerTime = GS
		? GS->GetServerWorldTimeSeconds() + ReturnDuration
		: 0.f;

	OnRep_IsOverboard();
	OwnerSailor->ForceNetUpdate();

	if (World)
	{
		World->GetTimerManager().SetTimer(
			LadderReturnTimerHandle,
			this,
			&USailorHazardComponent::CompleteLadderReturn,
			ReturnDuration,
			false);
	}

}

void USailorHazardComponent::CancelOverboardForRescue()
{
	// TODO(Sumit): Gate 2 Core Logic
	ASailorCharacterBase* OwnerSailor = Cast<ASailorCharacterBase>(GetOwner());
	if (!OwnerSailor || !OwnerSailor->HasAuthority() || !bIsOverboard)
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(LadderReturnTimerHandle);
	}

	bIsOverboard = false;
	OverboardReturnEndServerTime = 0.f;
	OnRep_IsOverboard();
	OwnerSailor->ForceNetUpdate();
}

void USailorHazardComponent::PollWaterHazard()
{
	// TODO(Sumit): Gate 2 Core Logic
	AActor* OwnerActor = GetOwner();
	if (!OwnerActor || !OwnerActor->HasAuthority() || bIsOverboard)
		return;
	const UCrazySailorsTuningDataAsset* Tuning = GetDuelTuning();
	const float WaterZ = Tuning
		? Tuning->WaterOverboardZ
		: -130.f;
	if (OwnerActor->GetActorLocation().Z <= WaterZ)
		EnterOverboard();
}

void USailorHazardComponent::CompleteLadderReturn()
{
	// TODO(Sumit): Gate 2 Core Logic
	ASailorCharacterBase* OwnerSailor = Cast<ASailorCharacterBase>(GetOwner());
	if (!OwnerSailor || !OwnerSailor->HasAuthority() || !bIsOverboard)
		return;
	if (UWorld* World = GetWorld())
		World->GetTimerManager().ClearTimer(LadderReturnTimerHandle);
	if (AShipActor* TeamShip = FindOwningTeamShip())
	{
		const FTransform ReturnXform = TeamShip->GetLadderReturnTransform();
		OwnerSailor->TeleportTo(
			ReturnXform.GetLocation(),
			ReturnXform.GetRotation().Rotator(),
			false,
			true);
	}
	bIsOverboard = false;
	OverboardReturnEndServerTime = 0.f;
	OnRep_IsOverboard();
	OwnerSailor->ForceNetUpdate();
}

void USailorHazardComponent::OnRep_IsOverboard()
{
	// TODO(Sumit): Gate 2 Core Logic
	ASailorCharacterBase* OwnerSailor = Cast<ASailorCharacterBase>(GetOwner());
	UCharacterMovementComponent* MoveComp = OwnerSailor ? OwnerSailor->GetCharacterMovement() : nullptr;
	if (!MoveComp)
	{
		return;
	}

	if (bIsOverboard)
	{
		MoveComp->StopMovementImmediately();
		MoveComp->SetMovementMode(MOVE_None); // Water me freeze, camera horizon-locked
	}
	else
	{
		MoveComp->SetMovementMode(MOVE_Walking);
		MoveComp->StopMovementImmediately(); // Deck pe zero leftover velocity
	}
}

float USailorHazardComponent::GetOverboardRemainingSeconds() const
{
	// TODO(Sumit): Gate 2 Core Logic
	if (!bIsOverboard)
	{
		return 0.f;
	}

	const UWorld* World = GetWorld();
	const AGameStateBase* GS = World ? World->GetGameState() : nullptr;
	return GS ? FMath::Max(0.f, OverboardReturnEndServerTime - GS->GetServerWorldTimeSeconds()) : 0.f;
}

FText USailorHazardComponent::GetOverboardHUDStatusText() const
{
	// TODO(Sumit): Gate 2 Core Logic
	if (!bIsOverboard)
	{
		return FText::GetEmpty();
	}

	return FText::FromString(
		FString::Printf(TEXT("OVERBOARD — LADDER RETURN: %.1fs"), GetOverboardRemainingSeconds()));
}

const UCrazySailorsTuningDataAsset* USailorHazardComponent::GetDuelTuning() const
{
	const UWorld* World = GetWorld();
	const ACrazySailorsGameState* CSGameState = World ? World->GetGameState<ACrazySailorsGameState>() : nullptr;
	return CSGameState ? CSGameState->DuelTuning.Get() : nullptr;
}

AShipActor* USailorHazardComponent::FindOwningTeamShip() const
{
	const ASailorCharacterBase* OwnerSailor = Cast<ASailorCharacterBase>(GetOwner());
	UWorld* World = GetWorld();
	if (!OwnerSailor || !World)
	{
		return nullptr;
	}

	const ESailorTeam SailorTeam = OwnerSailor->GetSailorTeam();
	if (SailorTeam == ESailorTeam::None)
	{
		return nullptr;
	}

	for (TActorIterator<AShipActor> It(World); It; ++It)
	{
		AShipActor* CandidateShip = *It;
		if (IsValid(CandidateShip) && CandidateShip->GetShipTeam() == SailorTeam)
		{
			return CandidateShip;
		}
	}

	return nullptr;
}
