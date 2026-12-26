// Copyright Epic Games, Inc. All Rights Reserved.

#include "Combat/ShipwrightKegComponent.h"
#include "Character/SailorCharacterBase.h"
#include "Combat/PowderKeg.h"
#include "Core/CrazySailorsGameState.h"
#include "Core/CrazySailorsTuningDataAsset.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Ship/ShipActor.h"

UShipwrightKegComponent::UShipwrightKegComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UShipwrightKegComponent::TryDeployKeg()
{
	ASailorCharacterBase* OwnerSailor = Cast<ASailorCharacterBase>(GetOwner());
	if (!OwnerSailor || OwnerSailor->GetSailorRole() != ESailorRole::Shipwright || OwnerSailor->IsStunned())
	{
		return;
	}

	const AShipActor* FriendlyShip = FindFriendlyShip();
	if (!FriendlyShip || FriendlyShip->GetRemainingKegs() <= 0)
	{
		return;
	}

	FVector AimDirection = OwnerSailor->GetBaseAimRotation().Vector();
	if (!AimDirection.Normalize())
	{
		AimDirection = OwnerSailor->GetActorForwardVector().GetSafeNormal();
	}

	Server_DeployKeg(AimDirection);
}

FText UShipwrightKegComponent::GetKegHUDStatusText() const
{
	const AShipActor* FriendlyShip = FindFriendlyShip();
	const int32 Remaining = FriendlyShip ? FriendlyShip->GetRemainingKegs() : 0;
	const int32 MaxKegs = FriendlyShip ? FriendlyShip->GetMaxKegs() : 3;

	if (Remaining > 0)
	{
		return FText::Format(
			FText::FromString(TEXT("KEGS: {0}/{1}")),
			FText::AsNumber(Remaining),
			FText::AsNumber(MaxKegs));
	}

	return FText::Format(
		FText::FromString(TEXT("KEGS: 0/{0} (EMPTY)")),
		FText::AsNumber(MaxKegs));
}

void UShipwrightKegComponent::Server_DeployKeg_Implementation(FVector_NetQuantizeNormal AimDirection)
{
	ASailorCharacterBase* OwnerSailor = Cast<ASailorCharacterBase>(GetOwner());
	UWorld* World = GetWorld();
	if (!OwnerSailor || !World || !PowderKegClass)
	{
		return;
	}

	if (OwnerSailor->GetSailorRole() != ESailorRole::Shipwright || OwnerSailor->IsStunned())
	{
		return;
	}

	AShipActor* FriendlyShip = FindFriendlyShip();
	if (!FriendlyShip || !FriendlyShip->TryConsumeKeg())
	{
		return;
	}

	FVector SafeAimDir = FVector(AimDirection).GetSafeNormal();
	if (SafeAimDir.IsNearlyZero())
	{
		SafeAimDir = OwnerSailor->GetActorForwardVector().GetSafeNormal();
	}

	const UCrazySailorsTuningDataAsset* Tuning = GetDuelTuning();
	const float ThrowSpeed = Tuning ? Tuning->KegThrowSpeed : 1600.f;
	const float UpwardBoost = Tuning ? Tuning->KegThrowUpwardBoost : 450.f;

	const FVector SpawnLocation = OwnerSailor->GetActorLocation() + FVector(0.f, 0.f, 50.f) + (SafeAimDir * 90.f);
	const FRotator SpawnRotation = SafeAimDir.Rotation();

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = OwnerSailor;
	SpawnParams.Instigator = OwnerSailor;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	if (APowderKeg* SpawnedKeg = World->SpawnActor<APowderKeg>(PowderKegClass, SpawnLocation, SpawnRotation, SpawnParams))
	{
		const FVector LaunchVelocity = (SafeAimDir * ThrowSpeed) + FVector(0.f, 0.f, UpwardBoost);
		SpawnedKeg->InitKeg(OwnerSailor->GetSailorTeam(), LaunchVelocity);
	}
}

AShipActor* UShipwrightKegComponent::FindFriendlyShip() const
{
	const ASailorCharacterBase* OwnerSailor = Cast<ASailorCharacterBase>(GetOwner());
	UWorld* World = GetWorld();
	if (!OwnerSailor || !World)
	{
		return nullptr;
	}

	const ESailorTeam SailorTeam = OwnerSailor->GetSailorTeam();
	if (SailorTeam == ESailorTeam::None)
	{
		return nullptr;
	}

	for (TActorIterator<AShipActor> It(World); It; ++It)
	{
		AShipActor* CandidateShip = *It;
		if (IsValid(CandidateShip) && CandidateShip->GetShipTeam() == SailorTeam)
		{
			return CandidateShip;
		}
	}

	return nullptr;
}

const UCrazySailorsTuningDataAsset* UShipwrightKegComponent::GetDuelTuning() const
{
	const UWorld* World = GetWorld();
	const ACrazySailorsGameState* CSGameState = World ? World->GetGameState<ACrazySailorsGameState>() : nullptr;
	return CSGameState ? CSGameState->DuelTuning.Get() : nullptr;
}
