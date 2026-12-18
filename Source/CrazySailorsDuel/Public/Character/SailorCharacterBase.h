// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "CrazySailorsDuelCharacter.h"
#include "Core/ECrazySailorsTypes.h"
#include "Engine/TimerHandle.h"
#include "SailorCharacterBase.generated.h"

class AActor;
class ACrazySailorsPlayerState;
class UInputAction;
class UInputComponent;
class UInputMappingContext;

/**
 * Multiplayer sailor character base handling local Enhanced Input setup and PlayerState identity binding.
 */
UCLASS()
class CRAZYSAILORSDUEL_API ASailorCharacterBase : public ACrazySailorsDuelCharacter
{
	GENERATED_BODY()

public:
	ASailorCharacterBase();

	UFUNCTION(BlueprintImplementableEvent, Category = "Sailor")
	void BP_OnSailorIdentityUpdated(ESailorTeam NewTeam, ESailorRole NewRole);

	UFUNCTION(BlueprintPure, Category = "Sailor")
	ESailorTeam GetSailorTeam() const;

	UFUNCTION(BlueprintPure, Category = "Sailor")
	ESailorRole GetSailorRole() const;

protected:
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TArray<TObjectPtr<UInputMappingContext>> DefaultMappingContexts;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> InteractAction = nullptr;

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void NotifyControllerChanged() override;
	virtual void PossessedBy(AController* NewController) override;
	virtual void OnRep_PlayerState() override;

	UFUNCTION(BlueprintCallable, Category = "Interaction")
	void TryInteract();

	UFUNCTION(Server, Reliable)
	void Server_Interact(AActor* TargetActor);

	UFUNCTION(Server, Reliable)
	void Server_DebugDamageHoveredOrEnemyShip();

private:
	void StartHoverTraceTimer();
	void StopHoverTraceTimer();
	void PerformFPPInteractTrace();

	FVector GetInteractTraceOrigin() const;
	FVector GetInteractTraceDirection() const;
	float GetInteractTraceRange() const;
	float GetInteractTraceInterval() const;

#if !UE_BUILD_SHIPPING
	void HandleDebugDamageKey();
#endif

	void BindToSailorPlayerState();

	UFUNCTION()
	void HandleSailorIdentityChanged(ESailorTeam NewTeam, ESailorRole NewRole);

	FTimerHandle HoverTraceTimerHandle;
	TWeakObjectPtr<AActor> CurrentHoveredInteractable;
	TWeakObjectPtr<ACrazySailorsPlayerState> BoundPlayerState;
};
