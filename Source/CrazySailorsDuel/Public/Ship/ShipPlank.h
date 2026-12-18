// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/ShipInteractable.h"
#include "ShipPlank.generated.h"

class ACharacter;
class ASailorCharacterBase;
class AShipActor;
class UBoxComponent;
class UCrazySailorsTuningDataAsset;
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

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ship Plank", meta = (ClampMin = "1.0"))
	float MaxPlankHP = 100.f;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Ship Plank")
	float PlankHP = 100.f;

	UPROPERTY(ReplicatedUsing = OnRep_IsBroken, BlueprintReadOnly, Category = "Ship Plank")
	bool bIsBroken = false;

	/** Optional level-placed reference used to populate OwningShip on BeginPlay if not attached under AShipActor. */
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Ship Plank")
	TObjectPtr<AShipActor> AssignedShip = nullptr;

	UFUNCTION(BlueprintCallable, Category = "Ship Plank")
	void SetOwningShip(AShipActor* InShip);

	UFUNCTION(BlueprintPure, Category = "Ship Plank")
	AShipActor* GetOwningShip() const;

	UFUNCTION(BlueprintPure, Category = "Ship Plank")
	float GetPlankHP() const { return PlankHP; }

	UFUNCTION(BlueprintPure, Category = "Ship Plank")
	float GetMaxPlankHP() const { return MaxPlankHP; }

	UFUNCTION(BlueprintPure, Category = "Ship Plank")
	bool IsDamaged() const;

	UFUNCTION(BlueprintCallable, Category = "Ship Plank")
	void SetActiveRepairer(ASailorCharacterBase* InRepairer);

	UFUNCTION(BlueprintCallable, Category = "Ship Plank")
	void ClearActiveRepairer(ASailorCharacterBase* InRepairer);

	UFUNCTION(BlueprintPure, Category = "Ship Plank")
	ASailorCharacterBase* GetActiveRepairer() const;

	UFUNCTION(BlueprintCallable, Category = "Ship Plank")
	void DamagePlank(float RawDamage);

	UFUNCTION(BlueprintCallable, Category = "Ship Plank")
	void RepairPlank(float RestoreAmount);

	UFUNCTION(BlueprintImplementableEvent, Category = "Ship Plank")
	void BP_OnPunishInterruptFX();

	UFUNCTION(NetMulticast, Unreliable)
	void NetMulticast_PlayPunishInterruptFX();

	virtual FText GetInteractPrompt_Implementation(ACharacter* Interactor) const override;
	virtual bool CanInteract_Implementation(ACharacter* Interactor) const override;
	virtual void OnInteract_Implementation(ACharacter* Interactor) override;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void OnRep_IsBroken();

	const UCrazySailorsTuningDataAsset* GetDuelTuning() const;
	float GetRepairInterruptPunishMultiplier() const;
	float GetRepairInterruptStunDuration() const;

	TWeakObjectPtr<AShipActor> OwningShip;
	TWeakObjectPtr<ASailorCharacterBase> ActiveRepairer;
};
