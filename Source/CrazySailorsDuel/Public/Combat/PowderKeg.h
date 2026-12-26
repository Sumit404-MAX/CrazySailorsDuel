// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/ECrazySailorsTypes.h"
#include "Engine/NetSerialization.h"
#include "Engine/TimerHandle.h"
#include "PowderKeg.generated.h"

class UPrimitiveComponent;
class UProjectileMovementComponent;
class USphereComponent;
class UStaticMeshComponent;
struct FHitResult;

/**
 * Replicated throwable powder keg with fuse detonation and server-authoritative blast impact.
 */
UCLASS()
class CRAZYSAILORSDUEL_API APowderKeg : public AActor
{
	GENERATED_BODY()

public:
	APowderKeg();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Keg")
	TObjectPtr<USphereComponent> CollisionSphere;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Keg")
	TObjectPtr<UStaticMeshComponent> KegMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Keg")
	TObjectPtr<UProjectileMovementComponent> ProjectileMovement;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Keg")
	ESailorTeam OwnerTeam = ESailorTeam::None;

	void InitKeg(ESailorTeam InOwnerTeam, const FVector& LaunchVelocity);

	UFUNCTION(BlueprintCallable, Category = "Keg")
	void Detonate();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION()
	void OnKegHit(UPrimitiveComponent* HitComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit);

	UFUNCTION(NetMulticast, Unreliable)
	void NetMulticast_PlayExplosionFX(FVector_NetQuantize BlastLocation);

	UFUNCTION(BlueprintImplementableEvent, Category = "Keg")
	void BP_OnKegDetonated(FVector BlastLocation);

	bool bHasDetonated = false;
	FTimerHandle FuseTimerHandle;
};
