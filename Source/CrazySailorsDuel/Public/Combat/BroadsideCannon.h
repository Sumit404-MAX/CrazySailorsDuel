// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Engine/TimerHandle.h"
#include "Interaction/ShipInteractable.h"
#include "BroadsideCannon.generated.h"

class ACannonballProjectile;
class ACharacter;
class AShipActor;
class UArrowComponent;
class UBoxComponent;
class UCrazySailorsTuningDataAsset;
class USceneComponent;
class UStaticMeshComponent;

/**
 * Interactable ship-mounted broadside cannon that spawns replicated cannonballs on the server.
 */
UCLASS()
class CRAZYSAILORSDUEL_API ABroadsideCannon : public AActor, public IShipInteractable
{
	GENERATED_BODY()

public:
	ABroadsideCannon();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cannon")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cannon")
	TObjectPtr<UStaticMeshComponent> CannonMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cannon")
	TObjectPtr<UArrowComponent> MuzzlePoint;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cannon")
	TObjectPtr<UBoxComponent> InteractBounds;

	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Ship")
	TObjectPtr<AShipActor> OwnerShip = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Cannon")
	TSubclassOf<ACannonballProjectile> ProjectileClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Cannon")
	TObjectPtr<UCrazySailorsTuningDataAsset> TuningData = nullptr;

	UPROPERTY(ReplicatedUsing = OnRep_IsReloading, BlueprintReadOnly, Category = "Cannon")
	bool bIsReloading = false;

	UFUNCTION(BlueprintImplementableEvent, Category = "Cannon")
	void BP_OnCannonFired();

	virtual FText GetInteractPrompt_Implementation(ACharacter* Interactor) const override;
	virtual bool CanInteract_Implementation(ACharacter* Interactor) const override;
	virtual void OnInteract_Implementation(ACharacter* Interactor) override;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION()
	void OnRep_IsReloading();

	UFUNCTION(NetMulticast, Unreliable)
	void NetMulticast_PlayFireFX();

	void HandleReloadComplete();
	bool IsSameTeamAsOwnerShip(const ACharacter* Interactor) const;
	bool CanOwnerShipFire() const;

	FTimerHandle ReloadTimerHandle;
};
