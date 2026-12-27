// Copyright Epic Games, Inc. All Rights Reserved.

#include "Ship/ShipActor.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/CrazySailorsGameState.h"
#include "Core/CrazySailorsTuningDataAsset.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"
#include "Ship/ShipHullComponent.h"

AShipActor::AShipActor()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	SetReplicateMovement(false);

	ShipRoot = CreateDefaultSubobject<USceneComponent>(TEXT("ShipRoot"));
	RootComponent = ShipRoot;

	HullMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HullMesh"));
	HullMesh->SetupAttachment(ShipRoot);

	LadderReturnPoint = CreateDefaultSubobject<USceneComponent>(TEXT("LadderReturnPoint"));
	LadderReturnPoint->SetupAttachment(ShipRoot);
	LadderReturnPoint->SetRelativeLocation(FVector(0.f, 0.f, 220.f));

	HullComponent = CreateDefaultSubobject<UShipHullComponent>(TEXT("HullComponent"));
}

void AShipActor::BeginPlay()
{
	Super::BeginPlay();

	if (HasAuthority())
	{
		const UWorld* World = GetWorld();
		const ACrazySailorsGameState* CSGameState = World ? World->GetGameState<ACrazySailorsGameState>() : nullptr;
		const UCrazySailorsTuningDataAsset* Tuning = CSGameState ? CSGameState->DuelTuning.Get() : nullptr;

		RemainingKegs = Tuning ? FMath::Max(0, Tuning->MaxKegsPerTeam) : 3;

		if (HullComponent)
		{
			HullComponent->InitializeHull(Tuning);
		}
	}
}

void AShipActor::OnRep_RemainingKegs()
{
}

FTransform AShipActor::GetLadderReturnTransform() const
{
	if (LadderReturnPoint)
	{
		return LadderReturnPoint->GetComponentTransform();
	}

	return FTransform(GetActorRotation(), GetActorLocation() + FVector(0.f, 0.f, 220.f));
}

int32 AShipActor::GetMaxKegs() const
{
	const UWorld* World = GetWorld();
	const ACrazySailorsGameState* CSGameState = World ? World->GetGameState<ACrazySailorsGameState>() : nullptr;
	const UCrazySailorsTuningDataAsset* Tuning = CSGameState ? CSGameState->DuelTuning.Get() : nullptr;
	return Tuning ? FMath::Max(0, Tuning->MaxKegsPerTeam) : 3;
}

bool AShipActor::TryConsumeKeg()
{
	if (!HasAuthority() || RemainingKegs <= 0)
	{
		return false;
	}

	--RemainingKegs;
	OnRep_RemainingKegs();
	return true;
}

void AShipActor::ApplyShipHit(float Damage)
{
	if (!HasAuthority() || !HullComponent || Damage <= 0.f)
	{
		return;
	}

	HullComponent->ApplyHullDamage(Damage);
}

void AShipActor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AShipActor, ShipTeam);
	DOREPLIFETIME(AShipActor, RemainingKegs);
}
