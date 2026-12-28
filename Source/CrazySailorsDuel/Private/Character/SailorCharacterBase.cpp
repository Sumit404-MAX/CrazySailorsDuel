// Copyright Epic Games, Inc. All Rights Reserved.

#include "Character/SailorCharacterBase.h"
#include "Camera/CameraComponent.h"
#include "Combat/CaptainGrappleComponent.h"
#include "Combat/CaptainReflectComponent.h"
#include "Combat/SailorHazardComponent.h"
#include "Combat/ShipwrightKegComponent.h"
#include "Components/InputComponent.h"
#include "Core/CrazySailorsGameState.h"
#include "Core/CrazySailorsPlayerState.h"
#include "Core/CrazySailorsTuningDataAsset.h"
#include "CrazySailorsDuel.h"
#include "Engine/Engine.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputCoreTypes.h"
#include "InputMappingContext.h"
#include "Interaction/ShipInteractable.h"
#include "Net/UnrealNetwork.h"
#include "Ship/ShipActor.h"
#include "Ship/ShipHullComponent.h"
#include "Ship/ShipPlank.h"
#include "TimerManager.h"

ASailorCharacterBase::ASailorCharacterBase()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	SetReplicateMovement(true);

	CaptainGrappleComponent = CreateDefaultSubobject<UCaptainGrappleComponent>(TEXT("CaptainGrappleComponent"));
	CaptainReflectComponent = CreateDefaultSubobject<UCaptainReflectComponent>(TEXT("CaptainReflectComponent"));
	ShipwrightKegComponent = CreateDefaultSubobject<UShipwrightKegComponent>(TEXT("ShipwrightKegComponent"));
	SailorHazardComponent = CreateDefaultSubobject<USailorHazardComponent>(TEXT("SailorHazardComponent"));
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
	ApplyStunInputState(false);
	StopHoverTraceTimer();

	if (HasAuthority())
	{
		CancelRepair();
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().ClearTimer(StunTimerHandle);
		}
	}

	Super::EndPlay(EndPlayReason);
}

void ASailorCharacterBase::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ASailorCharacterBase, bIsRepairing);
	DOREPLIFETIME(ASailorCharacterBase, bIsStunned);
}

void ASailorCharacterBase::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	if (!PlayerInputComponent)
	{
		return;
	}

	UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent);

	if (InteractAction)
	{
		if (EnhancedInputComponent)
		{
			EnhancedInputComponent->BindAction(InteractAction, ETriggerEvent::Started, this, &ASailorCharacterBase::TryInteract);
		}
	}
	else
	{
		PlayerInputComponent->BindKey(EKeys::E, IE_Pressed, this, &ASailorCharacterBase::TryInteract);
	}

	if (ReflectAction && EnhancedInputComponent)
	{
		EnhancedInputComponent->BindAction(ReflectAction, ETriggerEvent::Started, this, &ASailorCharacterBase::HandleReflectInput);
	}

	if (GrappleAction)
	{
		if (EnhancedInputComponent)
		{
			EnhancedInputComponent->BindAction(GrappleAction, ETriggerEvent::Started, this, &ASailorCharacterBase::HandleGrappleInput);
		}
	}
	else
	{
		PlayerInputComponent->BindKey(EKeys::Q, IE_Pressed, this, &ASailorCharacterBase::HandleGrappleInput);
	}

#if !UE_BUILD_SHIPPING
	PlayerInputComponent->BindKey(EKeys::Four, IE_Pressed, this, &ASailorCharacterBase::HandleDebugDamageKey);
#endif
}

void ASailorCharacterBase::NotifyControllerChanged()
{
	Super::NotifyControllerChanged();

	bStunMoveInputIgnored = false;
	ApplyStunInputState(bIsStunned);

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
	if (HasAuthority() && bIsRepairing && NewRole != ESailorRole::Shipwright)
	{
		CancelRepair();
	}

	BP_OnSailorIdentityUpdated(NewTeam, NewRole);
}

void ASailorCharacterBase::DoMove(float Right, float Forward)
{
	if (bIsStunned || IsOverboard())
	{
		return;
	}

	Super::DoMove(Right, Forward);
}

void ASailorCharacterBase::DoJumpStart()
{
	if (bIsStunned || IsOverboard())
	{
		return;
	}

	Super::DoJumpStart();
}

bool ASailorCharacterBase::IsOverboard() const
{
	return SailorHazardComponent && SailorHazardComponent->IsOverboard();
}

AShipPlank* ASailorCharacterBase::GetActiveRepairPlank() const
{
	return ActiveRepairPlank.Get();
}

void ASailorCharacterBase::StartHammerRepair(AShipPlank* TargetPlank)
{
	if (!HasAuthority() || !TargetPlank || bIsStunned)
	{
		return;
	}

	if (GetSailorRole() != ESailorRole::Shipwright || !TargetPlank->IsDamaged())
	{
		return;
	}

	const AShipActor* Ship = TargetPlank->GetOwningShip();
	if (!Ship || Ship->GetShipTeam() == ESailorTeam::None || Ship->GetShipTeam() != GetSailorTeam())
	{
		return;
	}

	if (const UShipHullComponent* Hull = Ship->GetHullComponent())
	{
		if (Hull->IsSunk())
		{
			return;
		}
	}

	if (const ASailorCharacterBase* CurrentPlankRepairer = TargetPlank->GetActiveRepairer())
	{
		if (CurrentPlankRepairer != this && CurrentPlankRepairer->IsRepairing())
		{
			return;
		}
	}

	const float MaxDistance = GetMaxRepairDistance();
	if (GetDistanceSquaredToPlank(TargetPlank) > FMath::Square(MaxDistance))
	{
		return;
	}

	if (bIsRepairing)
	{
		if (ActiveRepairPlank.Get() == TargetPlank)
		{
			return;
		}
		CancelRepair();
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	ActiveRepairPlank = TargetPlank;
	TargetPlank->SetActiveRepairer(this);
	bIsRepairing = true;
	OnRep_IsRepairing();

	FTimerManager& TimerManager = World->GetTimerManager();
	TimerManager.SetTimer(
		RepairTimerHandle,
		this,
		&ASailorCharacterBase::OnRepairTimerCompleted,
		GetHammerRepairDuration(),
		false);

	TimerManager.SetTimer(
		RepairDistanceCheckHandle,
		this,
		&ASailorCharacterBase::CheckRepairDistance,
		0.1f,
		true);
}

void ASailorCharacterBase::CancelRepair()
{
	if (!HasAuthority())
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		FTimerManager& TimerManager = World->GetTimerManager();
		TimerManager.ClearTimer(RepairTimerHandle);
		TimerManager.ClearTimer(RepairDistanceCheckHandle);
	}

	if (AShipPlank* Plank = ActiveRepairPlank.Get())
	{
		Plank->ClearActiveRepairer(this);
	}
	ActiveRepairPlank.Reset();

	if (bIsRepairing)
	{
		bIsRepairing = false;
		OnRep_IsRepairing();
	}
}

void ASailorCharacterBase::InterruptRepair(float StunDuration)
{
	if (!HasAuthority())
	{
		return;
	}

	CancelRepair();

	if (StunDuration > 0.f)
	{
		const bool bWasStunned = bIsStunned;
		bIsStunned = true;

		if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
		{
			MoveComp->StopMovementImmediately();
		}

		if (!bWasStunned)
		{
			OnRep_IsStunned();
		}

		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().SetTimer(
				StunTimerHandle,
				this,
				&ASailorCharacterBase::OnStunEnded,
				StunDuration,
				false);
		}
	}
}

void ASailorCharacterBase::ApplyStunForDuration(float StunDuration)
{
	if (!HasAuthority() || StunDuration <= 0.f)
	{
		return;
	}

	if (bIsRepairing)
	{
		CancelRepair();
	}

	bIsStunned = true;
	ApplyStunInputState(true);
	OnRep_IsStunned();

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(
			StunTimerHandle,
			this,
			&ASailorCharacterBase::OnStunEnded,
			StunDuration,
			false);
	}
}

void ASailorCharacterBase::CheckRepairDistance()
{
	if (!HasAuthority())
	{
		return;
	}

	AShipPlank* Plank = ActiveRepairPlank.Get();
	if (!bIsRepairing || bIsStunned || !Plank || !Plank->IsDamaged() || GetSailorRole() != ESailorRole::Shipwright)
	{
		CancelRepair();
		return;
	}

	const AShipActor* Ship = Plank->GetOwningShip();
	if (!Ship || Ship->GetShipTeam() != GetSailorTeam())
	{
		CancelRepair();
		return;
	}

	if (const UShipHullComponent* Hull = Ship->GetHullComponent())
	{
		if (Hull->IsSunk())
		{
			CancelRepair();
			return;
		}
	}

	const float MaxDistance = GetMaxRepairDistance();
	if (GetDistanceSquaredToPlank(Plank) > FMath::Square(MaxDistance))
	{
		CancelRepair();
	}
}

void ASailorCharacterBase::OnRepairTimerCompleted()
{
	// TODO(SUMIT_PILOT_GATE): Implement server-authoritative hammer repair completion:
	//   - Available helpers / members:
	//       HasAuthority(), ActiveRepairPlank (TWeakObjectPtr<AShipPlank>)
	//       GetHammerRepairPlankRestore() (float from DA_DuelTuning, default 35.0f)
	//       RepairDistanceCheckHandle (FTimerHandle), bIsRepairing (bool), OnRep_IsRepairing(), CancelRepair()
	//   - Steps:
	//       if (!HasAuthority() || !ActiveRepairPlank.IsValid()) { CancelRepair(); return; }
	//       AShipPlank* Plank = ActiveRepairPlank.Get();
	//       Plank->RepairPlank(GetHammerRepairPlankRestore());
	//       Plank->ClearActiveRepairer(this);
	//       ActiveRepairPlank.Reset();
	//       bIsRepairing = false;
	//       if (UWorld* World = GetWorld()) { World->GetTimerManager().ClearTimer(RepairDistanceCheckHandle); }
	//       OnRep_IsRepairing();

	if (!HasAuthority())
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(RepairTimerHandle);
		World->GetTimerManager().ClearTimer(RepairDistanceCheckHandle);
	}

	if (AShipPlank* TargetPlank = ActiveRepairPlank.Get())
	{
		const float RestoreAmount = GetHammerRepairPlankRestore(); // match exact helper from TODO comment
		TargetPlank->ClearActiveRepairer(this);
		TargetPlank->RepairPlank(RestoreAmount);
	}

	ActiveRepairPlank.Reset();
	bIsRepairing = false;
	OnRep_IsRepairing();
}

void ASailorCharacterBase::OnStunEnded()
{
	if (!HasAuthority())
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(StunTimerHandle);
	}

	if (bIsStunned)
	{
		bIsStunned = false;
		OnRep_IsStunned();
	}
}

void ASailorCharacterBase::OnRep_IsRepairing()
{
	if (bIsRepairing)
	{
		const UWorld* World = GetWorld();
		LocalRepairStartTime = World ? static_cast<float>(World->GetTimeSeconds()) : -1.f;
	}
	else
	{
		LocalRepairStartTime = -1.f;
	}

	UE_LOG(LogCrazySailorsDuel, Log, TEXT("[%s][Sailor] %s bIsRepairing -> %s"),
		HasAuthority() ? TEXT("Server") : TEXT("Client"),
		*GetName(),
		bIsRepairing ? TEXT("true") : TEXT("false"));

#if !UE_BUILD_SHIPPING
	if (GEngine && IsLocallyControlled())
	{
		GEngine->AddOnScreenDebugMessage(102, 1.5f, bIsRepairing ? FColor::Yellow : FColor::Green,
			bIsRepairing ? TEXT("Hammer Repairing...") : TEXT("Repair Ended"));
	}
#endif

	BP_OnRepairStateChanged(bIsRepairing);
}

void ASailorCharacterBase::OnRep_IsStunned()
{
	if (bIsStunned)
	{
		if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
		{
			MoveComp->StopMovementImmediately();
		}

		ApplyStunInputState(true);

		if (IsLocallyControlled())
		{
			CurrentHoveredInteractable.Reset();
			CachedHoveredPromptText = FText::GetEmpty();
			bCachedHoveredPromptBlocked = false;
		}
	}
	else
	{
		ApplyStunInputState(false);
	}

	UE_LOG(LogCrazySailorsDuel, Log, TEXT("[%s][Sailor] %s bIsStunned -> %s"),
		HasAuthority() ? TEXT("Server") : TEXT("Client"),
		*GetName(),
		bIsStunned ? TEXT("true") : TEXT("false"));

#if !UE_BUILD_SHIPPING
	if (GEngine && IsLocallyControlled())
	{
		GEngine->AddOnScreenDebugMessage(103, 1.5f, bIsStunned ? FColor::Red : FColor::Green,
			bIsStunned ? TEXT("STUNNED! Movement & Interact Disabled") : TEXT("Stun Recovered"));
	}
#endif

	BP_OnStunStateChanged(bIsStunned);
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

float ASailorCharacterBase::GetRepairProgressNormalized() const
{
	if (!bIsRepairing || LocalRepairStartTime < 0.f)
	{
		return 0.f;
	}

	const UWorld* World = GetWorld();
	const float RepairDuration = GetHammerRepairDuration();
	if (!World || RepairDuration <= 0.f)
	{
		return 0.f;
	}

	const float Elapsed = static_cast<float>(World->GetTimeSeconds()) - LocalRepairStartTime;
	return FMath::Clamp(Elapsed / RepairDuration, 0.f, 1.f);
}

FText ASailorCharacterBase::GetSailorTeamDisplayText() const
{
	switch (GetSailorTeam())
	{
	case ESailorTeam::TeamA:
		return NSLOCTEXT("SailorCharacterBase", "TeamADisplay", "Team A (Port)");
	case ESailorTeam::TeamB:
		return NSLOCTEXT("SailorCharacterBase", "TeamBDisplay", "Team B (Starboard)");
	default:
		return NSLOCTEXT("SailorCharacterBase", "TeamNoneDisplay", "None");
	}
}

FText ASailorCharacterBase::GetSailorRoleDisplayText() const
{
	switch (GetSailorRole())
	{
	case ESailorRole::Captain:
		return NSLOCTEXT("SailorCharacterBase", "RoleCaptainDisplay", "Captain");
	case ESailorRole::Shipwright:
		return NSLOCTEXT("SailorCharacterBase", "RoleShipwrightDisplay", "Shipwright");
	default:
		return NSLOCTEXT("SailorCharacterBase", "RoleNoneDisplay", "None");
	}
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
	CachedHoveredPromptText = FText::GetEmpty();
	bCachedHoveredPromptBlocked = false;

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

	if (bIsStunned)
	{
		CurrentHoveredInteractable.Reset();
		CachedHoveredPromptText = FText::GetEmpty();
		bCachedHoveredPromptBlocked = false;
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		CurrentHoveredInteractable.Reset();
		CachedHoveredPromptText = FText::GetEmpty();
		bCachedHoveredPromptBlocked = false;
		return;
	}

	const FVector TraceStart = GetInteractTraceOrigin();
	const FVector TraceEnd = TraceStart + (GetInteractTraceDirection() * GetInteractTraceRange());

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(FPPInteractTrace), false, this);
	FHitResult HitResult;
	const bool bHit = World->LineTraceSingleByChannel(HitResult, TraceStart, TraceEnd, ECC_Visibility, QueryParams);

	AActor* ValidInteractable = nullptr;
	FText HoveredBlockedPrompt;
	if (bHit)
	{
		AActor* HitActor = HitResult.GetActor();
		if (HitActor && HitActor->Implements<UShipInteractable>())
		{
			if (IShipInteractable::Execute_CanInteract(HitActor, this))
			{
				ValidInteractable = HitActor;
			}
			else if (HitActor->IsA<AShipPlank>())
			{
				HoveredBlockedPrompt = IShipInteractable::Execute_GetInteractPrompt(HitActor, this);
			}
		}
	}

	CurrentHoveredInteractable = ValidInteractable;

	if (ValidInteractable)
	{
		const FText PromptText = IShipInteractable::Execute_GetInteractPrompt(ValidInteractable, this);
		CachedHoveredPromptText = PromptText;
		bCachedHoveredPromptBlocked = false;

		if (GEngine && !PromptText.IsEmpty())
		{
			GEngine->AddOnScreenDebugMessage(101, 0.15f, FColor::Cyan, PromptText.ToString());
		}
	}
	else if (!HoveredBlockedPrompt.IsEmpty())
	{
		CachedHoveredPromptText = HoveredBlockedPrompt;
		bCachedHoveredPromptBlocked = true;

		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(101, 0.15f, FColor::Orange, HoveredBlockedPrompt.ToString());
		}
	}
	else
	{
		CachedHoveredPromptText = FText::GetEmpty();
		bCachedHoveredPromptBlocked = false;
	}
}

void ASailorCharacterBase::TryInteract()
{
	if (!IsLocallyControlled() || bIsStunned || IsOverboard())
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

void ASailorCharacterBase::HandleReflectInput()
{
	if (IsOverboard())
	{
		return;
	}

	if (GetSailorRole() == ESailorRole::Shipwright)
	{
		if (ShipwrightKegComponent)
		{
			ShipwrightKegComponent->TryDeployKeg();
		}
		return;
	}

	if (CaptainReflectComponent)
	{
		CaptainReflectComponent->TryReflect();
	}
}

void ASailorCharacterBase::HandleGrappleInput()
{
	if (CaptainGrappleComponent)
	{
		CaptainGrappleComponent->TryGrapple();
	}
}

void ASailorCharacterBase::Server_Interact_Implementation(AActor* TargetActor)
{
	if (bIsStunned || !TargetActor || !TargetActor->Implements<UShipInteractable>())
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

const UCrazySailorsTuningDataAsset* ASailorCharacterBase::GetDuelTuning() const
{
	const UWorld* World = GetWorld();
	const ACrazySailorsGameState* CSGameState = World ? World->GetGameState<ACrazySailorsGameState>() : nullptr;
	return CSGameState ? CSGameState->DuelTuning.Get() : nullptr;
}

float ASailorCharacterBase::GetInteractTraceRange() const
{
	if (const UCrazySailorsTuningDataAsset* Tuning = GetDuelTuning())
	{
		return FMath::Max(50.f, Tuning->InteractTraceRange);
	}

	return 300.f;
}

float ASailorCharacterBase::GetInteractTraceInterval() const
{
	if (const UCrazySailorsTuningDataAsset* Tuning = GetDuelTuning())
	{
		return FMath::Max(0.02f, Tuning->InteractTraceInterval);
	}

	return 0.1f;
}

float ASailorCharacterBase::GetHammerRepairDuration() const
{
	if (const UCrazySailorsTuningDataAsset* Tuning = GetDuelTuning())
	{
		return FMath::Max(0.1f, Tuning->HammerRepairDuration);
	}

	return 2.0f;
}

float ASailorCharacterBase::GetHammerRepairPlankRestore() const
{
	if (const UCrazySailorsTuningDataAsset* Tuning = GetDuelTuning())
	{
		return FMath::Max(0.f, Tuning->HammerRepairPlankRestore);
	}

	return 35.0f;
}

float ASailorCharacterBase::GetMaxRepairDistance() const
{
	if (const UCrazySailorsTuningDataAsset* Tuning = GetDuelTuning())
	{
		return FMath::Max(50.f, Tuning->MaxRepairDistance);
	}

	return 350.0f;
}

float ASailorCharacterBase::GetDistanceSquaredToPlank(const AShipPlank* TargetPlank) const
{
	if (!TargetPlank)
	{
		return TNumericLimits<float>::Max();
	}

	const FVector SailorLocation = GetActorLocation();
	const FBox PlankBounds = TargetPlank->GetComponentsBoundingBox();
	const FVector ClosestPoint = PlankBounds.IsValid ? PlankBounds.GetClosestPointTo(SailorLocation) : TargetPlank->GetActorLocation();
	return FVector::DistSquared(SailorLocation, ClosestPoint);
}

void ASailorCharacterBase::ApplyStunInputState(bool bShouldIgnoreMove)
{
	AController* PC = GetController();
	if (!PC)
	{
		bStunMoveInputIgnored = false;
		return;
	}

	if (bShouldIgnoreMove && !bStunMoveInputIgnored)
	{
		PC->SetIgnoreMoveInput(true);
		bStunMoveInputIgnored = true;
	}
	else if (!bShouldIgnoreMove && bStunMoveInputIgnored)
	{
		PC->SetIgnoreMoveInput(false);
		bStunMoveInputIgnored = false;
	}
}
