// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "Core/ECrazySailorsTypes.h"
#include "CrazySailorsGameState.generated.h"

class UCrazySailorsTuningDataAsset;

/**
 * Authoritative match state replicated to all sailors.
 */
UCLASS()
class CRAZYSAILORSDUEL_API ACrazySailorsGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	ACrazySailorsGameState();

	UPROPERTY(ReplicatedUsing = OnRep_MatchPhase, BlueprintReadOnly, Category = "Match")
	EMatchPhase MatchPhase = EMatchPhase::WaitingForPlayers;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Tuning")
	TObjectPtr<UCrazySailorsTuningDataAsset> DuelTuning = nullptr;

	void SetMatchPhase(EMatchPhase NewPhase);
	void SetDuelTuning(UCrazySailorsTuningDataAsset* InTuning);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	UFUNCTION()
	void OnRep_MatchPhase();
};
