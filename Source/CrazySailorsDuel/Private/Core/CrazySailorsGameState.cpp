// Copyright Epic Games, Inc. All Rights Reserved.

#include "Core/CrazySailorsGameState.h"
#include "Core/CrazySailorsTuningDataAsset.h"
#include "Net/UnrealNetwork.h"

ACrazySailorsGameState::ACrazySailorsGameState()
{
	PrimaryActorTick.bCanEverTick = false;
}

void ACrazySailorsGameState::SetMatchPhase(EMatchPhase NewPhase)
{
	if (!HasAuthority() || MatchPhase == NewPhase)
	{
		return;
	}

	MatchPhase = NewPhase;
	OnRep_MatchPhase();
}

void ACrazySailorsGameState::SetDuelTuning(UCrazySailorsTuningDataAsset* InTuning)
{
	if (!HasAuthority())
	{
		return;
	}

	DuelTuning = InTuning;
}

void ACrazySailorsGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ACrazySailorsGameState, MatchPhase);
	DOREPLIFETIME(ACrazySailorsGameState, DuelTuning);
}

void ACrazySailorsGameState::OnRep_MatchPhase()
{
	// Match phase update hook for UI/audio listeners.
}
