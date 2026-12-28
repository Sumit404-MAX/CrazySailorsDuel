// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "CrazySailorsTuningDataAsset.generated.h"

/**
 * Central tuning DataAsset (DA_DuelTuning) holding authoritative match balance dials.
 */
UCLASS(BlueprintType)
class CRAZYSAILORSDUEL_API UCrazySailorsTuningDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tuning|Hull")
	float OuterPlanksMax = 100.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tuning|Hull")
	float CoreHullMax = 100.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tuning|Hull")
	float CoreChipDamage = 4.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tuning|Hull")
	float CoreHeavyDamage = 18.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tuning|Hull")
	float LeakDrainPerSec = 2.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tuning|Hull")
	float CloseCallFloor = 1.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tuning|Hull")
	float CloseCallGraceSeconds = 1.5f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tuning|Interaction")
	float InteractTraceRange = 300.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tuning|Interaction")
	float InteractTraceInterval = 0.1f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tuning|Combat")
	float ReflectRallyBonus = 0.20f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tuning|Combat")
	float ReflectWindowDuration = 0.35f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tuning|Combat")
	float ReflectCooldownDuration = 1.8f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tuning|Combat")
	float ReflectRange = 320.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tuning|Combat")
	int32 ReflectMaxRallyStacks = 5;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tuning|Combat")
	int32 MaxKegsPerTeam = 3;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tuning|Combat")
	float RepairPunishMultiplier = 1.5f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tuning|Combat")
	float AutoLadderReturnSeconds = 7.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tuning|Combat")
	float WaterOverboardZ = -130.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tuning|Combat")
	float BlastStunDuration = 1.25f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tuning|Combat")
	float CannonKnockbackImpulse = 900.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tuning|Combat")
	float BlastLaunchUpwardBoost = 420.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tuning|Keg")
	float KegFuseDuration = 3.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tuning|Keg")
	float KegBlastRadius = 500.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tuning|Keg")
	float KegShipDamage = 65.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tuning|Keg")
	float KegKnockbackImpulse = 1100.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tuning|Keg")
	float KegThrowSpeed = 1600.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tuning|Keg")
	float KegThrowUpwardBoost = 450.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Cannon")
	float CannonProjectileSpeed = 2600.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Cannon")
	float CannonGravityScale = 0.35f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Cannon")
	float CannonReloadDuration = 2.5f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Cannon")
	float CannonPlankDamage = 35.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Repair")
	float HammerRepairDuration = 2.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Repair")
	float HammerRepairPlankRestore = 35.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Repair")
	float RepairInterruptPunishMultiplier = 1.5f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Repair")
	float RepairInterruptStunDuration = 1.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Repair")
	float MaxRepairDistance = 350.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tuning|Grapple")
	float GrappleRange = 2400.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tuning|Grapple")
	float GrappleCooldownDuration = 4.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tuning|Grapple")
	float GrappleSweepRadius = 60.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tuning|Grapple")
	float GrappleDeckPullSpeed = 1400.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tuning|Grapple")
	float GrappleRescuePullSpeed = 1350.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tuning|Grapple")
	float GrappleEnemyPullSpeed = 1150.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tuning|Grapple")
	float GrappleUpwardBoost = 480.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tuning|Grapple")
	float GrappleEnemyStunDuration = 0.85f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tuning|Grapple")
	float GrappleRopeVisualDuration = 0.40f;
};
