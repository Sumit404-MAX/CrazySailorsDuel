// Copyright Epic Games, Inc. All Rights Reserved.

#include "Core/CrazySailorsPlayerController.h"
#include "Core/CrazySailorsGameState.h"
#include "Core/CrazySailorsPlayerState.h"
#include "Core/CrazySailorsTuningDataAsset.h"
#include "Core/ECrazySailorsTypes.h"
#include "Components/InputComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "InputCoreTypes.h"

ACrazySailorsPlayerController::ACrazySailorsPlayerController()
{

}

void ACrazySailorsPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

#if !UE_BUILD_SHIPPING
	if (InputComponent)
	{
		InputComponent->BindKey(EKeys::One, IE_Pressed, this, &ACrazySailorsPlayerController::HandleDebugSwapRole);
		InputComponent->BindKey(EKeys::Two, IE_Pressed, this, &ACrazySailorsPlayerController::HandleDebugSwapTeam);
		InputComponent->BindKey(EKeys::Three, IE_Pressed, this, &ACrazySailorsPlayerController::HandleDebugPrintStatus);
	}
#endif
}

#if !UE_BUILD_SHIPPING
void ACrazySailorsPlayerController::HandleDebugSwapRole()
{
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 4.f, FColor::Yellow, TEXT("[Key 1] Requested Role Swap..."));
	}

	if (ACrazySailorsPlayerState* SailorPS = GetPlayerState<ACrazySailorsPlayerState>())
	{
		SailorPS->Server_RequestSwapRole();
	}
}

void ACrazySailorsPlayerController::HandleDebugSwapTeam()
{
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 4.f, FColor::Yellow, TEXT("[Key 2] Requested Team Swap..."));
	}

	if (ACrazySailorsPlayerState* SailorPS = GetPlayerState<ACrazySailorsPlayerState>())
	{
		SailorPS->Server_RequestSwapTeam();
	}
}

void ACrazySailorsPlayerController::HandleDebugPrintStatus()
{
	if (!GEngine)
	{
		return;
	}

	FString NetModeStr = TEXT("Unknown");
	switch (GetNetMode())
	{
	case NM_ListenServer:
		NetModeStr = TEXT("ListenServer");
		break;
	case NM_Client:
		NetModeStr = TEXT("Client");
		break;
	case NM_DedicatedServer:
		NetModeStr = TEXT("DedicatedServer");
		break;
	case NM_Standalone:
		NetModeStr = TEXT("Standalone");
		break;
	default:
		break;
	}

	const ACrazySailorsPlayerState* SailorPS = GetPlayerState<ACrazySailorsPlayerState>();
	const FString PlayerName = SailorPS ? SailorPS->GetPlayerName() : TEXT("None");
	const FString TeamStr = SailorPS
		? StaticEnum<ESailorTeam>()->GetDisplayNameTextByValue(static_cast<int64>(SailorPS->Team)).ToString()
		: TEXT("None");
	const FString RoleStr = SailorPS
		? StaticEnum<ESailorRole>()->GetDisplayNameTextByValue(static_cast<int64>(SailorPS->SailorRole)).ToString()
		: TEXT("None");

	const UWorld* World = GetWorld();
	const ACrazySailorsGameState* CSGameState = World ? World->GetGameState<ACrazySailorsGameState>() : nullptr;
	const FString PhaseStr = CSGameState
		? StaticEnum<EMatchPhase>()->GetDisplayNameTextByValue(static_cast<int64>(CSGameState->MatchPhase)).ToString()
		: TEXT("None");

	const FString TuningStr = (CSGameState && CSGameState->DuelTuning)
		? FString::Printf(TEXT("Loaded (CoreHullMax=%.1f)"), CSGameState->DuelTuning->CoreHullMax)
		: TEXT("Not Loaded");

	const FString DebugMsg = FString::Printf(
		TEXT("[Key 3][%s] Player=%s | Team=%s | Role=%s | Phase=%s | DA_DuelTuning=%s"),
		*NetModeStr,
		*PlayerName,
		*TeamStr,
		*RoleStr,
		*PhaseStr,
		*TuningStr);

	GEngine->AddOnScreenDebugMessage(-1, 6.f, FColor::Cyan, DebugMsg);
}
#endif
