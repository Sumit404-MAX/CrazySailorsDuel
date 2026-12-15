// Copyright Epic Games, Inc. All Rights Reserved.

#include "Core/CrazySailorsPlayerState.h"
#include "Engine/Engine.h"
#include "Net/UnrealNetwork.h"

ACrazySailorsPlayerState::ACrazySailorsPlayerState()
{
	PrimaryActorTick.bCanEverTick = false;
}

void ACrazySailorsPlayerState::SetTeam(ESailorTeam NewTeam)
{
	if (!HasAuthority() || Team == NewTeam)
	{
		return;
	}

	Team = NewTeam;
	OnRep_Team();
}

void ACrazySailorsPlayerState::SetRole(ESailorRole NewRole)
{
	if (!HasAuthority() || SailorRole == NewRole)
	{
		return;
	}

	SailorRole = NewRole;
	OnRep_Role();
}

void ACrazySailorsPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	// TODO(SUMIT-60/40): Register Team and SailorRole for replication using DOREPLIFETIME(ACrazySailorsPlayerState, ...).
	DOREPLIFETIME(ACrazySailorsPlayerState, Team);
	DOREPLIFETIME(ACrazySailorsPlayerState, SailorRole);
}

void ACrazySailorsPlayerState::OnRep_Team()
{
	OnSailorIdentityChanged.Broadcast(Team, SailorRole);

	const FString TeamStr = StaticEnum<ESailorTeam>()->GetDisplayNameTextByValue(static_cast<int64>(Team)).ToString();
	const FString RoleStr = StaticEnum<ESailorRole>()->GetDisplayNameTextByValue(static_cast<int64>(SailorRole)).ToString();

	UE_LOG(LogTemp, Log, TEXT("[PlayerState] %s OnRep_Team -> Team=%s Role=%s"),
		*GetPlayerName(), *TeamStr, *RoleStr);

#if !UE_BUILD_SHIPPING
	if (GEngine)
	{
		const FString NetPrefix = HasAuthority() ? TEXT("Server") : TEXT("Client");
		GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Green,
			FString::Printf(TEXT("[%s][Team Updated] %s -> Team=%s | Role=%s"),
				*NetPrefix, *GetPlayerName(), *TeamStr, *RoleStr));
	}
#endif
}

void ACrazySailorsPlayerState::OnRep_Role()
{
	OnSailorIdentityChanged.Broadcast(Team, SailorRole);

	const FString TeamStr = StaticEnum<ESailorTeam>()->GetDisplayNameTextByValue(static_cast<int64>(Team)).ToString();
	const FString RoleStr = StaticEnum<ESailorRole>()->GetDisplayNameTextByValue(static_cast<int64>(SailorRole)).ToString();

	UE_LOG(LogTemp, Log, TEXT("[PlayerState] %s OnRep_Role -> Team=%s Role=%s"),
		*GetPlayerName(), *TeamStr, *RoleStr);

#if !UE_BUILD_SHIPPING
	if (GEngine)
	{
		const FString NetPrefix = HasAuthority() ? TEXT("Server") : TEXT("Client");
		GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Orange,
			FString::Printf(TEXT("[%s][Role Updated] %s -> Team=%s | Role=%s"),
				*NetPrefix, *GetPlayerName(), *TeamStr, *RoleStr));
	}
#endif
}

void ACrazySailorsPlayerState::Server_RequestSwapRole_Implementation()
{
	// TODO(SUMIT-60/40): Toggle SailorRole between ESailorRole::Captain and ESailorRole::Shipwright via SetRole(...).
	const ESailorRole NextRole = (SailorRole == ESailorRole::Captain)
		? ESailorRole::Shipwright
		: ESailorRole::Captain;
	SetRole(NextRole);
}

void ACrazySailorsPlayerState::Server_RequestSwapTeam_Implementation()
{
	// TODO(SUMIT-60/40): Toggle Team between ESailorTeam::TeamA and ESailorTeam::TeamB via SetTeam(...).
	const ESailorTeam NextTeam = (Team == ESailorTeam::TeamA)
		? ESailorTeam::TeamB
		: ESailorTeam::TeamA;
	SetTeam(NextTeam);
}
