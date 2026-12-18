// Copyright Epic Games, Inc. All Rights Reserved.

#include "Combat/BroadsideCannon.h"
#include "Character/SailorCharacterBase.h"
#include "Combat/Projectiles/CannonballProjectile.h"
#include "Components/ArrowComponent.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/CrazySailorsGameState.h"
#include "Core/CrazySailorsPlayerState.h"
#include "Core/CrazySailorsTuningDataAsset.h"
#include "Core/ECrazySailorsTypes.h"
#include "CrazySailorsDuel.h"
#include "DrawDebugHelpers.h"
#include "Engine/EngineTypes.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/Pawn.h"
#include "Net/UnrealNetwork.h"
#include "Ship/ShipActor.h"
#include "Ship/ShipHullComponent.h"
#include "TimerManager.h"

ABroadsideCannon::ABroadsideCannon()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	SetReplicateMovement(false);

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	CannonMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CannonMesh"));
	CannonMesh->SetupAttachment(Root);

	MuzzlePoint = CreateDefaultSubobject<UArrowComponent>(TEXT("MuzzlePoint"));
	MuzzlePoint->SetupAttachment(CannonMesh);
	MuzzlePoint->SetRelativeLocation(FVector(120.f, 0.f, 40.f));

	InteractBounds = CreateDefaultSubobject<UBoxComponent>(TEXT("InteractBounds"));
	InteractBounds->SetupAttachment(Root);
	InteractBounds->SetBoxExtent(FVector(90.f, 70.f, 70.f));
	InteractBounds->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	InteractBounds->SetCollisionResponseToAllChannels(ECR_Ignore);
	InteractBounds->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
}

void ABroadsideCannon::BeginPlay()
{
	Super::BeginPlay();

	if (!OwnerShip)
	{
		OwnerShip = Cast<AShipActor>(GetAttachParentActor());
	}
}

void ABroadsideCannon::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ReloadTimerHandle);
	}

	Super::EndPlay(EndPlayReason);
}

void ABroadsideCannon::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ABroadsideCannon, bIsReloading);
}

void ABroadsideCannon::OnRep_IsReloading()
{
	const TCHAR* NetSide = HasAuthority() ? TEXT("Server") : TEXT("Client");
	UE_LOG(LogCrazySailorsDuel, Log, TEXT("[%s][BroadsideCannon] %s state -> %s"),
		NetSide,
		*GetName(),
		bIsReloading ? TEXT("Reloading...") : TEXT("Ready"));
}

void ABroadsideCannon::NetMulticast_PlayFireFX_Implementation()
{
	UE_LOG(LogCrazySailorsDuel, Log, TEXT("[BroadsideCannon] %s fired!"), *GetName());

#if !UE_BUILD_SHIPPING
	if (const UWorld* World = GetWorld())
	{
		const FVector MuzzleLocation = MuzzlePoint ? MuzzlePoint->GetComponentLocation() : GetActorLocation();
		const FVector MuzzleForward = MuzzlePoint ? MuzzlePoint->GetForwardVector() : GetActorForwardVector();
		DrawDebugSphere(World, MuzzleLocation, 24.f, 12, FColor::Orange, false, 0.4f);
		DrawDebugDirectionalArrow(World, MuzzleLocation, MuzzleLocation + (MuzzleForward * 120.f), 20.f, FColor::Yellow, false, 0.4f, 0, 2.5f);
	}
#endif

	BP_OnCannonFired();
}

FText ABroadsideCannon::GetInteractPrompt_Implementation(ACharacter* Interactor) const
{
	return bIsReloading
		? NSLOCTEXT("BroadsideCannon", "ReloadingPrompt", "Reloading...")
		: NSLOCTEXT("BroadsideCannon", "FireCannonPrompt", "Fire Cannon");
}

bool ABroadsideCannon::CanInteract_Implementation(ACharacter* Interactor) const
{
	return CanOwnerShipFire() && IsSameTeamAsOwnerShip(Interactor);
}

void ABroadsideCannon::OnInteract_Implementation(ACharacter* Interactor)
{
	if (!HasAuthority() || bIsReloading || !CanOwnerShipFire() || !IsSameTeamAsOwnerShip(Interactor))
	{
		return;
	}

	if (!ProjectileClass)
	{
		UE_LOG(LogCrazySailorsDuel, Warning, TEXT("[BroadsideCannon] %s cannot fire: ProjectileClass is not assigned."), *GetName());
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const UCrazySailorsTuningDataAsset* ActiveTuning = TuningData.Get();
	if (!ActiveTuning)
	{
		if (const ACrazySailorsGameState* CSGameState = World->GetGameState<ACrazySailorsGameState>())
		{
			ActiveTuning = CSGameState->DuelTuning.Get();
		}
	}

	const float ProjectileSpeed = ActiveTuning ? ActiveTuning->CannonProjectileSpeed : 2600.f;
	const float GravityScale = ActiveTuning ? ActiveTuning->CannonGravityScale : 0.35f;
	const float ReloadDuration = ActiveTuning ? FMath::Max(0.1f, ActiveTuning->CannonReloadDuration) : 2.5f;
	const float PlankDamage = ActiveTuning ? ActiveTuning->CannonPlankDamage : 35.f;

	const FVector SpawnLocation = MuzzlePoint ? MuzzlePoint->GetComponentLocation() : GetActorLocation();
	const FRotator SpawnRotation = MuzzlePoint ? MuzzlePoint->GetComponentRotation() : GetActorRotation();

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.Instigator = Cast<APawn>(Interactor);
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	ACannonballProjectile* SpawnedProjectile = World->SpawnActor<ACannonballProjectile>(
		ProjectileClass,
		SpawnLocation,
		SpawnRotation,
		SpawnParams);

	if (!SpawnedProjectile)
	{
		return;
	}

	SpawnedProjectile->InitProjectile(OwnerShip->GetShipTeam(), this, ProjectileSpeed, GravityScale, PlankDamage);

	bIsReloading = true;
	OnRep_IsReloading();
	NetMulticast_PlayFireFX();

	World->GetTimerManager().SetTimer(
		ReloadTimerHandle,
		this,
		&ABroadsideCannon::HandleReloadComplete,
		ReloadDuration,
		false);
}

void ABroadsideCannon::HandleReloadComplete()
{
	if (!HasAuthority())
	{
		return;
	}

	bIsReloading = false;
	OnRep_IsReloading();
}

bool ABroadsideCannon::CanOwnerShipFire() const
{
	if (!OwnerShip || OwnerShip->GetShipTeam() == ESailorTeam::None)
	{
		return false;
	}

	if (const UShipHullComponent* Hull = OwnerShip->GetHullComponent())
	{
		return !Hull->IsSunk();
	}

	return true;
}

bool ABroadsideCannon::IsSameTeamAsOwnerShip(const ACharacter* Interactor) const
{
	if (!OwnerShip || !Interactor)
	{
		return false;
	}

	const ESailorTeam ShipTeam = OwnerShip->GetShipTeam();
	if (ShipTeam == ESailorTeam::None)
	{
		return false;
	}

	ESailorTeam InteractorTeam = ESailorTeam::None;
	if (const ASailorCharacterBase* Sailor = Cast<ASailorCharacterBase>(Interactor))
	{
		InteractorTeam = Sailor->GetSailorTeam();
	}
	else if (const ACrazySailorsPlayerState* PS = Interactor->GetPlayerState<ACrazySailorsPlayerState>())
	{
		InteractorTeam = PS->Team;
	}

	return InteractorTeam == ShipTeam;
}
