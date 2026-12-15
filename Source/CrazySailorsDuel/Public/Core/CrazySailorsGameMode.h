// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "CrazySailorsGameMode.generated.h"

class ACrazySailorsPlayerState;
class UCrazySailorsTuningDataAsset;

/**
 * Authoritative match GameMode handling class defaults, tuning injection, and balanced login assignment.
 */
UCLASS()
class CRAZYSAILORSDUEL_API ACrazySailorsGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ACrazySailorsGameMode();

	UPROPERTY(EditDefaultsOnly, Category = "Tuning")
	TObjectPtr<UCrazySailorsTuningDataAsset> DuelTuning;

	virtual void InitGameState() override;
	virtual void PostLogin(APlayerController* NewPlayer) override;
	virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;

protected:
	void AssignTeamAndRole(ACrazySailorsPlayerState* NewPS);
};
