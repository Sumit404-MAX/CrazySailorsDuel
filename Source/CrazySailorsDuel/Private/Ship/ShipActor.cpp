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

	HullComponent = CreateDefaultSubobject<UShipHullComponent>(TEXT("HullComponent"));
}

void AShipActor::BeginPlay()
{
	Super::BeginPlay();

	if (HasAuthority() && HullComponent)
	{
		const UWorld* World = GetWorld();
		const ACrazySailorsGameState* CSGameState = World ? World->GetGameState<ACrazySailorsGameState>() : nullptr;
		const UCrazySailorsTuningDataAsset* Tuning = CSGameState ? CSGameState->DuelTuning.Get() : nullptr;
		HullComponent->InitializeHull(Tuning);
	}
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
}
