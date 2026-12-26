// Copyright Epic Games, Inc. All Rights Reserved.

#include "Combat/PowderKeg.h"
#include "Character/SailorCharacterBase.h"
#include "Combat/BroadsideCannon.h"
#include "Combat/SailorHazardComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/CrazySailorsGameState.h"
#include "Core/CrazySailorsTuningDataAsset.h"
#include "Engine/CollisionProfile.h"
#include "Engine/EngineTypes.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Net/UnrealNetwork.h"
#include "Ship/ShipActor.h"
#include "Ship/ShipPlank.h"
#include "TimerManager.h"

APowderKeg::APowderKeg()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	SetReplicateMovement(true);

	CollisionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("CollisionSphere"));
	CollisionSphere->InitSphereRadius(28.f);
	CollisionSphere->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	CollisionSphere->SetCollisionObjectType(ECC_WorldDynamic);
	CollisionSphere->SetNotifyRigidBodyCollision(true);
	RootComponent = CollisionSphere;

	KegMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("KegMesh"));
	KegMesh->SetupAttachment(CollisionSphere);
	KegMesh->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	KegMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	ProjectileMovement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("ProjectileMovement"));
	ProjectileMovement->UpdatedComponent = CollisionSphere;
	ProjectileMovement->bShouldBounce = false;
	ProjectileMovement->ProjectileGravityScale = 0.85f;
}

void APowderKeg::BeginPlay()
{
	Super::BeginPlay();

	if (HasAuthority() && CollisionSphere)
	{
		CollisionSphere->OnComponentHit.AddDynamic(this, &APowderKeg::OnKegHit);
	}
}

void APowderKeg::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(FuseTimerHandle);
	}

	Super::EndPlay(EndPlayReason);
}

void APowderKeg::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(APowderKeg, OwnerTeam);
}

void APowderKeg::InitKeg(ESailorTeam InOwnerTeam, const FVector& LaunchVelocity)
{
	OwnerTeam = InOwnerTeam;

	if (CollisionSphere && GetOwner())
	{
		CollisionSphere->IgnoreActorWhenMoving(GetOwner(), true);
	}

	if (ProjectileMovement)
	{
		ProjectileMovement->Velocity = LaunchVelocity;
		ProjectileMovement->UpdateComponentVelocity();
	}

	if (HasAuthority())
	{
		UWorld* World = GetWorld();
		const ACrazySailorsGameState* CSGameState = World ? World->GetGameState<ACrazySailorsGameState>() : nullptr;
		const UCrazySailorsTuningDataAsset* Tuning = CSGameState ? CSGameState->DuelTuning.Get() : nullptr;
		const float FuseDuration = Tuning ? FMath::Max(0.1f, Tuning->KegFuseDuration) : 3.0f;

		if (World)
		{
			World->GetTimerManager().SetTimer(FuseTimerHandle, this, &APowderKeg::Detonate, FuseDuration, false);
		}
	}
}

void APowderKeg::Detonate()
{
	if (!HasAuthority() || bHasDetonated)
	{
		return;
	}

	bHasDetonated = true;

	UWorld* World = GetWorld();
	if (World)
	{
		World->GetTimerManager().ClearTimer(FuseTimerHandle);
	}

	const FVector BlastLocation = GetActorLocation();
	const ACrazySailorsGameState* CSGameState = World ? World->GetGameState<ACrazySailorsGameState>() : nullptr;
	const UCrazySailorsTuningDataAsset* Tuning = CSGameState ? CSGameState->DuelTuning.Get() : nullptr;

	const float BlastRadius = Tuning ? FMath::Max(50.f, Tuning->KegBlastRadius) : 500.f;
	const float ShipDamage = Tuning ? FMath::Max(0.f, Tuning->KegShipDamage) : 65.f;
	const float KnockbackImpulse = Tuning ? FMath::Max(0.f, Tuning->KegKnockbackImpulse) : 1100.f;
	const float BlastStunDuration = Tuning ? FMath::Max(0.f, Tuning->BlastStunDuration) : 1.25f;

	if (World)
	{
		TArray<FOverlapResult> Overlaps;
		FCollisionObjectQueryParams ObjectQueryParams;
		ObjectQueryParams.AddObjectTypesToQuery(ECC_Pawn);
		ObjectQueryParams.AddObjectTypesToQuery(ECC_WorldDynamic);
		ObjectQueryParams.AddObjectTypesToQuery(ECC_WorldStatic);

		FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(PowderKegBlast), false, this);
		World->OverlapMultiByObjectType(
			Overlaps,
			BlastLocation,
			FQuat::Identity,
			ObjectQueryParams,
			FCollisionShape::MakeSphere(BlastRadius),
			QueryParams);

		TSet<AShipActor*> DamagedShips;
		TSet<ASailorCharacterBase*> LaunchedSailors;

		for (const FOverlapResult& Result : Overlaps)
		{
			AActor* HitActor = Result.GetActor();
			if (!IsValid(HitActor))
			{
				continue;
			}

			if (ASailorCharacterBase* HitSailor = Cast<ASailorCharacterBase>(HitActor))
			{
				if (!LaunchedSailors.Contains(HitSailor))
				{
					LaunchedSailors.Add(HitSailor);
					FVector Dir = (HitSailor->GetActorLocation() - BlastLocation).GetSafeNormal();
					if (Dir.IsNearlyZero())
					{
						Dir = FVector::UpVector;
					}
					const FVector LaunchVelocity = (Dir * KnockbackImpulse) + FVector(0.f, 0.f, 450.f);
					if (USailorHazardComponent* HazardComp = HitSailor->GetSailorHazardComponent())
					{
						HazardComp->ApplyBlastStun(LaunchVelocity, BlastStunDuration);
					}
				}
				continue;
			}

			AShipActor* HitShip = Cast<AShipActor>(HitActor);
			if (!HitShip)
			{
				if (const AShipPlank* HitPlank = Cast<AShipPlank>(HitActor))
				{
					HitShip = HitPlank->GetOwningShip();
				}
				else if (const ABroadsideCannon* HitCannon = Cast<ABroadsideCannon>(HitActor))
				{
					HitShip = HitCannon->OwnerShip.Get();
				}
				else
				{
					HitShip = Cast<AShipActor>(HitActor->GetAttachParentActor());
				}
			}

			if (HitShip && HitShip->GetShipTeam() != OwnerTeam && !DamagedShips.Contains(HitShip))
			{
				DamagedShips.Add(HitShip);
				HitShip->ApplyShipHit(ShipDamage);
			}
		}
	}

	if (ProjectileMovement)
	{
		ProjectileMovement->StopMovementImmediately();
	}
	if (CollisionSphere)
	{
		CollisionSphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	if (KegMesh)
	{
		KegMesh->SetVisibility(false, true);
	}

	NetMulticast_PlayExplosionFX(BlastLocation);
	SetLifeSpan(0.25f);
}

void APowderKeg::OnKegHit(UPrimitiveComponent* HitComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit)
{
	if (!HasAuthority() || bHasDetonated || !OtherActor || OtherActor == this || OtherActor == GetOwner())
	{
		return;
	}

	if (ProjectileMovement)
	{
		ProjectileMovement->StopMovementImmediately();
		ProjectileMovement->ProjectileGravityScale = 0.f;
	}
}

void APowderKeg::NetMulticast_PlayExplosionFX_Implementation(FVector_NetQuantize BlastLocation)
{
	BP_OnKegDetonated(FVector(BlastLocation));
}
