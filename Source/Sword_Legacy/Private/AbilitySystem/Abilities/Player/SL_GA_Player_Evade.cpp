#include "AbilitySystem/Abilities/Player/SL_GA_Player_Evade.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Abilities/Tasks/AbilityTask_WaitGameplayEvent.h"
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

	StartEvadeInvincibility();
	SpawnEvadeSilhouette();
	ListenForPerfectEvade();

	if (HasPerfectEvadeOpening())
	{
		StartPerfectEvade();
	}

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
	RestorePerfectEvadeSlowMotion();

	if (bPerfectEvadeStarted)
	{
		StartResetJumpToFinisherTimer();
	}

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

UAnimMontage* USL_GA_Player_Evade::SelectEvadeMontage()
{
	ASL_PlayerCharacter* PlayerChar = GetPlayerCharacterFromActorInfo();

	if (!PlayerChar) return GetFallbackEvadeMontage();

	const FVector LastInput = PlayerChar->GetLastMovementInputVector();
	const FVector EvadeDirection = LastInput.IsNearlyZero(0.0001f)
		? -PlayerChar->GetActorForwardVector()
		: LastInput.GetSafeNormal2D();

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

void USL_GA_Player_Evade::StartEvadeInvincibility()
{
	AActor* AvatarActor = GetAvatarActorFromActorInfo();

	if (!AvatarActor) return;

	if (!USL_FunctionLibrary::NativeDoesActorHaveTag(AvatarActor, SL_GameplayTags::Shared_Status_Invincible))
	{
		USL_FunctionLibrary::AddGameplayTagToActorIfNone(AvatarActor, SL_GameplayTags::Shared_Status_Invincible);
		bEvadeInvincibleActive = true;
	}

	if (!bEvadeInvincibleActive || InvincibleDuration <= 0.f) return;

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(
			InvincibleTimerHandle,
			this,
			&USL_GA_Player_Evade::OnInvincibleWindowFinished,
			InvincibleDuration,
			false
		);
	}
}

void USL_GA_Player_Evade::ClearEvadeInvincibility()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(InvincibleTimerHandle);
	}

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
		SilhouetteHoldDuration,
		SilhouetteCatchUpDuration
	);
}

void USL_GA_Player_Evade::OnMontageCompleted()
{
	if (bEvadeFinished) return;

	bEvadeFinished = true;

	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}

void USL_GA_Player_Evade::OnInvincibleWindowFinished()
{
	ClearEvadeInvincibility();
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

	if (!PlayerChar || !World || PerfectEvadeCheckRadius <= 0.f) return false;

	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(SL_PerfectEvadeCheck), false, PlayerChar);
	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_Pawn);

	World->OverlapMultiByObjectType(
		Overlaps,
		PlayerChar->GetActorLocation(),
		FQuat::Identity,
		ObjectParams,
		FCollisionShape::MakeSphere(PerfectEvadeCheckRadius),
		QueryParams
	);

	for (const FOverlapResult& Overlap : Overlaps)
	{
		ASL_EnemyCharacter* Enemy = Cast<ASL_EnemyCharacter>(Overlap.GetActor());

		if (!Enemy) continue;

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

	if (!PlayerChar || !World || PerfectEvadeProjectileRadius <= 0.f) return false;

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
	GrantPerfectEvadeReward();
}

void USL_GA_Player_Evade::GrantPerfectEvadeReward()
{
	if (ASL_PlayerCharacter* PlayerChar = GetPlayerCharacterFromActorInfo())
	{
		USL_FunctionLibrary::AddGameplayTagToActorIfNone(PlayerChar, SL_GameplayTags::Player_Status_JumpToFinisher);
	}
}

void USL_GA_Player_Evade::StartPerfectEvadeSlowMotion()
{
	UWorld* World = GetWorld();
	AActor* AvatarActor = GetAvatarActorFromActorInfo();

	if (!World || !AvatarActor) return;

	if (PerfectEvadeTimeDilation >= 1.f || PerfectEvadeDilationDuration <= 0.f) return;

	UGameplayStatics::SetGlobalTimeDilation(World, PerfectEvadeTimeDilation);
	AvatarActor->CustomTimeDilation = EvadePlayerTimeScale / PerfectEvadeTimeDilation;
	bPerfectEvadeSlowMotionActive = true;

	World->GetTimerManager().SetTimer(
		SlowMotionTimerHandle,
		this,
		&USL_GA_Player_Evade::OnSlowMotionFinished,
		PerfectEvadeDilationDuration,
		false
	);
}

void USL_GA_Player_Evade::RestorePerfectEvadeSlowMotion()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(SlowMotionTimerHandle);
	}

	if (AActor* AvatarActor = GetAvatarActorFromActorInfo())
	{
		USL_FunctionLibrary::RemoveGameplayTagFromActorIfFound(AvatarActor, SL_GameplayTags::Player_Status_PerfectEvading);
	}

	if (!bPerfectEvadeSlowMotionActive) return;

	if (UWorld* World = GetWorld())
	{
		UGameplayStatics::SetGlobalTimeDilation(World, 1.f);
	}

	if (AActor* AvatarActor = GetAvatarActorFromActorInfo())
	{
		AvatarActor->CustomTimeDilation = 1.f;
	}

	bPerfectEvadeSlowMotionActive = false;
}

void USL_GA_Player_Evade::StartResetJumpToFinisherTimer()
{
	UWorld* World = GetWorld();

	if (!World || JumpToFinisherTagDuration <= 0.f)
	{
		ResetJumpToFinisherState();
		return;
	}

	World->GetTimerManager().SetTimer(
		ResetJumpToFinisherTimerHandle,
		this,
		&USL_GA_Player_Evade::ResetJumpToFinisherState,
		JumpToFinisherTagDuration,
		false
	);
}

void USL_GA_Player_Evade::ResetJumpToFinisherState()
{
	if (ASL_PlayerCharacter* PlayerChar = GetPlayerCharacterFromActorInfo())
	{
		USL_FunctionLibrary::RemoveGameplayTagFromActorIfFound(PlayerChar, SL_GameplayTags::Player_Status_JumpToFinisher);
	}
}

void USL_GA_Player_Evade::OnSlowMotionFinished()
{
	RestorePerfectEvadeSlowMotion();
}

void USL_GA_Player_Evade::OnPerfectEvadeEventReceived(FGameplayEventData Payload)
{
	StartPerfectEvade();
}