// Copyright Epic Games, Inc. All Rights Reserved.

#include "Character/SailorCharacterBase.h"
#include "Core/CrazySailorsPlayerState.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/PlayerController.h"
#include "InputMappingContext.h"

ASailorCharacterBase::ASailorCharacterBase()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	SetReplicateMovement(true);
}

void ASailorCharacterBase::NotifyControllerChanged()
{
	Super::NotifyControllerChanged();

	if (!IsLocallyControlled())
	{
		return;
	}

	if (const APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
		{
			for (UInputMappingContext* MappingContext : DefaultMappingContexts)
			{
				if (MappingContext)
				{
					Subsystem->AddMappingContext(MappingContext, 0);
				}
			}
		}
	}
}

void ASailorCharacterBase::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);
	BindToSailorPlayerState();
}

void ASailorCharacterBase::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();
	BindToSailorPlayerState();
}

void ASailorCharacterBase::BindToSailorPlayerState()
{
	ACrazySailorsPlayerState* PS = GetPlayerState<ACrazySailorsPlayerState>();
	if (!PS)
	{
		return;
	}

	if (BoundPlayerState.Get() != PS)
	{
		if (ACrazySailorsPlayerState* PrevPS = BoundPlayerState.Get())
		{
			PrevPS->OnSailorIdentityChanged.RemoveDynamic(this, &ASailorCharacterBase::HandleSailorIdentityChanged);
		}

		PS->OnSailorIdentityChanged.AddUniqueDynamic(this, &ASailorCharacterBase::HandleSailorIdentityChanged);
		BoundPlayerState = PS;
	}

	HandleSailorIdentityChanged(PS->Team, PS->SailorRole);
}

void ASailorCharacterBase::HandleSailorIdentityChanged(ESailorTeam NewTeam, ESailorRole NewRole)
{
	BP_OnSailorIdentityUpdated(NewTeam, NewRole);
}

ESailorTeam ASailorCharacterBase::GetSailorTeam() const
{
	const ACrazySailorsPlayerState* PS = GetPlayerState<ACrazySailorsPlayerState>();
	return PS ? PS->Team : ESailorTeam::None;
}

ESailorRole ASailorCharacterBase::GetSailorRole() const
{
	const ACrazySailorsPlayerState* PS = GetPlayerState<ACrazySailorsPlayerState>();
	return PS ? PS->SailorRole : ESailorRole::None;
}
