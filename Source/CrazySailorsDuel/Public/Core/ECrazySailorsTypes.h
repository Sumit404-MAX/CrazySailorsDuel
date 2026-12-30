// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "ECrazySailorsTypes.generated.h"

UENUM(BlueprintType)
enum class ESailorTeam : uint8
{
	None UMETA(DisplayName = "None"),
	TeamA UMETA(DisplayName = "Team A (Port)"),
	TeamB UMETA(DisplayName = "Team B (Starboard)")
};

UENUM(BlueprintType)
enum class ESailorRole : uint8
{
	None UMETA(DisplayName = "None"),
	Captain UMETA(DisplayName = "Captain"),
	Shipwright UMETA(DisplayName = "Shipwright")
};

UENUM(BlueprintType)
enum class EMatchPhase : uint8
{
	WaitingForPlayers UMETA(DisplayName = "Waiting For Players"),
	InProgress UMETA(DisplayName = "In Progress"),
	MatchEnded UMETA(DisplayName = "Match Ended")
};

UENUM(BlueprintType)
enum class EGrappleTargetType : uint8
{
	None UMETA(DisplayName = "None"),
	DeckAnchor UMETA(DisplayName = "Deck Anchor"),
	TeammateRescue UMETA(DisplayName = "Teammate Rescue"),
	EnemyPull UMETA(DisplayName = "Enemy Pull")
};
