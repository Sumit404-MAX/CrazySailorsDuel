// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/TimerHandle.h"
#include "SailorHazardComponent.generated.h"

class AShipActor;
class UCrazySailorsTuningDataAsset;

/**
 * Sailor hazard component managing server-authoritative blast stun, overboard detection, and auto ladder return.
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class CRAZYSAILORSDUEL_API USailorHazardComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USailorHazardComponent();

	UPROPERTY(ReplicatedUsing = OnRep_IsOverboard, BlueprintReadOnly, Category = "Hazard")
	bool bIsOverboard = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Hazard")
	float OverboardReturnEndServerTime = 0.f;

	UFUNCTION(BlueprintCallable, Category = "Hazard")
	void ApplyBlastStun(const FVector& LaunchVelocity, float StunDuration);

	UFUNCTION(BlueprintCallable, Category = "Hazard")
	void EnterOverboard();

	UFUNCTION(BlueprintCallable, Category = "Hazard")
	void CancelOverboardForRescue();

	UFUNCTION(BlueprintPure, Category = "Hazard")
	bool IsOverboard() const { return bIsOverboard; }

	UFUNCTION(BlueprintPure, Category = "Hazard")
	float GetOverboardRemainingSeconds() const;

	UFUNCTION(BlueprintPure, Category = "Hazard")
	FText GetOverboardHUDStatusText() const;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION()
	void OnRep_IsOverboard();

	void PollWaterHazard();
	void CompleteLadderReturn();
	const UCrazySailorsTuningDataAsset* GetDuelTuning() const;
	AShipActor* FindOwningTeamShip() const;

	FTimerHandle WaterCheckTimerHandle;
	FTimerHandle LadderReturnTimerHandle;
};
