// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/ECrazySailorsTypes.h"
#include "ShipActor.generated.h"

class USceneComponent;
class UShipHullComponent;
class UStaticMeshComponent;

/**
 * Static walkable duel ship owning the authoritative 2-layer UShipHullComponent and team affiliation.
 */
UCLASS()
class CRAZYSAILORSDUEL_API AShipActor : public AActor
{
	GENERATED_BODY()

public:
	AShipActor();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ship")
	TObjectPtr<USceneComponent> ShipRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ship")
	TObjectPtr<UStaticMeshComponent> HullMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ship")
	TObjectPtr<USceneComponent> LadderReturnPoint;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ship")
	TObjectPtr<UShipHullComponent> HullComponent;

	UPROPERTY(EditAnywhere, Replicated, BlueprintReadOnly, Category = "Ship")
	ESailorTeam ShipTeam = ESailorTeam::None;

	UPROPERTY(ReplicatedUsing = OnRep_RemainingKegs, BlueprintReadOnly, Category = "Ship|Kegs")
	int32 RemainingKegs = 3;

	UFUNCTION(BlueprintPure, Category = "Ship")
	UShipHullComponent* GetHullComponent() const { return HullComponent; }

	UFUNCTION(BlueprintPure, Category = "Ship")
	ESailorTeam GetShipTeam() const { return ShipTeam; }

	UFUNCTION(BlueprintPure, Category = "Ship")
	FTransform GetLadderReturnTransform() const;

	UFUNCTION(BlueprintPure, Category = "Ship|Kegs")
	int32 GetRemainingKegs() const { return RemainingKegs; }

	UFUNCTION(BlueprintPure, Category = "Ship|Kegs")
	int32 GetMaxKegs() const;

	UFUNCTION(BlueprintCallable, Category = "Ship|Kegs")
	bool TryConsumeKeg();

	UFUNCTION(BlueprintCallable, Category = "Ship")
	void ApplyShipHit(float Damage);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void OnRep_RemainingKegs();
};
