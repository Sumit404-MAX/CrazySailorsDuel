// Copyright Epic Games, Inc. All Rights Reserved.

#include "Combat/CaptainReflectComponent.h"
#include "Character/SailorCharacterBase.h"
#include "Core/CrazySailorsGameState.h"
#include "Core/CrazySailorsTuningDataAsset.h"
#include "Core/ECrazySailorsTypes.h"
#include "CrazySailorsDuel.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/GameStateBase.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"
#include "Combat/Projectiles/CannonballProjectile.h"
#include "EngineUtils.h"

UCaptainReflectComponent::UCaptainReflectComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UCaptainReflectComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		FTimerManager& TimerManager = World->GetTimerManager();
		TimerManager.ClearTimer(ReflectWindowTimerHandle);
		TimerManager.ClearTimer(ReflectPollTimerHandle);
	}

	Super::EndPlay(EndPlayReason);
}

void UCaptainReflectComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(UCaptainReflectComponent, bIsReflectActive);
	DOREPLIFETIME(UCaptainReflectComponent, ReflectCooldownEndTime);
	DOREPLIFETIME(UCaptainReflectComponent, LastReflectedRallyCount);
}

void UCaptainReflectComponent::OnRep_IsReflectActive()
{
	OnReflectStateChanged.Broadcast(bIsReflectActive);

	const AActor* OwnerActor = GetOwner();
	const TCHAR* NetSide = (OwnerActor && OwnerActor->HasAuthority()) ? TEXT("Server") : TEXT("Client");
	UE_LOG(LogCrazySailorsDuel, Log, TEXT("[%s][CaptainReflect] %s bIsReflectActive -> %s"),
		NetSide,
		*GetNameSafe(OwnerActor),
		bIsReflectActive ? TEXT("true") : TEXT("false"));
}

void UCaptainReflectComponent::OnRep_LastReflectedRallyCount()
{
	if (LastReflectedRallyCount > 0)
	{
		OnReflectSuccess.Broadcast(LastReflectedRallyCount);
	}

	const AActor* OwnerActor = GetOwner();
	const TCHAR* NetSide = (OwnerActor && OwnerActor->HasAuthority()) ? TEXT("Server") : TEXT("Client");
	UE_LOG(LogCrazySailorsDuel, Log, TEXT("[%s][CaptainReflect] %s LastReflectedRallyCount -> %d"),
		NetSide,
		*GetNameSafe(OwnerActor),
		LastReflectedRallyCount);
}

float UCaptainReflectComponent::GetReflectCooldownRemaining() const
{
	if (ReflectCooldownEndTime <= 0.f)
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
	return FMath::Max(0.f, ReflectCooldownEndTime - ServerTime);
}

bool UCaptainReflectComponent::IsReflectOnCooldown() const
{
	return GetReflectCooldownRemaining() > 0.f;
}

FText UCaptainReflectComponent::GetReflectHUDStatusText() const
{
	if (const ASailorCharacterBase* OwnerSailor = Cast<ASailorCharacterBase>(GetOwner()))
	{
		if (OwnerSailor->GetSailorRole() != ESailorRole::Captain)
		{
			return FText::GetEmpty();
		}
	}

	if (bIsReflectActive)
	{
		return NSLOCTEXT("CaptainReflect", "ReflectActiveStatus", "REFLECT ACTIVE");
	}

	const float CooldownRemaining = GetReflectCooldownRemaining();
	if (CooldownRemaining > 0.f)
	{
		return FText::FromString(FString::Printf(TEXT("Reflect Cooldown: %.1fs"), CooldownRemaining));
	}

	return NSLOCTEXT("CaptainReflect", "ReflectReadyStatus", "Reflect Ready");
}

const UCrazySailorsTuningDataAsset* UCaptainReflectComponent::GetDuelTuning() const
{
	const UWorld* World = GetWorld();
	const ACrazySailorsGameState* CSGameState = World ? World->GetGameState<ACrazySailorsGameState>() : nullptr;
	return CSGameState ? CSGameState->DuelTuning.Get() : nullptr;
}

void UCaptainReflectComponent::TryReflect()
{
	// TODO(Sumit): Gate 2 Core Logic
	ASailorCharacterBase* OwnerSailor = Cast<ASailorCharacterBase>(GetOwner());
	if (!OwnerSailor || OwnerSailor->GetSailorRole() != ESailorRole::Captain
		|| OwnerSailor->IsStunned() || bIsReflectActive || IsReflectOnCooldown())
		return;

	auto AimDir = OwnerSailor->GetBaseAimRotation().Vector();

	Server_TryReflect(AimDir);
}

void UCaptainReflectComponent::Server_TryReflect_Implementation(FVector_NetQuantizeNormal AimDirection)
{
	// TODO(Sumit): Gate 2 Core Logic
	ASailorCharacterBase* OwnerSailor = Cast<ASailorCharacterBase>(GetOwner());
	if (!OwnerSailor || !OwnerSailor->HasAuthority()
		|| OwnerSailor->GetSailorRole() != ESailorRole::Captain
		|| OwnerSailor->IsStunned() || bIsReflectActive || IsReflectOnCooldown())
		return;
	const UCrazySailorsTuningDataAsset* Tuning = GetDuelTuning();
	const float WindowDuration = Tuning
		? Tuning->ReflectWindowDuration
		: 0.35f;
	const float CooldownDuration = Tuning
		? Tuning->ReflectCooldownDuration
		: 1.8f;
	CachedServerAimDirection = AimDirection.GetSafeNormal();
	if (CachedServerAimDirection.IsNearlyZero())
		CachedServerAimDirection = OwnerSailor->GetActorForwardVector();

	bIsReflectActive = true;
	OnRep_IsReflectActive();

	UWorld* World = GetWorld();
	const AGameStateBase* GS = World
		? World->GetGameState()
		: nullptr;
	if (GS) {
		ReflectCooldownEndTime = static_cast<float>(GS->GetServerWorldTimeSeconds())
			+ WindowDuration + CooldownDuration;
	}
	if (World) {
		FTimerManager& TM = World->GetTimerManager();
		TM.SetTimer(ReflectWindowTimerHandle, this, &UCaptainReflectComponent::EndReflectWindow,
			WindowDuration, false);
		TM.SetTimer(ReflectPollTimerHandle, this, &UCaptainReflectComponent::PollReflectWindow,
			0.02f, true);
	}
	PollReflectWindow();

}

void UCaptainReflectComponent::PollReflectWindow()
{
	// TODO(Sumit): Gate 2 Core Logic
	ASailorCharacterBase* OwnerSailor = Cast<ASailorCharacterBase>(GetOwner());
	if (!bIsReflectActive || !OwnerSailor || !OwnerSailor->HasAuthority())
		return;
	const UCrazySailorsTuningDataAsset* Tuning = GetDuelTuning();
	const float ReflectRange = Tuning
		? Tuning->ReflectRange
		: 320.f;
	const float ReflectRallyBonus = Tuning
		? Tuning->ReflectRallyBonus
		: 0.20f;
	const int32 ReflectMaxRallyStacks = Tuning
		? Tuning->ReflectMaxRallyStacks
		: 5;

	for (TActorIterator<ACannonballProjectile> It(GetWorld()); It; ++It)
	{
		ACannonballProjectile* Ball = *It;
		if (!IsValid(Ball) || Ball->OwningTeam == OwnerSailor->GetSailorTeam())
			continue;
		if (FVector::DistSquared(OwnerSailor->GetActorLocation(),
			Ball->GetActorLocation()) > ReflectRange * ReflectRange)
			continue;

		const FVector ToBall = (Ball->GetActorLocation()
			- OwnerSailor->GetActorLocation()).GetSafeNormal();
		if (FVector::DotProduct(ToBall, CachedServerAimDirection) < -0.25f)
			continue;
		if (Ball->ReflectProjectile(OwnerSailor->GetSailorTeam(),
			CachedServerAimDirection, ReflectRallyBonus, ReflectMaxRallyStacks))
		{
			LastReflectedRallyCount = Ball->RallyCount;
			OnRep_LastReflectedRallyCount();
			EndReflectWindow();
			break;
		}
	}

}

void UCaptainReflectComponent::EndReflectWindow()
{
	// TODO(Sumit): Gate 2 Core Logic
	if (UWorld* World = GetWorld())
	{
		FTimerManager& TM = World->GetTimerManager();
		TM.ClearTimer(ReflectWindowTimerHandle);
		TM.ClearTimer(ReflectPollTimerHandle);
	}

	if (bIsReflectActive)
	{
		bIsReflectActive = false;
		OnRep_IsReflectActive();
	}
	
}
