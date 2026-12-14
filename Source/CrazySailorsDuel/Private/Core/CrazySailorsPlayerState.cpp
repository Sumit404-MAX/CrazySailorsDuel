// Copyright Epic Games, Inc. All Rights Reserved.

#include "Core/CrazySailorsPlayerState.h"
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
	// TODO(SUMIT-60/40): Broadcast OnSailorIdentityChanged.Broadcast(Team, SailorRole).
	OnSailorIdentityChanged.Broadcast(Team, SailorRole);
	UE_LOG(LogTemp, Log, TEXT("[PlayerState] %s OnRep_Team -> Team=%d Role=%d"), 
		*GetPlayerName(), static_cast<int32>(Team), static_cast<int32>(SailorRole));

}

void ACrazySailorsPlayerState::OnRep_Role()
{
	// TODO(SUMIT-60/40): Broadcast OnSailorIdentityChanged.Broadcast(Team, SailorRole).
	OnSailorIdentityChanged.Broadcast(Team, SailorRole);
	UE_LOG(LogTemp, Log, TEXT("[PlayerState] %s OnRep_Role -> Team=%d Role=%d"),
		*GetPlayerName(), static_cast<int32>(Team), static_cast<int32>(SailorRole));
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
