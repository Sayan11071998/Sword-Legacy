#include "AbilitySystem/Abilities/Player/SL_GA_Player_Evade.h"
#include "Abilities/Tasks/AbilityTask_ApplyRootMotionConstantForce.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Abilities/Tasks/AbilityTask_WaitGameplayEvent.h"
#include "Animation/AnimMontage.h"
#include "Characters/SL_EnemyCharacter.h"
#include "Characters/SL_PlayerCharacter.h"
#include "Components/Combat/SL_PawnCombatComponent.h"
#include "Effects/SL_EvadeSilhouette.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameplayTags/SL_GameplayTags.h"
#include "Items/Projectiles/SL_ProjectileBase.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "Utilities/SL_FunctionLibrary.h"

static constexpr float EvadePlayRate = 1.2f;
static constexpr float PerfectEvadeMeleeRange = 260.f;
static constexpr float PerfectEvadeProjectileRadius = 220.f;
static constexpr float PerfectEvadeSlowMotionScale = 0.4f;
static constexpr float PerfectEvadeSlowMotionTime = 0.16f;
static constexpr float EvadePlayerTimeScale = 1.f;

USL_GA_Player_Evade::USL_GA_Player_Evade()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;

	AbilityTags.AddTag(SL_GameplayTags::Player_Ability_Evade);
	ActivationOwnedTags.AddTag(SL_GameplayTags::Player_Status_Evading);
}

void USL_GA_Player_Evade::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	bEvadeFinished = false;
	bPerfectEvadeStarted = false;

	UAnimMontage* EvadeMontage = SelectEvadeMontage();

	if (!EvadeMontage)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	IgnoreAnimationRootMotion();
	StartEvadeInvincibility();
	SpawnEvadeSilhouette();
	ListenForPerfectEvade();

	if (HasPerfectEvadeOpening())
	{
		StartPerfectEvade();
	}

	StartEvadeMovement(EvadeMontage);

	UAbilityTask_PlayMontageAndWait* PlayMontageTask = UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(
		this,
		NAME_None,
		EvadeMontage,
		EvadePlayRate
	);
	
	if (PlayMontageTask)
	{
		PlayMontageTask->OnCompleted.AddDynamic(this, &USL_GA_Player_Evade::OnMontageCompleted);
		PlayMontageTask->OnBlendOut.AddDynamic(this, &USL_GA_Player_Evade::OnMontageCompleted);
		PlayMontageTask->OnInterrupted.AddDynamic(this, &USL_GA_Player_Evade::OnMontageCompleted);
		PlayMontageTask->OnCancelled.AddDynamic(this, &USL_GA_Player_Evade::OnMontageCompleted);
		PlayMontageTask->ReadyForActivation();
	}
	else
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
	}
}

void USL_GA_Player_Evade::EndAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	bool bReplicateEndAbility, bool bWasCancelled)
{
	ClearEvadeInvincibility();
	RestoreAnimationRootMotion();

	// Ability end clears timers bound to this ability, so the perfect-evade timers live on the player.
	if (bWasCancelled)
	{
		RestorePerfectEvadeSlowMotion();
		ClearPerfectEvadeCamera();
	}

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

FVector USL_GA_Player_Evade::GetEvadeDirection()
{
	ASL_PlayerCharacter* PlayerChar = GetPlayerCharacterFromActorInfo();

	if (!PlayerChar) return FVector::ForwardVector;

	const FVector LastInput = PlayerChar->GetLastMovementInputVector();

	if (LastInput.IsNearlyZero(0.0001f))
	{
		return -PlayerChar->GetActorForwardVector().GetSafeNormal2D();
	}

	return LastInput.GetSafeNormal2D();
}

UAnimMontage* USL_GA_Player_Evade::SelectEvadeMontage()
{
	ASL_PlayerCharacter* PlayerChar = GetPlayerCharacterFromActorInfo();

	if (!PlayerChar) return GetFallbackEvadeMontage();

	const FVector EvadeDirection = GetEvadeDirection();
	const FVector Forward = PlayerChar->GetActorForwardVector().GetSafeNormal2D();
	const FVector Right = PlayerChar->GetActorRightVector().GetSafeNormal2D();
	const float ForwardDot = FVector::DotProduct(EvadeDirection, Forward);
	const float RightDot = FVector::DotProduct(EvadeDirection, Right);
	const float AngleDegrees = FMath::RadiansToDegrees(FMath::Atan2(RightDot, ForwardDot));

	UAnimMontage* SelectedMontage = EvadeForwardMontage;

	if (AngleDegrees >= -22.5f && AngleDegrees < 22.5f)
	{
		SelectedMontage = EvadeForwardMontage;
	}
	else if (AngleDegrees >= 22.5f && AngleDegrees < 67.5f)
	{
		SelectedMontage = EvadeForwardRightMontage;
	}
	else if (AngleDegrees >= 67.5f && AngleDegrees < 112.5f)
	{
		SelectedMontage = EvadeRightMontage;
	}
	else if (AngleDegrees >= 112.5f && AngleDegrees < 157.5f)
	{
		SelectedMontage = EvadeBackRightMontage;
	}
	else if (AngleDegrees >= 157.5f || AngleDegrees < -157.5f)
	{
		SelectedMontage = EvadeBackMontage;
	}
	else if (AngleDegrees >= -157.5f && AngleDegrees < -112.5f)
	{
		SelectedMontage = EvadeBackLeftMontage;
	}
	else if (AngleDegrees >= -112.5f && AngleDegrees < -67.5f)
	{
		SelectedMontage = EvadeLeftMontage;
	}
	else
	{
		SelectedMontage = EvadeForwardLeftMontage;
	}

	return SelectedMontage ? SelectedMontage : GetFallbackEvadeMontage();
}

UAnimMontage* USL_GA_Player_Evade::GetFallbackEvadeMontage() const
{
	if (FallbackEvadeMontage) return FallbackEvadeMontage;

	if (EvadeBackMontage) return EvadeBackMontage;

	if (EvadeForwardMontage) return EvadeForwardMontage;

	return nullptr;
}

void USL_GA_Player_Evade::StartEvadeMovement(UAnimMontage* EvadeMontage)
{
	if (!EvadeMontage || EvadeDistance <= 0.f) return;

	const float EvadeDuration = EvadeMontage->GetPlayLength() / EvadePlayRate;

	if (EvadeDuration <= 0.f) return;

	UAbilityTask_ApplyRootMotionConstantForce* EvadeMoveTask = UAbilityTask_ApplyRootMotionConstantForce::ApplyRootMotionConstantForce(
		this,
		NAME_None,
		GetEvadeDirection(),
		EvadeDistance / EvadeDuration,
		EvadeDuration,
		false,
		nullptr,
		ERootMotionFinishVelocityMode::SetVelocity,
		FVector::ZeroVector,
		0.f,
		true
	);

	if (EvadeMoveTask)
	{
		EvadeMoveTask->ReadyForActivation();
	}
}

void USL_GA_Player_Evade::IgnoreAnimationRootMotion()
{
	ASL_PlayerCharacter* PlayerChar = GetPlayerCharacterFromActorInfo();

	if (!PlayerChar) return;

	PlayerChar->SetAnimRootMotionTranslationScale(0.f);
	bAnimationRootMotionIgnored = true;
}

void USL_GA_Player_Evade::RestoreAnimationRootMotion()
{
	if (!bAnimationRootMotionIgnored) return;

	if (ASL_PlayerCharacter* PlayerChar = GetPlayerCharacterFromActorInfo())
	{
		PlayerChar->SetAnimRootMotionTranslationScale(1.f);
	}

	bAnimationRootMotionIgnored = false;
}

void USL_GA_Player_Evade::StartEvadeInvincibility()
{
	AActor* AvatarActor = GetAvatarActorFromActorInfo();

	if (!AvatarActor) return;

	if (!USL_FunctionLibrary::NativeDoesActorHaveTag(AvatarActor, SL_GameplayTags::Shared_Status_Invincible))
	{
		USL_FunctionLibrary::AddGameplayTagToActorIfNone(AvatarActor, SL_GameplayTags::Shared_Status_Invincible);
		bEvadeInvincibleActive = true;
	}
}

void USL_GA_Player_Evade::ClearEvadeInvincibility()
{
	if (!bEvadeInvincibleActive) return;

	if (AActor* AvatarActor = GetAvatarActorFromActorInfo())
	{
		USL_FunctionLibrary::RemoveGameplayTagFromActorIfFound(AvatarActor, SL_GameplayTags::Shared_Status_Invincible);
	}

	bEvadeInvincibleActive = false;
}

void USL_GA_Player_Evade::SpawnEvadeSilhouette()
{
	ASL_PlayerCharacter* PlayerChar = GetPlayerCharacterFromActorInfo();
	UWorld* World = GetWorld();

	if (!PlayerChar || !World) return;

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = PlayerChar;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	ASL_EvadeSilhouette* Silhouette = World->SpawnActor<ASL_EvadeSilhouette>(
		ASL_EvadeSilhouette::StaticClass(),
		PlayerChar->GetActorTransform(),
		SpawnParams
	);

	if (!Silhouette) return;

	Silhouette->InitializeFromCharacter(
		PlayerChar,
		SilhouetteMaterial,
		SilhouetteDuration
	);
}

void USL_GA_Player_Evade::OnMontageCompleted()
{
	if (bEvadeFinished) return;

	bEvadeFinished = true;

	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}

void USL_GA_Player_Evade::ListenForPerfectEvade()
{
	UAbilityTask_WaitGameplayEvent* WaitGameplayEventTask = UAbilityTask_WaitGameplayEvent::WaitGameplayEvent(
		this,
		SL_GameplayTags::Player_Event_PerfectEvade,
		nullptr,
		false,
		true
	);

	if (!WaitGameplayEventTask) return;

	WaitGameplayEventTask->EventReceived.AddDynamic(this, &USL_GA_Player_Evade::OnPerfectEvadeEventReceived);
	WaitGameplayEventTask->ReadyForActivation();
}

bool USL_GA_Player_Evade::HasPerfectEvadeOpening()
{
	return HasNearbyMeleeHitWindow() || HasIncomingProjectile();
}

bool USL_GA_Player_Evade::HasNearbyMeleeHitWindow()
{
	ASL_PlayerCharacter* PlayerChar = GetPlayerCharacterFromActorInfo();
	UWorld* World = GetWorld();

	if (!PlayerChar || !World) return false;

	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(SL_PerfectEvadeCheck), false, PlayerChar);
	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_Pawn);

	World->OverlapMultiByObjectType(
		Overlaps,
		PlayerChar->GetActorLocation(),
		FQuat::Identity,
		ObjectParams,
		FCollisionShape::MakeSphere(PerfectEvadeMeleeRange),
		QueryParams
	);

	for (const FOverlapResult& Overlap : Overlaps)
	{
		ASL_EnemyCharacter* Enemy = Cast<ASL_EnemyCharacter>(Overlap.GetActor());

		if (!Enemy) continue;

		if (!USL_FunctionLibrary::IsTargetPawnHostile(Enemy, PlayerChar)) continue;

		if (USL_FunctionLibrary::NativeDoesActorHaveTag(Enemy, SL_GameplayTags::Shared_Status_Death)) continue;

		USL_PawnCombatComponent* CombatComponent = USL_FunctionLibrary::NativeGetPawnCombatComponentFromActor(Enemy);

		if (CombatComponent && CombatComponent->IsMeleeHitWindowActive())
		{
			return true;
		}
	}

	return false;
}

bool USL_GA_Player_Evade::HasIncomingProjectile()
{
	ASL_PlayerCharacter* PlayerChar = GetPlayerCharacterFromActorInfo();
	UWorld* World = GetWorld();

	if (!PlayerChar || !World) return false;

	const FVector PlayerLocation = PlayerChar->GetActorLocation();

	for (TActorIterator<ASL_ProjectileBase> ProjectileIt(World); ProjectileIt; ++ProjectileIt)
	{
		ASL_ProjectileBase* Projectile = *ProjectileIt;

		if (!Projectile) continue;

		APawn* ProjectileInstigator = Projectile->GetInstigator();

		if (!ProjectileInstigator || !USL_FunctionLibrary::IsTargetPawnHostile(ProjectileInstigator, PlayerChar)) continue;

		if (FVector::Dist(Projectile->GetActorLocation(), PlayerLocation) > PerfectEvadeProjectileRadius) continue;

		const FVector ToPlayer = (PlayerLocation - Projectile->GetActorLocation()).GetSafeNormal();
		const FVector FlightDirection = Projectile->GetVelocity().GetSafeNormal();

		if (FVector::DotProduct(FlightDirection, ToPlayer) > 0.2f)
		{
			return true;
		}
	}

	return false;
}

void USL_GA_Player_Evade::StartPerfectEvade()
{
	if (bPerfectEvadeStarted) return;

	bPerfectEvadeStarted = true;

	if (AActor* AvatarActor = GetAvatarActorFromActorInfo())
	{
		USL_FunctionLibrary::AddGameplayTagToActorIfNone(AvatarActor, SL_GameplayTags::Player_Status_PerfectEvading);
	}

	StartPerfectEvadeSlowMotion();
	StartPerfectEvadeCamera();
}

void USL_GA_Player_Evade::StartPerfectEvadeSlowMotion()
{
	UWorld* World = GetWorld();
	AActor* AvatarActor = GetAvatarActorFromActorInfo();

	if (!World || !AvatarActor) return;

	UGameplayStatics::SetGlobalTimeDilation(World, PerfectEvadeSlowMotionScale);
	AvatarActor->CustomTimeDilation = EvadePlayerTimeScale / PerfectEvadeSlowMotionScale;
	bPerfectEvadeSlowMotionActive = true;

	TWeakObjectPtr<USL_GA_Player_Evade> WeakThis(this);
	FTimerDelegate SlowMotionDelegate;
	SlowMotionDelegate.BindWeakLambda(AvatarActor, [WeakThis]()
	{
		if (USL_GA_Player_Evade* EvadeAbility = WeakThis.Get())
		{
			EvadeAbility->OnSlowMotionFinished();
		}
	});

	SetPerfectEvadePlayerTimer(SlowMotionTimerHandle, SlowMotionDelegate, PerfectEvadeSlowMotionTime, false);
}

void USL_GA_Player_Evade::RestorePerfectEvadeSlowMotion()
{
	ClearPerfectEvadePlayerTimer(SlowMotionTimerHandle);

	ASL_PlayerCharacter* PlayerChar = GetPlayerCharacterFromActorInfo();

	if (PlayerChar)
	{
		USL_FunctionLibrary::RemoveGameplayTagFromActorIfFound(PlayerChar, SL_GameplayTags::Player_Status_PerfectEvading);
	}

	if (!bPerfectEvadeSlowMotionActive) return;

	if (PlayerChar)
	{
		if (UWorld* World = PlayerChar->GetWorld())
		{
			UGameplayStatics::SetGlobalTimeDilation(World, 1.f);
		}

		PlayerChar->CustomTimeDilation = 1.f;
	}

	bPerfectEvadeSlowMotionActive = false;
}

void USL_GA_Player_Evade::StartPerfectEvadeCamera()
{
	ASL_PlayerCharacter* PlayerChar = GetPlayerCharacterFromActorInfo();

	if (!PlayerChar) return;

	bPerfectEvadeCameraActive = true;
	PlayerChar->AddCameraActionState(SL_GameplayTags::Player_ActionState_Dodging);
}

void USL_GA_Player_Evade::ClearPerfectEvadeCamera()
{
	if (!bPerfectEvadeCameraActive) return;

	if (ASL_PlayerCharacter* PlayerChar = GetPlayerCharacterFromActorInfo())
	{
		PlayerChar->RemoveCameraActionState(SL_GameplayTags::Player_ActionState_Dodging);
		PlayerChar->ClearFixedCombatCamera();
	}

	bPerfectEvadeCameraActive = false;
}

float USL_GA_Player_Evade::GetPerfectEvadeTimerRate(float RealTimeDuration) const
{
	if (bPerfectEvadeSlowMotionActive && PerfectEvadeSlowMotionScale > 0.f && PerfectEvadeSlowMotionScale < 1.f)
	{
		return RealTimeDuration * PerfectEvadeSlowMotionScale;
	}

	return RealTimeDuration;
}

void USL_GA_Player_Evade::SetPerfectEvadePlayerTimer(FTimerHandle& TimerHandle, FTimerDelegate TimerDelegate, float RealTimeDuration, bool bLoop)
{
	ASL_PlayerCharacter* PlayerChar = GetPlayerCharacterFromActorInfo();
	UWorld* World = PlayerChar ? PlayerChar->GetWorld() : GetWorld();

	if (!World || RealTimeDuration <= 0.f) return;

	World->GetTimerManager().SetTimer(
		TimerHandle,
		TimerDelegate,
		GetPerfectEvadeTimerRate(RealTimeDuration),
		bLoop
	);
}

void USL_GA_Player_Evade::ClearPerfectEvadePlayerTimer(FTimerHandle& TimerHandle)
{
	ASL_PlayerCharacter* PlayerChar = GetPlayerCharacterFromActorInfo();
	UWorld* World = PlayerChar ? PlayerChar->GetWorld() : GetWorld();

	if (!World) return;

	World->GetTimerManager().ClearTimer(TimerHandle);
}

void USL_GA_Player_Evade::OnSlowMotionFinished()
{
	RestorePerfectEvadeSlowMotion();
	ClearPerfectEvadeCamera();
}

void USL_GA_Player_Evade::OnPerfectEvadeEventReceived(FGameplayEventData Payload)
{
	StartPerfectEvade();
}