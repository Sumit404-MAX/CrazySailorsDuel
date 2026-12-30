// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Core/ECrazySailorsTypes.h"
#include "Engine/NetSerialization.h"
#include "CaptainGrappleComponent.generated.h"

class UCrazySailorsTuningDataAsset;

/**
 * Captain combat component handling the server-authoritative 3-in-1 elastic grapple
 * (deck anchor pull, teammate water rescue, and enemy pull) with replicated snap-rope FX.
 */
UCLASS(ClassGroup=(Combat), meta=(BlueprintSpawnableComponent))
class CRAZYSAILORSDUEL_API UCaptainGrappleComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCaptainGrappleComponent();

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Grapple")
	float GrappleCooldownEndTime = 0.f;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Grapple")
	EGrappleTargetType LastGrappleMode = EGrappleTargetType::None;

	UFUNCTION(BlueprintCallable, Category = "Grapple")
	void TryGrapple();

	UFUNCTION(BlueprintPure, Category = "Grapple|HUD")
	float GetGrappleCooldownRemaining() const;

	UFUNCTION(BlueprintPure, Category = "Grapple|HUD")
	bool IsGrappleOnCooldown() const;

	UFUNCTION(BlueprintPure, Category = "Grapple|HUD")
	FText GetGrappleHUDStatusText() const;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	UFUNCTION(Server, Reliable)
	void Server_TryGrapple(FVector_NetQuantizeNormal AimDirection);

	UFUNCTION(NetMulticast, Unreliable)
	void NetMulticast_PlayGrappleFX(FVector_NetQuantize StartLocation, FVector_NetQuantize EndLocation, EGrappleTargetType TargetType);

	const UCrazySailorsTuningDataAsset* GetDuelTuning() const;
};
