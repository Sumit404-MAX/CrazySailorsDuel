// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "CrazySailorsDuelCharacter.h"
#include "Core/ECrazySailorsTypes.h"
#include "SailorCharacterBase.generated.h"

class ACrazySailorsPlayerState;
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

	virtual void NotifyControllerChanged() override;
	virtual void PossessedBy(AController* NewController) override;
	virtual void OnRep_PlayerState() override;

private:
	void BindToSailorPlayerState();

	UFUNCTION()
	void HandleSailorIdentityChanged(ESailorTeam NewTeam, ESailorRole NewRole);

	TWeakObjectPtr<ACrazySailorsPlayerState> BoundPlayerState;
};
