// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/ShipInteractable.h"
#include "ShipPlank.generated.h"

class ACharacter;
class AShipActor;
class UBoxComponent;
class USceneComponent;
class UStaticMeshComponent;

/**
 * Modular ship hull plank that hides on break while keeping hover bounds active for FPP repair.
 */
UCLASS()
class CRAZYSAILORSDUEL_API AShipPlank : public AActor, public IShipInteractable
{
	GENERATED_BODY()

public:
	AShipPlank();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ship Plank")
	TObjectPtr<USceneComponent> PlankRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ship Plank")
	TObjectPtr<UStaticMeshComponent> PlankMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ship Plank")
	TObjectPtr<UBoxComponent> InteractBounds;

	UPROPERTY(ReplicatedUsing = OnRep_IsBroken, BlueprintReadOnly, Category = "Ship Plank")
	bool bIsBroken = false;

	/** Optional level-placed reference used to populate OwningShip on BeginPlay if not attached under AShipActor. */
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Ship Plank")
	TObjectPtr<AShipActor> AssignedShip = nullptr;

	UFUNCTION(BlueprintCallable, Category = "Ship Plank")
	void SetOwningShip(AShipActor* InShip);

	UFUNCTION(BlueprintPure, Category = "Ship Plank")
	AShipActor* GetOwningShip() const;

	UFUNCTION(BlueprintCallable, Category = "Ship Plank")
	void DamagePlank(float Damage);

	virtual FText GetInteractPrompt_Implementation(ACharacter* Interactor) const override;
	virtual bool CanInteract_Implementation(ACharacter* Interactor) const override;
	virtual void OnInteract_Implementation(ACharacter* Interactor) override;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void OnRep_IsBroken();

	TWeakObjectPtr<AShipActor> OwningShip;
};
