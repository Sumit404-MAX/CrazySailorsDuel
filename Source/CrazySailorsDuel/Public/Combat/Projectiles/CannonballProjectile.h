// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/ECrazySailorsTypes.h"
#include "CannonballProjectile.generated.h"

class UPrimitiveComponent;
class UProjectileMovementComponent;
class USphereComponent;
class UStaticMeshComponent;
struct FHitResult;

/**
 * Replicated cannonball projectile fired from ABroadsideCannon against enemy ship planks.
 */
UCLASS()
class CRAZYSAILORSDUEL_API ACannonballProjectile : public AActor
{
	GENERATED_BODY()

public:
	ACannonballProjectile();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Projectile")
	TObjectPtr<USphereComponent> CollisionSphere;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Projectile")
	TObjectPtr<UStaticMeshComponent> BallMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Projectile")
	TObjectPtr<UProjectileMovementComponent> ProjectileMovement;

	UPROPERTY(BlueprintReadOnly, Category = "Projectile")
	ESailorTeam OwningTeam = ESailorTeam::None;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile")
	float DamageAmount = 35.f;

	UFUNCTION(BlueprintCallable, Category = "Projectile")
	void InitProjectile(ESailorTeam InTeam, AActor* MuzzleCannon, float InSpeed, float InGravityScale, float InDamage);

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void OnProjectileHit(UPrimitiveComponent* HitComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit);
};
