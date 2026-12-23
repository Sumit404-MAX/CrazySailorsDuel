// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/NetSerialization.h"
#include "Engine/TimerHandle.h"
#include "CaptainReflectComponent.generated.h"

class UCrazySailorsTuningDataAsset;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnReflectStateChanged, bool, bActive);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnReflectSuccess, int32, NewRallyCount);

/**
 * Captain combat component handling server-authoritative timed projectile reflect and rally window state.
 */
UCLASS(ClassGroup=(Combat), meta=(BlueprintSpawnableComponent))
class CRAZYSAILORSDUEL_API UCaptainReflectComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCaptainReflectComponent();

	UPROPERTY(BlueprintAssignable, Category = "Reflect")
	FOnReflectStateChanged OnReflectStateChanged;

	UPROPERTY(BlueprintAssignable, Category = "Reflect")
	FOnReflectSuccess OnReflectSuccess;

	UPROPERTY(ReplicatedUsing = OnRep_IsReflectActive, BlueprintReadOnly, Category = "Reflect")
	bool bIsReflectActive = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Reflect")
	float ReflectCooldownEndTime = 0.f;

	UPROPERTY(ReplicatedUsing = OnRep_LastReflectedRallyCount, BlueprintReadOnly, Category = "Reflect")
	int32 LastReflectedRallyCount = 0;

	UFUNCTION(BlueprintCallable, Category = "Reflect")
	void TryReflect();

	UFUNCTION(BlueprintPure, Category = "Reflect|HUD")
	bool IsReflectActive() const { return bIsReflectActive; }

	UFUNCTION(BlueprintPure, Category = "Reflect|HUD")
	float GetReflectCooldownRemaining() const;

	UFUNCTION(BlueprintPure, Category = "Reflect|HUD")
	bool IsReflectOnCooldown() const;

	UFUNCTION(BlueprintPure, Category = "Reflect|HUD")
	FText GetReflectHUDStatusText() const;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION()
	void OnRep_IsReflectActive();

	UFUNCTION()
	void OnRep_LastReflectedRallyCount();

	UFUNCTION(Server, Reliable)
	void Server_TryReflect(FVector_NetQuantizeNormal AimDirection);

	void PollReflectWindow();
	void EndReflectWindow();
	const UCrazySailorsTuningDataAsset* GetDuelTuning() const;

	FTimerHandle ReflectWindowTimerHandle;
	FTimerHandle ReflectPollTimerHandle;
	FVector CachedServerAimDirection = FVector::ForwardVector;
};
