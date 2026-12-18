// Copyright Epic Games, Inc. All Rights Reserved.

#include "Ship/ShipHullComponent.h"
#include "Core/CrazySailorsTuningDataAsset.h"
#include "CrazySailorsDuel.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"
#include "Ship/ShipActor.h"
#include "TimerManager.h"

UShipHullComponent::UShipHullComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UShipHullComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	// TODO(Sumit - Pilot Gate): Register the 4 replicated hull UPROPERTYs using DOREPLIFETIME:
	DOREPLIFETIME(UShipHullComponent, OuterPlanksHP);
	DOREPLIFETIME(UShipHullComponent, CoreHullHP);
	DOREPLIFETIME(UShipHullComponent, bCloseCallUsed);
	DOREPLIFETIME(UShipHullComponent, bIsSunk);

	//   DOREPLIFETIME(UShipHullComponent, OuterPlanksHP);
	//   DOREPLIFETIME(UShipHullComponent, CoreHullHP);
	//   DOREPLIFETIME(UShipHullComponent, bCloseCallUsed);
	//   DOREPLIFETIME(UShipHullComponent, bIsSunk);
}

void UShipHullComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	ClearHullTimers();
	Super::EndPlay(EndPlayReason);
}

void UShipHullComponent::InitializeHull(const UCrazySailorsTuningDataAsset* Tuning)
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}

	CachedTuning = Tuning;
	if (Tuning)
	{
		CachedOuterPlanksMax = Tuning->OuterPlanksMax;
		CachedCoreHullMax = Tuning->CoreHullMax;
		CachedCoreChipDamage = Tuning->CoreChipDamage;
		CachedCoreHeavyDamage = Tuning->CoreHeavyDamage;
		CachedLeakDrainPerSec = Tuning->LeakDrainPerSec;
		CachedCloseCallFloor = Tuning->CloseCallFloor;
		CachedCloseCallGraceSeconds = Tuning->CloseCallGraceSeconds;
	}

	ClearHullTimers();
	bInCloseCallGrace = false;
	bNotifiedShipSunk = false;

	OuterPlanksHP = CachedOuterPlanksMax;
	CoreHullHP = CachedCoreHullMax;
	bCloseCallUsed = false;
	bIsSunk = false;

	OnRep_HullState();
}

void UShipHullComponent::ApplyHullDamage(float PlankDamage)
{
	// TODO(Sumit - Pilot Gate): Implement server-authoritative 2-layer hull damage + once/match 1% Close-Call (~20 lines):
	// 1. Authority & state guard:
		  if (!GetOwner() || !GetOwner()->HasAuthority() || bIsSunk || PlankDamage <= 0.f) { return; }
	// 2. 2-Layer Math (Outer Planks vs Breached Core):
	      float CoreDamage = 0.f;
	      if (OuterPlanksHP > 0.f)
	      {
	          OuterPlanksHP = FMath::Max(0.f, OuterPlanksHP - PlankDamage);
	          CoreDamage = CachedCoreChipDamage; // Default 4.0 from DA_DuelTuning
	      }
	      else
	      {
	          CoreDamage = CachedCoreHeavyDamage; // Default 18.0 when outer planks are breached
	      }
	// 3. 1% Close-Call Rule (once per match) + Grace Window:
	      if (bInCloseCallGrace)
	      {
	          CoreHullHP = FMath::Max(CoreHullHP, CachedCloseCallFloor);
	      }
	      else
	      {
	          const float NewCoreHP = CoreHullHP - CoreDamage;
	          if (NewCoreHP <= 0.f && !bCloseCallUsed)
	          {
	              CoreHullHP = CachedCloseCallFloor; // 1% Close-Call survival
	              bCloseCallUsed = true;
	              TriggerCloseCallGrace();
	          }
	          else
	          {
	              CoreHullHP = FMath::Max(0.f, NewCoreHP);
	              if (CoreHullHP <= 0.f) { bIsSunk = true; }
	          }
	      }
	// 4. Sync leak timer & notify listeners:
	      UpdateLeakDrainTimer();
	      OnRep_HullState();
}

void UShipHullComponent::RepairOuterPlanks(float RepairAmount)
{
	ApplyPlankRepair(RepairAmount);
}

void UShipHullComponent::ApplyPlankRepair(float RestoreAmount)
{
	if (!GetOwner() || !GetOwner()->HasAuthority() || bIsSunk || RestoreAmount <= 0.f)
	{
		return;
	}

	const float PreviousOuterHP = OuterPlanksHP;
	OuterPlanksHP = FMath::Clamp(OuterPlanksHP + RestoreAmount, 0.f, CachedOuterPlanksMax);

	UpdateLeakDrainTimer();

	if (!FMath::IsNearlyEqual(PreviousOuterHP, OuterPlanksHP))
	{
		UE_LOG(LogCrazySailorsDuel, Log, TEXT("[ShipHull] ApplyPlankRepair +%.1f -> OuterPlanksHP %.1f -> %.1f / %.1f"),
			RestoreAmount,
			PreviousOuterHP,
			OuterPlanksHP,
			CachedOuterPlanksMax);
		OnRep_HullState();
	}
}

void UShipHullComponent::HandleLeakTick()
{
	if (!GetOwner() || !GetOwner()->HasAuthority() || bIsSunk || OuterPlanksHP > 0.f)
	{
		UpdateLeakDrainTimer();
		return;
	}

	if (bInCloseCallGrace)
	{
		CoreHullHP = FMath::Max(CoreHullHP, CachedCloseCallFloor);
		return;
	}

	const float NewCoreHP = CoreHullHP - CachedLeakDrainPerSec;
	if (NewCoreHP <= 0.f && !bCloseCallUsed)
	{
		CoreHullHP = CachedCloseCallFloor;
		bCloseCallUsed = true;
		TriggerCloseCallGrace();
	}
	else
	{
		CoreHullHP = FMath::Max(0.f, NewCoreHP);
		if (CoreHullHP <= 0.f)
		{
			bIsSunk = true;
		}
	}

	UpdateLeakDrainTimer();
	OnRep_HullState();
}

void UShipHullComponent::UpdateLeakDrainTimer()
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	FTimerManager& TimerManager = World->GetTimerManager();
	const bool bShouldLeak = (OuterPlanksHP <= 0.f && !bIsSunk);

	if (bShouldLeak)
	{
		if (!TimerManager.IsTimerActive(LeakDrainTimerHandle))
		{
			TimerManager.SetTimer(
				LeakDrainTimerHandle,
				this,
				&UShipHullComponent::HandleLeakTick,
				1.0f,
				true);
		}
	}
	else if (TimerManager.IsTimerActive(LeakDrainTimerHandle))
	{
		TimerManager.ClearTimer(LeakDrainTimerHandle);
	}
}

void UShipHullComponent::TriggerCloseCallGrace()
{
	if (!GetOwner() || !GetOwner()->HasAuthority() || CachedCloseCallGraceSeconds <= 0.f)
	{
		return;
	}

	bInCloseCallGrace = true;
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(
			CloseCallGraceTimerHandle,
			this,
			&UShipHullComponent::HandleCloseCallGraceExpired,
			CachedCloseCallGraceSeconds,
			false);
	}
}

void UShipHullComponent::HandleCloseCallGraceExpired()
{
	bInCloseCallGrace = false;
}

void UShipHullComponent::ClearHullTimers()
{
	if (UWorld* World = GetWorld())
	{
		FTimerManager& TimerManager = World->GetTimerManager();
		TimerManager.ClearTimer(LeakDrainTimerHandle);
		TimerManager.ClearTimer(CloseCallGraceTimerHandle);
	}
}

void UShipHullComponent::OnRep_HullState()
{
	OnHullStateChanged.Broadcast(OuterPlanksHP, CoreHullHP, bCloseCallUsed);

	ESailorTeam OwnerTeam = ESailorTeam::None;
	if (const AShipActor* OwnerShip = Cast<AShipActor>(GetOwner()))
	{
		OwnerTeam = OwnerShip->GetShipTeam();
	}

	if (bIsSunk && !bNotifiedShipSunk)
	{
		bNotifiedShipSunk = true;
		OnShipSunk.Broadcast(OwnerTeam);
	}

	const FString TeamStr = StaticEnum<ESailorTeam>()->GetDisplayNameTextByValue(static_cast<int64>(OwnerTeam)).ToString();
	UE_LOG(LogCrazySailorsDuel, Log, TEXT("[ShipHull] Team=%s Outer=%.1f Core=%.1f CloseCall=%s Sunk=%s"),
		*TeamStr,
		OuterPlanksHP,
		CoreHullHP,
		bCloseCallUsed ? TEXT("true") : TEXT("false"),
		bIsSunk ? TEXT("true") : TEXT("false"));

#if !UE_BUILD_SHIPPING
	if (GEngine)
	{
		const AActor* OwnerActor = GetOwner();
		const bool bServerAuth = OwnerActor && OwnerActor->HasAuthority();
		const FString NetPrefix = bServerAuth ? TEXT("Server") : TEXT("Client");
		const int32 DebugKey = (bServerAuth ? 200 : 210) + static_cast<int32>(OwnerTeam);
		GEngine->AddOnScreenDebugMessage(
			DebugKey,
			6.f,
			bIsSunk ? FColor::Red : (OuterPlanksHP <= 0.f ? FColor::Orange : FColor::Green),
			FString::Printf(TEXT("[%s][Hull:%s] Outer=%.0f | Core=%.0f | CloseCall=%d | Sunk=%d"),
				*NetPrefix,
				*TeamStr,
				OuterPlanksHP,
				CoreHullHP,
				bCloseCallUsed ? 1 : 0,
				bIsSunk ? 1 : 0));
	}
#endif
}
