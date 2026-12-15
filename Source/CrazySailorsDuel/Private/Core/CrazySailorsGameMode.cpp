// Copyright Epic Games, Inc. All Rights Reserved.

#include "Core/CrazySailorsGameMode.h"
#include "Core/CrazySailorsGameState.h"
#include "Core/CrazySailorsPlayerController.h"
#include "Core/CrazySailorsPlayerState.h"
#include "Core/CrazySailorsTuningDataAsset.h"
#include "Core/ECrazySailorsTypes.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"

ACrazySailorsGameMode::ACrazySailorsGameMode()
{
	PrimaryActorTick.bCanEverTick = false;

	GameStateClass = ACrazySailorsGameState::StaticClass();
	PlayerStateClass = ACrazySailorsPlayerState::StaticClass();
	PlayerControllerClass = ACrazySailorsPlayerController::StaticClass();
}

void ACrazySailorsGameMode::InitGameState()
{
	Super::InitGameState();

	if (ACrazySailorsGameState* CSGameState = GetGameState<ACrazySailorsGameState>())
	{
		CSGameState->SetDuelTuning(DuelTuning);
	}
}

void ACrazySailorsGameMode::PostLogin(APlayerController* NewPlayer)
{
	// Assign Team and Role before Super::PostLogin so ChoosePlayerStart sees the player's Team.
	if (ACrazySailorsPlayerState* NewPS = NewPlayer ? NewPlayer->GetPlayerState<ACrazySailorsPlayerState>() : nullptr)
	{
		AssignTeamAndRole(NewPS);
	}

	// Clear cached StartSpot from InitNewPlayer so RestartPlayer re-runs ChoosePlayerStart with the assigned Team.
	if (NewPlayer)
	{
		NewPlayer->StartSpot = nullptr;
	}

	Super::PostLogin(NewPlayer);
}

AActor* ACrazySailorsGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
	const ACrazySailorsPlayerState* PS = Player
		? Player->GetPlayerState<ACrazySailorsPlayerState>()
		: nullptr;

	const FName DesiredTag = (PS && PS->Team == ESailorTeam::TeamB)
		? FName(TEXT("TeamB"))
		: FName(TEXT("TeamA"));

	TArray<AActor*> MatchingStarts;
	for (TActorIterator<APlayerStart> It(GetWorld()); It; ++It)
	{
		if (It->PlayerStartTag == DesiredTag)
		{
			MatchingStarts.Add(*It);
		}
	}

	if (MatchingStarts.Num() > 0)
	{
		return MatchingStarts[FMath::RandRange(0, MatchingStarts.Num() - 1)];
	}

	return Super::ChoosePlayerStart_Implementation(Player);
}

void ACrazySailorsGameMode::AssignTeamAndRole(ACrazySailorsPlayerState* NewPS)
{
	if (!NewPS)
	{
		return;
	}

	int32 TeamACount = 0;
	int32 TeamBCount = 0;
	int32 TeamACaptains = 0;
	int32 TeamAShipwrights = 0;
	int32 TeamBCaptains = 0;
	int32 TeamBShipwrights = 0;

	if (const AGameStateBase* GS = GameState)
	{
		for (APlayerState* PS : GS->PlayerArray)
		{
			const ACrazySailorsPlayerState* SailorPS = Cast<ACrazySailorsPlayerState>(PS);
			if (!SailorPS || SailorPS == NewPS)
			{
				continue;
			}

			if (SailorPS->Team == ESailorTeam::TeamA)
			{
				++TeamACount;
				if (SailorPS->SailorRole == ESailorRole::Captain)
				{
					++TeamACaptains;
				}
				else if (SailorPS->SailorRole == ESailorRole::Shipwright)
				{
					++TeamAShipwrights;
				}
			}
			else if (SailorPS->Team == ESailorTeam::TeamB)
			{
				++TeamBCount;
				if (SailorPS->SailorRole == ESailorRole::Captain)
				{
					++TeamBCaptains;
				}
				else if (SailorPS->SailorRole == ESailorRole::Shipwright)
				{
					++TeamBShipwrights;
				}
			}
		}
	}

	const ESailorTeam AssignedTeam = (TeamACount <= TeamBCount) ? ESailorTeam::TeamA : ESailorTeam::TeamB;
	const int32 CaptainsOnTeam = (AssignedTeam == ESailorTeam::TeamA) ? TeamACaptains : TeamBCaptains;
	const int32 ShipwrightsOnTeam = (AssignedTeam == ESailorTeam::TeamA) ? TeamAShipwrights : TeamBShipwrights;
	const ESailorRole AssignedRole = (CaptainsOnTeam <= ShipwrightsOnTeam) ? ESailorRole::Captain : ESailorRole::Shipwright;

	NewPS->SetTeam(AssignedTeam);
	NewPS->SetRole(AssignedRole);
}
