// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/NetSerialization.h"
#include "ShipwrightKegComponent.generated.h"

class APowderKeg;
class AShipActor;
class UCrazySailorsTuningDataAsset;

/**
 * Shipwright combat component handling server-authoritative fixed team keg deployment.
 */
UCLASS(ClassGroup=(Combat), meta=(BlueprintSpawnableComponent))
class CRAZYSAILORSDUEL_API UShipwrightKegComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UShipwrightKegComponent();

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Keg")
	TSubclassOf<APowderKeg> PowderKegClass;

	UFUNCTION(BlueprintCallable, Category = "Keg")
	void TryDeployKeg();

	UFUNCTION(BlueprintPure, Category = "Keg|HUD")
	FText GetKegHUDStatusText() const;

protected:
	UFUNCTION(Server, Reliable)
	void Server_DeployKeg(FVector_NetQuantizeNormal AimDirection);

	AShipActor* FindFriendlyShip() const;
	const UCrazySailorsTuningDataAsset* GetDuelTuning() const;
};
