// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "CrazySailorsDuelCharacter.h"
#include "Core/ECrazySailorsTypes.h"
#include "Engine/TimerHandle.h"
#include "SailorCharacterBase.generated.h"

class AActor;
class ACrazySailorsPlayerState;
class AShipPlank;
class UCaptainGrappleComponent;
class UCaptainReflectComponent;
class UCrazySailorsTuningDataAsset;
class UInputAction;
class UInputComponent;
class UInputMappingContext;
class USailorHazardComponent;
class UShipwrightKegComponent;

/**
 * Multiplayer sailor character base handling local Enhanced Input setup and PlayerState identity binding.
 */
UCLASS()
class CRAZYSAILORSDUEL_API ASailorCharacterBase : public ACrazySailorsDuelCharacter
{
	GENERATED_BODY()

public:
	ASailorCharacterBase();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat")
	TObjectPtr<UCaptainGrappleComponent> CaptainGrappleComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat")
	TObjectPtr<UCaptainReflectComponent> CaptainReflectComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat")
	TObjectPtr<UShipwrightKegComponent> ShipwrightKegComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat")
	TObjectPtr<USailorHazardComponent> SailorHazardComponent;

	UPROPERTY(ReplicatedUsing = OnRep_IsRepairing, BlueprintReadOnly, Category = "Repair")
	bool bIsRepairing = false;

	UPROPERTY(ReplicatedUsing = OnRep_IsStunned, BlueprintReadOnly, Category = "Combat")
	bool bIsStunned = false;

	UFUNCTION(BlueprintImplementableEvent, Category = "Sailor")
	void BP_OnSailorIdentityUpdated(ESailorTeam NewTeam, ESailorRole NewRole);

	UFUNCTION(BlueprintImplementableEvent, Category = "Repair")
	void BP_OnRepairStateChanged(bool bRepairing);

	UFUNCTION(BlueprintImplementableEvent, Category = "Combat")
	void BP_OnStunStateChanged(bool bStunned);

	UFUNCTION(BlueprintPure, Category = "Sailor")
	ESailorTeam GetSailorTeam() const;

	UFUNCTION(BlueprintPure, Category = "Sailor")
	ESailorRole GetSailorRole() const;

	UFUNCTION(BlueprintPure, Category = "Repair")
	bool IsRepairing() const { return bIsRepairing; }

	UFUNCTION(BlueprintPure, Category = "Combat")
	bool IsStunned() const { return bIsStunned; }

	UFUNCTION(BlueprintPure, Category = "Combat")
	bool IsOverboard() const;

	UFUNCTION(BlueprintPure, Category = "Combat")
	UCaptainGrappleComponent* GetCaptainGrappleComponent() const { return CaptainGrappleComponent; }

	UFUNCTION(BlueprintPure, Category = "Combat")
	UCaptainReflectComponent* GetCaptainReflectComponent() const { return CaptainReflectComponent; }

	UFUNCTION(BlueprintPure, Category = "Combat")
	UShipwrightKegComponent* GetShipwrightKegComponent() const { return ShipwrightKegComponent; }

	UFUNCTION(BlueprintPure, Category = "Combat")
	USailorHazardComponent* GetSailorHazardComponent() const { return SailorHazardComponent; }

	UFUNCTION(BlueprintPure, Category = "Repair")
	AShipPlank* GetActiveRepairPlank() const;

	UFUNCTION(BlueprintPure, Category = "HUD")
	FText GetHoveredInteractPromptText() const { return CachedHoveredPromptText; }

	UFUNCTION(BlueprintPure, Category = "HUD")
	bool IsHoveredInteractPromptBlocked() const { return bCachedHoveredPromptBlocked; }

	UFUNCTION(BlueprintPure, Category = "HUD")
	float GetRepairProgressNormalized() const;

	UFUNCTION(BlueprintPure, Category = "HUD")
	FText GetSailorTeamDisplayText() const;

	UFUNCTION(BlueprintPure, Category = "HUD")
	FText GetSailorRoleDisplayText() const;

	UFUNCTION(BlueprintCallable, Category = "Repair")
	void StartHammerRepair(AShipPlank* TargetPlank);

	UFUNCTION(BlueprintCallable, Category = "Repair")
	void CancelRepair();

	UFUNCTION(BlueprintCallable, Category = "Combat")
	void InterruptRepair(float StunDuration);

	UFUNCTION(BlueprintCallable, Category = "Combat")
	void ApplyStunForDuration(float StunDuration);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TArray<TObjectPtr<UInputMappingContext>> DefaultMappingContexts;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> InteractAction = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> ReflectAction = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> GrappleAction = nullptr;

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void NotifyControllerChanged() override;
	virtual void PossessedBy(AController* NewController) override;
	virtual void OnRep_PlayerState() override;

	virtual void DoMove(float Right, float Forward) override;
	virtual void DoJumpStart() override;

	UFUNCTION()
	void OnRep_IsRepairing();

	UFUNCTION()
	void OnRep_IsStunned();

	void CheckRepairDistance();
	void OnRepairTimerCompleted();
	void OnStunEnded();

	UFUNCTION(BlueprintCallable, Category = "Interaction")
	void TryInteract();

	void HandleReflectInput();
	void HandleGrappleInput();

	UFUNCTION(Server, Reliable)
	void Server_Interact(AActor* TargetActor);

	UFUNCTION(Server, Reliable)
	void Server_DebugDamageHoveredOrEnemyShip();

	TWeakObjectPtr<AShipPlank> ActiveRepairPlank;
	FTimerHandle RepairTimerHandle;
	FTimerHandle RepairDistanceCheckHandle;
	FTimerHandle StunTimerHandle;

private:
	void StartHoverTraceTimer();
	void StopHoverTraceTimer();
	void PerformFPPInteractTrace();

	FVector GetInteractTraceOrigin() const;
	FVector GetInteractTraceDirection() const;
	const UCrazySailorsTuningDataAsset* GetDuelTuning() const;
	float GetInteractTraceRange() const;
	float GetInteractTraceInterval() const;
	float GetHammerRepairDuration() const;
	float GetHammerRepairPlankRestore() const;
	float GetMaxRepairDistance() const;
	float GetDistanceSquaredToPlank(const AShipPlank* TargetPlank) const;
	void ApplyStunInputState(bool bShouldIgnoreMove);

#if !UE_BUILD_SHIPPING
	void HandleDebugDamageKey();
#endif

	void BindToSailorPlayerState();

	UFUNCTION()
	void HandleSailorIdentityChanged(ESailorTeam NewTeam, ESailorRole NewRole);

	FTimerHandle HoverTraceTimerHandle;
	TWeakObjectPtr<AActor> CurrentHoveredInteractable;
	TWeakObjectPtr<ACrazySailorsPlayerState> BoundPlayerState;
	bool bStunMoveInputIgnored = false;
	FText CachedHoveredPromptText;
	bool bCachedHoveredPromptBlocked = false;
	float LocalRepairStartTime = -1.f;
};
