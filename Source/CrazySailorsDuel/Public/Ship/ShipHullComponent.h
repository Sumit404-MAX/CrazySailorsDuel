// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Core/ECrazySailorsTypes.h"
#include "Engine/TimerHandle.h"
#include "ShipHullComponent.generated.h"

class UCrazySailorsTuningDataAsset;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnHullStateChanged, float, NewOuterHP, float, NewCoreHP, bool, bCloseCallTriggered);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnShipSunk, ESailorTeam, SunkTeam);

/**
 * Server-authoritative 2-layer ship hull health component (repairable outer planks + permanent core hull + 1% Close-Call rule).
 */
UCLASS(ClassGroup=(Ship), meta=(BlueprintSpawnableComponent))
class CRAZYSAILORSDUEL_API UShipHullComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UShipHullComponent();

	UPROPERTY(BlueprintAssignable, Category = "Ship Hull")
	FOnHullStateChanged OnHullStateChanged;

	UPROPERTY(BlueprintAssignable, Category = "Ship Hull")
	FOnShipSunk OnShipSunk;

	UPROPERTY(ReplicatedUsing = OnRep_HullState, BlueprintReadOnly, Category = "Ship Hull")
	float OuterPlanksHP = 100.f;

	UPROPERTY(ReplicatedUsing = OnRep_HullState, BlueprintReadOnly, Category = "Ship Hull")
	float CoreHullHP = 100.f;

	UPROPERTY(ReplicatedUsing = OnRep_HullState, BlueprintReadOnly, Category = "Ship Hull")
	bool bCloseCallUsed = false;

	UPROPERTY(ReplicatedUsing = OnRep_HullState, BlueprintReadOnly, Category = "Ship Hull")
	bool bIsSunk = false;

	UFUNCTION(BlueprintCallable, Category = "Ship Hull")
	void InitializeHull(const UCrazySailorsTuningDataAsset* Tuning);

	UFUNCTION(BlueprintCallable, Category = "Ship Hull")
	void ApplyHullDamage(float PlankDamage);

	UFUNCTION(BlueprintCallable, Category = "Ship Hull")
	void RepairOuterPlanks(float RepairAmount);

	UFUNCTION(BlueprintCallable, Category = "Ship Hull")
	void ApplyPlankRepair(float RestoreAmount);

	UFUNCTION(BlueprintPure, Category = "Ship Hull")
	float GetOuterPlanksHP() const { return OuterPlanksHP; }

	UFUNCTION(BlueprintPure, Category = "Ship Hull")
	float GetCoreHullHP() const { return CoreHullHP; }

	UFUNCTION(BlueprintPure, Category = "Ship Hull")
	bool IsCloseCallUsed() const { return bCloseCallUsed; }

	UFUNCTION(BlueprintPure, Category = "Ship Hull")
	bool IsSunk() const { return bIsSunk; }

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION()
	void OnRep_HullState();

	void HandleLeakTick();
	void UpdateLeakDrainTimer();
	void TriggerCloseCallGrace();
	void HandleCloseCallGraceExpired();
	void ClearHullTimers();

	TWeakObjectPtr<const UCrazySailorsTuningDataAsset> CachedTuning;

	float CachedOuterPlanksMax = 100.f;
	float CachedCoreHullMax = 100.f;
	float CachedCoreChipDamage = 4.f;
	float CachedCoreHeavyDamage = 18.f;
	float CachedLeakDrainPerSec = 2.f;
	float CachedCloseCallFloor = 1.f;
	float CachedCloseCallGraceSeconds = 1.5f;

	FTimerHandle LeakDrainTimerHandle;
	FTimerHandle CloseCallGraceTimerHandle;

	bool bInCloseCallGrace = false;
	bool bNotifiedShipSunk = false;
};
