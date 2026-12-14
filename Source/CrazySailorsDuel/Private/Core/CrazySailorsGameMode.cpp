// Copyright Epic Games, Inc. All Rights Reserved.

#include "Core/CrazySailorsGameMode.h"
#include "Core/CrazySailorsGameState.h"
#include "Core/CrazySailorsPlayerController.h"
#include "Core/CrazySailorsPlayerState.h"
#include "Core/CrazySailorsTuningDataAsset.h"
#include "Core/ECrazySailorsTypes.h"
#include "GameFramework/PlayerController.h"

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
	Super::PostLogin(NewPlayer);

	ACrazySailorsPlayerState* NewPS = NewPlayer ? NewPlayer->GetPlayerState<ACrazySailorsPlayerState>() : nullptr;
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
