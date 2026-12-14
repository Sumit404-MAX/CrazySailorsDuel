// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "Core/ECrazySailorsTypes.h"
#include "CrazySailorsPlayerState.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnSailorIdentityChanged, ESailorTeam, NewTeam, ESailorRole, NewRole);

/**
 * Replicated sailor team and role state.
 */
UCLASS()
class CRAZYSAILORSDUEL_API ACrazySailorsPlayerState : public APlayerState
{
	GENERATED_BODY()

public:
	ACrazySailorsPlayerState();

	UPROPERTY(BlueprintAssignable, Category = "Sailor")
	FOnSailorIdentityChanged OnSailorIdentityChanged;

	UPROPERTY(ReplicatedUsing = OnRep_Team, BlueprintReadOnly, Category = "Sailor")
	ESailorTeam Team = ESailorTeam::None;

	UPROPERTY(ReplicatedUsing = OnRep_Role, BlueprintReadOnly, Category = "Sailor")
	ESailorRole SailorRole = ESailorRole::None;

	void SetTeam(ESailorTeam NewTeam);
	void SetRole(ESailorRole NewRole);

	UFUNCTION(Server, Reliable, BlueprintCallable, Category = "Sailor")
	void Server_RequestSwapRole();

	UFUNCTION(Server, Reliable, BlueprintCallable, Category = "Sailor")
	void Server_RequestSwapTeam();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	UFUNCTION()
	void OnRep_Team();

	UFUNCTION()
	void OnRep_Role();
};
