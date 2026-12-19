// Copyright Epic Games, Inc. All Rights Reserved.

#include "Combat/Projectiles/CannonballProjectile.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "CrazySailorsDuel.h"
#include "Engine/CollisionProfile.h"
#include "Engine/EngineTypes.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Ship/ShipActor.h"
#include "Ship/ShipPlank.h"

ACannonballProjectile::ACannonballProjectile()
{
	PrimaryActorTick.bCanEverTick = false;

	// TODO(SUMIT-PILOT-GATE-1): Enable actor and movement replication so spawned cannonballs sync to all clients:
	   bReplicates = true;
	   SetReplicateMovement(true);

	CollisionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("CollisionSphere"));
	CollisionSphere->InitSphereRadius(18.f);
	CollisionSphere->SetCollisionProfileName(TEXT("Projectile"));
	CollisionSphere->SetNotifyRigidBodyCollision(true);
	RootComponent = CollisionSphere;

	BallMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BallMesh"));
	BallMesh->SetupAttachment(CollisionSphere);
	BallMesh->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	BallMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	ProjectileMovement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("ProjectileMovement"));
	ProjectileMovement->UpdatedComponent = CollisionSphere;
	ProjectileMovement->bRotationFollowsVelocity = true;
	ProjectileMovement->InitialSpeed = 2600.f;
	ProjectileMovement->MaxSpeed = 4000.f;
	ProjectileMovement->ProjectileGravityScale = 0.35f;
}

void ACannonballProjectile::BeginPlay()
{
	Super::BeginPlay();

	if (CollisionSphere)
	{
		CollisionSphere->OnComponentHit.AddUniqueDynamic(this, &ACannonballProjectile::OnProjectileHit);
		if (AActor* OwnerActor = GetOwner())
		{
			CollisionSphere->IgnoreActorWhenMoving(OwnerActor, true);
		}
	}
}

void ACannonballProjectile::InitProjectile(ESailorTeam InTeam, AActor* MuzzleCannon, float InSpeed, float InGravityScale, float InDamage)
{
	OwningTeam = InTeam;
	DamageAmount = InDamage;

	if (CollisionSphere && MuzzleCannon)
	{
		CollisionSphere->IgnoreActorWhenMoving(MuzzleCannon, true);
	}

	if (ProjectileMovement)
	{
		const float ClampedSpeed = FMath::Max(0.f, InSpeed);
		ProjectileMovement->InitialSpeed = ClampedSpeed;
		ProjectileMovement->MaxSpeed = FMath::Max(ProjectileMovement->MaxSpeed, ClampedSpeed);
		ProjectileMovement->ProjectileGravityScale = FMath::Max(0.f, InGravityScale);
		ProjectileMovement->Velocity = GetActorForwardVector() * ClampedSpeed;
		ProjectileMovement->UpdateComponentVelocity();
	}

	SetLifeSpan(6.0f);
}

void ACannonballProjectile::OnProjectileHit(UPrimitiveComponent* HitComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit)
{
	// TODO(SUMIT-PILOT-GATE-2): Implement server-authoritative cannonball impact + friendly-fire guard:
	// (a) Server guard: 
	if (!HasAuthority()) return;
	if (!OtherActor || OtherActor == this || OtherActor == GetOwner()) { return; }
	// (b) Cast OtherActor to AShipPlank; check valid Plank, Plank->GetOwningShip(), and enemy team (PlankTeam != OwningTeam).
	if (AShipPlank* HitPlank = Cast<AShipPlank>(OtherActor)) 
	{
		AShipActor* PlankShip = HitPlank->GetOwningShip();

		if (PlankShip && PlankShip->GetShipTeam() == OwningTeam) return;
		else HitPlank->DamagePlank(DamageAmount);

	}
	// (c) On enemy plank hit, call Plank->DamagePlank(DamageAmount).
	
	else if (AShipActor* HitShip = Cast<AShipActor>(OtherActor))
	{
		if (HitShip->GetShipTeam() == OwningTeam)
		{
			return;
		}

		AShipPlank* ActiveRepairPlank = nullptr;
		AShipPlank* NearestPlank = nullptr;
		float BestActiveRepairDistSq = FMath::Square(450.f);
		float NearestDistSq = 0.f;
		const FVector ImpactPoint = Hit.ImpactPoint;

		if (UWorld* World = GetWorld())
		{
			for (TActorIterator<AShipPlank> It(World); It; ++It)
			{
				AShipPlank* CandidatePlank = *It;
				if (!IsValid(CandidatePlank) || CandidatePlank->GetOwningShip() != HitShip)
				{
					continue;
				}

				const float DistSq = FVector::DistSquared(CandidatePlank->GetActorLocation(), ImpactPoint);
				if (CandidatePlank->GetActiveRepairer() != nullptr && DistSq <= BestActiveRepairDistSq)
				{
					BestActiveRepairDistSq = DistSq;
					ActiveRepairPlank = CandidatePlank;
				}

				if (!NearestPlank || DistSq < NearestDistSq)
				{
					NearestDistSq = DistSq;
					NearestPlank = CandidatePlank;
				}
			}
		}

		if (AShipPlank* TargetPlank = ActiveRepairPlank ? ActiveRepairPlank : NearestPlank)
		{
			TargetPlank->DamagePlank(DamageAmount);
		}
		else
		{
			HitShip->ApplyShipHit(DamageAmount);
		}
	}
	// (d) Call Destroy(); on any valid non-friendly hit (skip destroying on friendly plank/ship).
	Destroy();
}
