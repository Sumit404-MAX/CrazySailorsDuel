// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "ShipInteractable.generated.h"

class ACharacter;

UINTERFACE(MinimalAPI, BlueprintType)
class UShipInteractable : public UInterface
{
	GENERATED_BODY()
};

/**
 * First-person interaction contract for repairable planks, cannons, kegs, and ship stations.
 */
class CRAZYSAILORSDUEL_API IShipInteractable
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Ship Interaction")
	FText GetInteractPrompt(ACharacter* Interactor) const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Ship Interaction")
	bool CanInteract(ACharacter* Interactor) const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Ship Interaction")
	void OnInteract(ACharacter* Interactor);
};
