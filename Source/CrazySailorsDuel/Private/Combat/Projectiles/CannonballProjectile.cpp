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
#include "Net/UnrealNetwork.h"
#include "Ship/ShipActor.h"
#include "Ship/ShipPlank.h"
#include "Character/SailorCharacterBase.h"
#include "Combat/BroadsideCannon.h"
#include "Combat/PowderKeg.h"
#include "Combat/SailorHazardComponent.h"
#include "Core/CrazySailorsGameState.h"
#include "Core/CrazySailorsTuningDataAsset.h"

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
	if (!OtherActor || OtherActor == this || OtherActor == GetOwner())
		return;
	if (APowderKeg* HitKeg = Cast<APowderKeg>(OtherActor))
	{
		HitKeg->Detonate();
		Destroy();
		return;
	}
	if (ASailorCharacterBase* HitSailor = Cast<ASailorCharacterBase>(OtherActor))
	{
		if (HitSailor->GetSailorTeam() == OwningTeam)
		{
			return;
		}

		const UWorld* World = GetWorld();
		const ACrazySailorsGameState* CSGameState = World ? World->GetGameState<ACrazySailorsGameState>() : nullptr;
		const UCrazySailorsTuningDataAsset* Tuning = CSGameState ? CSGameState->DuelTuning.Get() : nullptr;

		const float KnockbackImpulse = Tuning ? FMath::Max(0.f, Tuning->CannonKnockbackImpulse) : 900.f;
		const float UpwardBoost = Tuning ? Tuning->BlastLaunchUpwardBoost : 420.f;
		const float BlastStunDuration = Tuning ? FMath::Max(0.f, Tuning->BlastStunDuration) : 1.25f;

		FVector ProjectileDir = ProjectileMovement ? ProjectileMovement->Velocity.GetSafeNormal() : GetActorForwardVector().GetSafeNormal();
		if (ProjectileDir.IsNearlyZero())
		{
			ProjectileDir = GetActorForwardVector().GetSafeNormal();
		}

		const FVector LaunchVelocity = (ProjectileDir * KnockbackImpulse) + FVector(0.f, 0.f, UpwardBoost);
		if (USailorHazardComponent* HazardComp = HitSailor->GetSailorHazardComponent())
		{
			HazardComp->ApplyBlastStun(LaunchVelocity, BlastStunDuration);
		}

		Destroy();
		return;
	}
	
	// (b) Cast OtherActor to AShipPlank; check valid Plank, Plank->GetOwningShip(), and enemy team (PlankTeam != OwningTeam).
	if (AShipPlank* HitPlank = Cast<AShipPlank>(OtherActor)) 
	{
		AShipActor* PlankShip = HitPlank->GetOwningShip();

		if (PlankShip && PlankShip->GetShipTeam() == OwningTeam) return;
		else HitPlank->DamagePlank(DamageAmount);

	}
	// (c) On enemy plank hit, call Plank->DamagePlank(DamageAmount).
	
	else
	{
		AShipActor* HitShip = Cast<AShipActor>(OtherActor);
		if (!HitShip) 
		{
			if (const ABroadsideCannon* HitCannon = Cast<ABroadsideCannon>(OtherActor))
			{
				HitShip = HitCannon->OwnerShip.Get();
			}
			else
			{
				HitShip = Cast<AShipActor>(OtherActor->GetAttachParentActor());
			}
		}
		if(HitShip)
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
	}
	// (d) Call Destroy(); on any valid non-friendly hit (skip destroying on friendly plank/ship).
	Destroy();
}

void ACannonballProjectile::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ACannonballProjectile, RallyCount);
}

bool ACannonballProjectile::ReflectProjectile(ESailorTeam NewTeam, const FVector& ReflectDirection, float RallyBonusFraction, int32 MaxRallyStacks)
{
	// TODO(Sumit): Gate 2 Core Logic
	if (!HasAuthority() || !ProjectileMovement || NewTeam == ESailorTeam::None) 
		return false;

	float now = GetWorld()->GetTimeSeconds();
	if (now - LastReflectServerTime < 0.12f) 
		return false;

	SetOwner(nullptr);
	if(CollisionSphere)
		CollisionSphere->ClearMoveIgnoreActors();
	SetLifeSpan(6.0f);
	OwningTeam = NewTeam;
	LastReflectServerTime = now;

	const bool bCanStack = RallyCount < MaxRallyStacks;
	auto NewSpeed = ProjectileMovement->Velocity.Size();
	if (NewSpeed < 1.f) { NewSpeed = 2600.f; }
	if (bCanStack)
	{
		RallyCount++;
		const float Mult = 1.f + FMath::Max(0.f, RallyBonusFraction);
		DamageAmount *= Mult;
		NewSpeed *= Mult;
	}
	auto SafeDir = ReflectDirection.GetSafeNormal();
	if (SafeDir.IsNearlyZero())
		SafeDir = -ProjectileMovement->Velocity.GetSafeNormal();
	FRotator ReflectRot = SafeDir.Rotation();
	ReflectRot.Pitch = FMath::Clamp(ReflectRot.Pitch, -5.f, 10.f); 
	SafeDir = ReflectRot.Vector();

	if (ProjectileMovement->MaxSpeed > 0.f && NewSpeed > ProjectileMovement->MaxSpeed)
		ProjectileMovement->MaxSpeed = NewSpeed;

	ProjectileMovement->Velocity = SafeDir * NewSpeed;
	SetActorRotation(SafeDir.Rotation());
	ForceNetUpdate();
	NetMulticast_PlayReflectFX(RallyCount);

	return true;
}

void ACannonballProjectile::NetMulticast_PlayReflectFX_Implementation(int32 NewRallyCount)
{
	UE_LOG(LogCrazySailorsDuel, Log, TEXT("[%s][CannonballProjectile] %s reflected! RallyCount=%d"),
		HasAuthority() ? TEXT("Server") : TEXT("Client"),
		*GetName(),
		NewRallyCount);

	if (BallMesh) 
	{ 
		BallMesh->SetRelativeScale3D(FVector(1.f + 0.15f * NewRallyCount)); 
	}

	BP_OnProjectileReflected(NewRallyCount);
}
