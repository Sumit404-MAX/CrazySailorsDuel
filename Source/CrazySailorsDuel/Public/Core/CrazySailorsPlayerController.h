// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "CrazySailorsPlayerController.generated.h"

/**
 * Sailor PlayerController with non-shipping dev harness bindings for role/team swap and net-state verification.
 */
UCLASS()
class CRAZYSAILORSDUEL_API ACrazySailorsPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ACrazySailorsPlayerController();

protected:
	virtual void SetupInputComponent() override;

#if !UE_BUILD_SHIPPING
private:
	void HandleDebugSwapRole();
	void HandleDebugSwapTeam();
	void HandleDebugPrintStatus();
#endif
};
