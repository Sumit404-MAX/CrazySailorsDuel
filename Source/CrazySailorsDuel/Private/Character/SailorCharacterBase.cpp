// Copyright Epic Games, Inc. All Rights Reserved.

#include "Character/SailorCharacterBase.h"
#include "Camera/CameraComponent.h"
#include "Components/InputComponent.h"
#include "Core/CrazySailorsGameState.h"
#include "Core/CrazySailorsPlayerState.h"
#include "Core/CrazySailorsTuningDataAsset.h"
#include "Engine/Engine.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputCoreTypes.h"
#include "InputMappingContext.h"
#include "Interaction/ShipInteractable.h"
#include "Ship/ShipActor.h"
#include "Ship/ShipPlank.h"
#include "TimerManager.h"

ASailorCharacterBase::ASailorCharacterBase()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	SetReplicateMovement(true);
}

void ASailorCharacterBase::BeginPlay()
{
	Super::BeginPlay();

	if (IsLocallyControlled())
	{
		StartHoverTraceTimer();
	}
}

void ASailorCharacterBase::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	StopHoverTraceTimer();
	Super::EndPlay(EndPlayReason);
}

void ASailorCharacterBase::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	if (!PlayerInputComponent)
	{
		return;
	}

	if (InteractAction)
	{
		if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
		{
			EnhancedInputComponent->BindAction(InteractAction, ETriggerEvent::Started, this, &ASailorCharacterBase::TryInteract);
		}
	}
	else
	{
		PlayerInputComponent->BindKey(EKeys::E, IE_Pressed, this, &ASailorCharacterBase::TryInteract);
	}

#if !UE_BUILD_SHIPPING
	PlayerInputComponent->BindKey(EKeys::Four, IE_Pressed, this, &ASailorCharacterBase::HandleDebugDamageKey);
#endif
}

void ASailorCharacterBase::NotifyControllerChanged()
{
	Super::NotifyControllerChanged();

	if (!IsLocallyControlled())
	{
		StopHoverTraceTimer();
		return;
	}

	if (const APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
		{
			for (UInputMappingContext* MappingContext : DefaultMappingContexts)
			{
				if (MappingContext)
				{
					Subsystem->AddMappingContext(MappingContext, 0);
				}
			}
		}
	}

	StartHoverTraceTimer();
}

void ASailorCharacterBase::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);
	BindToSailorPlayerState();
}

void ASailorCharacterBase::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();
	BindToSailorPlayerState();
}

void ASailorCharacterBase::BindToSailorPlayerState()
{
	ACrazySailorsPlayerState* PS = GetPlayerState<ACrazySailorsPlayerState>();
	if (!PS)
	{
		return;
	}

	if (BoundPlayerState.Get() != PS)
	{
		if (ACrazySailorsPlayerState* PrevPS = BoundPlayerState.Get())
		{
			PrevPS->OnSailorIdentityChanged.RemoveDynamic(this, &ASailorCharacterBase::HandleSailorIdentityChanged);
		}

		PS->OnSailorIdentityChanged.AddUniqueDynamic(this, &ASailorCharacterBase::HandleSailorIdentityChanged);
		BoundPlayerState = PS;
	}

	HandleSailorIdentityChanged(PS->Team, PS->SailorRole);
}

void ASailorCharacterBase::HandleSailorIdentityChanged(ESailorTeam NewTeam, ESailorRole NewRole)
{
	BP_OnSailorIdentityUpdated(NewTeam, NewRole);
}

ESailorTeam ASailorCharacterBase::GetSailorTeam() const
{
	const ACrazySailorsPlayerState* PS = GetPlayerState<ACrazySailorsPlayerState>();
	return PS ? PS->Team : ESailorTeam::None;
}

ESailorRole ASailorCharacterBase::GetSailorRole() const
{
	const ACrazySailorsPlayerState* PS = GetPlayerState<ACrazySailorsPlayerState>();
	return PS ? PS->SailorRole : ESailorRole::None;
}

void ASailorCharacterBase::StartHoverTraceTimer()
{
	if (!IsLocallyControlled())
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		FTimerManager& TimerManager = World->GetTimerManager();
		if (!TimerManager.IsTimerActive(HoverTraceTimerHandle))
		{
			TimerManager.SetTimer(
				HoverTraceTimerHandle,
				this,
				&ASailorCharacterBase::PerformFPPInteractTrace,
				GetInteractTraceInterval(),
				true);
		}
	}
}

void ASailorCharacterBase::StopHoverTraceTimer()
{
	CurrentHoveredInteractable.Reset();

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(HoverTraceTimerHandle);
	}
}

void ASailorCharacterBase::PerformFPPInteractTrace()
{
	if (!IsLocallyControlled())
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const FVector TraceStart = GetInteractTraceOrigin();
	const FVector TraceEnd = TraceStart + (GetInteractTraceDirection() * GetInteractTraceRange());

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(FPPInteractTrace), false, this);
	FHitResult HitResult;
	const bool bHit = World->LineTraceSingleByChannel(HitResult, TraceStart, TraceEnd, ECC_Visibility, QueryParams);

	AActor* ValidInteractable = nullptr;
	if (bHit)
	{
		AActor* HitActor = HitResult.GetActor();
		if (HitActor && HitActor->Implements<UShipInteractable>() && IShipInteractable::Execute_CanInteract(HitActor, this))
		{
			ValidInteractable = HitActor;
		}
	}

	CurrentHoveredInteractable = ValidInteractable;

	if (ValidInteractable && GEngine)
	{
		const FText PromptText = IShipInteractable::Execute_GetInteractPrompt(ValidInteractable, this);
		GEngine->AddOnScreenDebugMessage(101, 0.15f, FColor::Cyan, PromptText.ToString());
	}
}

void ASailorCharacterBase::TryInteract()
{
	if (!IsLocallyControlled())
	{
		return;
	}

	if (!CurrentHoveredInteractable.IsValid())
	{
		PerformFPPInteractTrace();
	}

	AActor* TargetActor = CurrentHoveredInteractable.Get();
	if (TargetActor && TargetActor->Implements<UShipInteractable>() && IShipInteractable::Execute_CanInteract(TargetActor, this))
	{
		Server_Interact(TargetActor);
	}
}

void ASailorCharacterBase::Server_Interact_Implementation(AActor* TargetActor)
{
	if (!TargetActor || !TargetActor->Implements<UShipInteractable>())
	{
		return;
	}

	const FVector TraceOrigin = GetInteractTraceOrigin();
	const FBox TargetBounds = TargetActor->GetComponentsBoundingBox();
	const FVector ClosestPoint = TargetBounds.IsValid ? TargetBounds.GetClosestPointTo(TraceOrigin) : TargetActor->GetActorLocation();
	const float AllowedRange = GetInteractTraceRange() + 50.f;

	if (FVector::DistSquared(TraceOrigin, ClosestPoint) > FMath::Square(AllowedRange))
	{
		return;
	}

	if (!IShipInteractable::Execute_CanInteract(TargetActor, this))
	{
		return;
	}

	IShipInteractable::Execute_OnInteract(TargetActor, this);
}

#if !UE_BUILD_SHIPPING
void ASailorCharacterBase::HandleDebugDamageKey()
{
	Server_DebugDamageHoveredOrEnemyShip();
}
#endif

void ASailorCharacterBase::Server_DebugDamageHoveredOrEnemyShip_Implementation()
{
#if !UE_BUILD_SHIPPING
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	constexpr float DebugHitDamage = 25.f;
	const FVector TraceStart = GetInteractTraceOrigin();
	const FVector TraceEnd = TraceStart + (GetInteractTraceDirection() * GetInteractTraceRange());

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(DebugDamageTrace), false, this);
	FHitResult HitResult;
	if (World->LineTraceSingleByChannel(HitResult, TraceStart, TraceEnd, ECC_Visibility, QueryParams))
	{
		AActor* HitActor = HitResult.GetActor();
		if (AShipPlank* HitPlank = Cast<AShipPlank>(HitActor))
		{
			HitPlank->DamagePlank(DebugHitDamage);
			if (GEngine)
			{
				GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Red,
					FString::Printf(TEXT("[Key 4] Damaged hovered ShipPlank (%s)"), *HitPlank->GetName()));
			}
			return;
		}

		if (AShipActor* HitShip = Cast<AShipActor>(HitActor))
		{
			HitShip->ApplyShipHit(DebugHitDamage);
			if (GEngine)
			{
				GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Red,
					FString::Printf(TEXT("[Key 4] Damaged hovered ShipActor (%s)"), *HitShip->GetName()));
			}
			return;
		}
	}

	const ESailorTeam MyTeam = GetSailorTeam();
	AShipActor* FallbackShip = nullptr;
	for (TActorIterator<AShipActor> It(World); It; ++It)
	{
		AShipActor* CandidateShip = *It;
		if (!CandidateShip)
		{
			continue;
		}

		if (MyTeam == ESailorTeam::None || CandidateShip->GetShipTeam() != MyTeam)
		{
			FallbackShip = CandidateShip;
			break;
		}

		if (!FallbackShip)
		{
			FallbackShip = CandidateShip;
		}
	}

	if (FallbackShip)
	{
		FallbackShip->ApplyShipHit(DebugHitDamage);
		if (GEngine)
		{
			const FString TeamStr = StaticEnum<ESailorTeam>()->GetDisplayNameTextByValue(static_cast<int64>(FallbackShip->GetShipTeam())).ToString();
			GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Red,
				FString::Printf(TEXT("[Key 4] Damaged enemy ShipActor (%s)"), *TeamStr));
		}
	}
	else if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Yellow, TEXT("[Key 4] No hovered ShipPlank or enemy AShipActor found in world."));
	}
#endif
}

FVector ASailorCharacterBase::GetInteractTraceOrigin() const
{
	if (IsLocallyControlled())
	{
		if (const UCameraComponent* Camera = GetFirstPersonCameraComponent())
		{
			return Camera->GetComponentLocation();
		}
	}

	return GetPawnViewLocation();
}

FVector ASailorCharacterBase::GetInteractTraceDirection() const
{
	if (IsLocallyControlled())
	{
		if (const UCameraComponent* Camera = GetFirstPersonCameraComponent())
		{
			return Camera->GetForwardVector();
		}
	}

	return GetBaseAimRotation().Vector();
}

float ASailorCharacterBase::GetInteractTraceRange() const
{
	const UWorld* World = GetWorld();
	const ACrazySailorsGameState* CSGameState = World ? World->GetGameState<ACrazySailorsGameState>() : nullptr;
	if (CSGameState && CSGameState->DuelTuning)
	{
		return FMath::Max(50.f, CSGameState->DuelTuning->InteractTraceRange);
	}

	return 300.f;
}

float ASailorCharacterBase::GetInteractTraceInterval() const
{
	const UWorld* World = GetWorld();
	const ACrazySailorsGameState* CSGameState = World ? World->GetGameState<ACrazySailorsGameState>() : nullptr;
	if (CSGameState && CSGameState->DuelTuning)
	{
		return FMath::Max(0.02f, CSGameState->DuelTuning->InteractTraceInterval);
	}

	return 0.1f;
}
