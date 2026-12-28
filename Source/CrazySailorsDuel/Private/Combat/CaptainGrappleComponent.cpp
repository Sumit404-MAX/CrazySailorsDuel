// Copyright Epic Games, Inc. All Rights Reserved.

#include "Combat/CaptainGrappleComponent.h"
#include "Core/CrazySailorsGameState.h"
#include "Core/CrazySailorsTuningDataAsset.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "Net/UnrealNetwork.h"
#include "Character/SailorCharacterBase.h"
#include "Combat/SailorHazardComponent.h"
#include "DrawDebugHelpers.h"

UCaptainGrappleComponent::UCaptainGrappleComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UCaptainGrappleComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(UCaptainGrappleComponent, GrappleCooldownEndTime);
	DOREPLIFETIME(UCaptainGrappleComponent, LastGrappleMode);
}

float UCaptainGrappleComponent::GetGrappleCooldownRemaining() const
{
	if (GrappleCooldownEndTime <= 0.f)
	{
		return 0.f;
	}

	const UWorld* World = GetWorld();
	const AGameStateBase* GameState = World ? World->GetGameState() : nullptr;
	if (!GameState)
	{
		return 0.f;
	}

	const float ServerTime = static_cast<float>(GameState->GetServerWorldTimeSeconds());
	return FMath::Max(0.f, GrappleCooldownEndTime - ServerTime);
}

bool UCaptainGrappleComponent::IsGrappleOnCooldown() const
{
	return GetGrappleCooldownRemaining() > 0.f;
}

const UCrazySailorsTuningDataAsset* UCaptainGrappleComponent::GetDuelTuning() const
{
	const UWorld* World = GetWorld();
	const ACrazySailorsGameState* CSGameState = World ? World->GetGameState<ACrazySailorsGameState>() : nullptr;
	return CSGameState ? CSGameState->DuelTuning.Get() : nullptr;
}

void UCaptainGrappleComponent::TryGrapple()
{
	// TODO(Sumit): Validate local Captain role, stun/overboard/cooldown guards, read camera/aim direction, and call Server_TryGrapple(AimDir).
	ASailorCharacterBase* OwnerSailor = Cast<ASailorCharacterBase>(GetOwner());
	if (!OwnerSailor || OwnerSailor->GetSailorRole() != ESailorRole::Captain ||
		OwnerSailor->IsStunned() || OwnerSailor->IsOverboard() || IsGrappleOnCooldown())
		return;

	FVector EyeLoc;
	FRotator EyeRot;

	OwnerSailor->GetActorEyesViewPoint(EyeLoc, EyeRot);
	Server_TryGrapple(EyeRot.Vector().GetSafeNormal());
}

void UCaptainGrappleComponent::Server_TryGrapple_Implementation(FVector_NetQuantizeNormal AimDirection)
{
	// TODO(Sumit): Server-authoritative 3-in-1 grapple sweep/trace (TeammateRescue -> EnemyPull -> DeckAnchor), LaunchCharacter velocity/boost, CancelOverboardForRescue / ApplyStunForDuration, cooldown stamp, LastGrappleMode update, and NetMulticast_PlayGrappleFX.
	ASailorCharacterBase* OwnerSailor = Cast<ASailorCharacterBase>(GetOwner());
	if (!OwnerSailor || !OwnerSailor->HasAuthority() ||
		OwnerSailor->GetSailorRole() != ESailorRole::Captain ||
		OwnerSailor->IsStunned() || OwnerSailor->IsOverboard() ||
		IsGrappleOnCooldown())
		return;

	UWorld* World = GetWorld();
	const AGameStateBase* GS = World ? World->GetGameState() : nullptr;
	if (!World || !GS)
		return;

	const UCrazySailorsTuningDataAsset* Tuning = GetDuelTuning();
	const float Range = Tuning ? Tuning->GrappleRange : 2400.f;
	const float SweepRadius = Tuning ? Tuning->GrappleSweepRadius : 60.f;
	const float DeckPullSpeed = Tuning ? Tuning->GrappleDeckPullSpeed : 1400.f;
	const float RescuePullSpeed = Tuning ? Tuning->GrappleRescuePullSpeed : 1350.f;
	const float EnemyPullSpeed = Tuning ? Tuning->GrappleEnemyPullSpeed : 1150.f;
	const float UpwardBoost = Tuning ? Tuning->GrappleUpwardBoost : 480.f;
	const float EnemyStunDuration = Tuning ? Tuning->GrappleEnemyStunDuration : 0.85f;
	const float CooldownDuration = Tuning ? Tuning->GrappleCooldownDuration : 4.0f;

	FVector StartLoc; FRotator UnusedRot;
	OwnerSailor->GetActorEyesViewPoint(StartLoc, UnusedRot);

	FVector SafeDir = AimDirection.GetSafeNormal();
	if (SafeDir.IsNearlyZero())
	{
		SafeDir = UnusedRot.Vector().GetSafeNormal();
	}
	const FVector EndLoc = StartLoc + SafeDir * Range;

	// Pass OwnerSailor as ignored actor so the sphere sweep doesn't hit Captain's own capsule
	FCollisionQueryParams Params(SCENE_QUERY_STAT(CaptainGrapple), false, OwnerSailor);
	FHitResult HitResult;

	// Stage 1: Forgiving sphere sweep prioritizing Sailors over deck geometry
	const bool bHitPawn = World->SweepSingleByChannel(
		HitResult, StartLoc, EndLoc, FQuat::Identity,
		ECC_Pawn, FCollisionShape::MakeSphere(SweepRadius), Params);

	bool bHasValidHit = bHitPawn && Cast<ASailorCharacterBase>(HitResult.GetActor()) != nullptr;

	// Stage 2: Crisp line trace fallback for ship/deck anchor points
	if (!bHasValidHit)
	{
		HitResult.Reset();
		bHasValidHit = World->LineTraceSingleByChannel(HitResult, StartLoc, EndLoc, ECC_Visibility, Params);
	}

	if (!bHasValidHit)
	{
		return;
	}

	ASailorCharacterBase* HitSailor = Cast<ASailorCharacterBase>(HitResult.GetActor());
	EGrappleTargetType Mode = EGrappleTargetType::None;
	const FVector FXEnd = HitResult.ImpactPoint;

	if (HitSailor)
	{
		if (HitSailor->GetSailorTeam() == OwnerSailor->GetSailorTeam())
		{
			// Case A: Teammate Water Rescue (ignore non-overboard teammates)
			USailorHazardComponent* Hazard = HitSailor->GetSailorHazardComponent();
			if (!Hazard || !Hazard->IsOverboard())
			{
				return;
			}

			// Cancel overboard FIRST so MOVE_None -> MOVE_Walking and 7s ladder timer clears
			Hazard->CancelOverboardForRescue();

			const FVector PullDir = (OwnerSailor->GetActorLocation() - HitSailor->GetActorLocation()).GetSafeNormal();
			const FVector PullVel = PullDir * RescuePullSpeed + FVector(0.f, 0.f, UpwardBoost);
			HitSailor->LaunchCharacter(PullVel, true, true);
			Mode = EGrappleTargetType::TeammateRescue;
		}
		else
		{
			// Case B: Enemy Pull + Repair Interrupt / Short Stun
			if (HitSailor->IsRepairing())
			{
				HitSailor->InterruptRepair(EnemyStunDuration);
			}
			else
			{
				HitSailor->ApplyStunForDuration(EnemyStunDuration);
			}

			const FVector PullDir = (OwnerSailor->GetActorLocation() - HitSailor->GetActorLocation()).GetSafeNormal();
			const FVector PullVel = PullDir * EnemyPullSpeed + FVector(0.f, 0.f, UpwardBoost);
			HitSailor->LaunchCharacter(PullVel, true, true);
			Mode = EGrappleTargetType::EnemyPull;
		}
	}
	else
	{
		// Case C: Deck Anchor Mobility Pull
		const FVector PullDir = (HitResult.ImpactPoint - OwnerSailor->GetActorLocation()).GetSafeNormal();
		const FVector PullVel = PullDir * DeckPullSpeed + FVector(0.f, 0.f, UpwardBoost);
		OwnerSailor->LaunchCharacter(PullVel, true, true);
		Mode = EGrappleTargetType::DeckAnchor;
	}

	const float ServerTime = static_cast<float>(GS->GetServerWorldTimeSeconds());
	GrappleCooldownEndTime = ServerTime + CooldownDuration;
	LastGrappleMode = Mode;

	NetMulticast_PlayGrappleFX(StartLoc, FXEnd, Mode);
}

void UCaptainGrappleComponent::NetMulticast_PlayGrappleFX_Implementation(FVector_NetQuantize StartLocation, FVector_NetQuantize EndLocation, EGrappleTargetType TargetType)
{
	// TODO(Sumit): Render replicated snap-rope visual (color-coded by EGrappleTargetType for GrappleRopeVisualDuration) and trigger audio/VFX hook.
	UWorld* World = GetWorld();
	if (!World)
		return;

	const UCrazySailorsTuningDataAsset* Tuning = GetDuelTuning();
	const float VisualDuration = Tuning ? Tuning->GrappleRopeVisualDuration : 0.40f;

	FColor RopeColor = FColor::Cyan;
	if (TargetType == EGrappleTargetType::TeammateRescue)
		RopeColor = FColor::Green;
	else if (TargetType == EGrappleTargetType::EnemyPull)
		RopeColor = FColor::Red;

	DrawDebugLine(World, StartLocation, EndLocation, RopeColor, false, VisualDuration, 0, 6.f);
}

FText UCaptainGrappleComponent::GetGrappleHUDStatusText() const
{
	// TODO(Sumit): Return Captain-only HUD status text (empty for non-Captain, cooldown countdown, or ready label).
	const ASailorCharacterBase* OwnerSailor = Cast<ASailorCharacterBase>(GetOwner());
	if (!OwnerSailor || OwnerSailor->GetSailorRole() != ESailorRole::Captain)
	{
		return FText::GetEmpty();
	}

	const float Remaining = GetGrappleCooldownRemaining();
	if (Remaining > 0.f)
	{
		return FText::FromString(FString::Printf(TEXT("GRAPPLE: %.1fs"), Remaining));
	}

	return FText::FromString(TEXT("GRAPPLE: READY"));
}
