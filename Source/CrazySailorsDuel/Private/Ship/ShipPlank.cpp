// Copyright Epic Games, Inc. All Rights Reserved.

#include "Ship/ShipPlank.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Character.h"
#include "Net/UnrealNetwork.h"
#include "Ship/ShipActor.h"
#include "Ship/ShipHullComponent.h"

AShipPlank::AShipPlank()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	SetReplicateMovement(false);

	PlankRoot = CreateDefaultSubobject<USceneComponent>(TEXT("PlankRoot"));
	RootComponent = PlankRoot;

	PlankMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PlankMesh"));
	PlankMesh->SetupAttachment(PlankRoot);

	InteractBounds = CreateDefaultSubobject<UBoxComponent>(TEXT("InteractBounds"));
	InteractBounds->SetupAttachment(PlankRoot);
	InteractBounds->SetBoxExtent(FVector(60.f, 20.f, 60.f));
	InteractBounds->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	InteractBounds->SetCollisionResponseToAllChannels(ECR_Ignore);
	InteractBounds->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
}

void AShipPlank::BeginPlay()
{
	Super::BeginPlay();

	if (AssignedShip)
	{
		OwningShip = AssignedShip;
	}
	else if (AShipActor* ParentShip = Cast<AShipActor>(GetAttachParentActor()))
	{
		OwningShip = ParentShip;
	}

	OnRep_IsBroken();
}

void AShipPlank::SetOwningShip(AShipActor* InShip)
{
	OwningShip = InShip;
}

AShipActor* AShipPlank::GetOwningShip() const
{
	return OwningShip.Get();
}

void AShipPlank::DamagePlank(float Damage)
{
	if (!HasAuthority() || Damage <= 0.f)
	{
		return;
	}

	if (!bIsBroken)
	{
		bIsBroken = true;
		OnRep_IsBroken();
	}

	if (AShipActor* Ship = OwningShip.Get())
	{
		Ship->ApplyShipHit(Damage);
	}
}

void AShipPlank::OnRep_IsBroken()
{
	if (PlankMesh)
	{
		PlankMesh->SetVisibility(!bIsBroken, true);
		PlankMesh->SetCollisionEnabled(bIsBroken ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryAndPhysics);
	}
}

FText AShipPlank::GetInteractPrompt_Implementation(ACharacter* Interactor) const
{
	return NSLOCTEXT("ShipPlank", "PatchPlankPrompt", "Press [E] to Patch Plank");
}

bool AShipPlank::CanInteract_Implementation(ACharacter* Interactor) const
{
	if (!bIsBroken)
	{
		return false;
	}

	if (const AShipActor* Ship = OwningShip.Get())
	{
		if (const UShipHullComponent* Hull = Ship->GetHullComponent())
		{
			return !Hull->IsSunk();
		}
	}

	return true;
}

void AShipPlank::OnInteract_Implementation(ACharacter* Interactor)
{
	if (!HasAuthority() || !bIsBroken)
	{
		return;
	}

	bIsBroken = false;
	OnRep_IsBroken();

	if (AShipActor* Ship = OwningShip.Get())
	{
		if (UShipHullComponent* Hull = Ship->GetHullComponent())
		{
			Hull->RepairOuterPlanks(25.f);
		}
	}
}

void AShipPlank::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AShipPlank, bIsBroken);
}
