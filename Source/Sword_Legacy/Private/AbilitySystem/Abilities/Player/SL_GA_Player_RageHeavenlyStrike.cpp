#include "AbilitySystem/Abilities/Player/SL_GA_Player_RageHeavenlyStrike.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "AbilitySystem/Abilities/Player/SL_GA_Player_LightAttackMaster.h"
#include "AbilitySystem/Abilities/Player/SL_GA_Player_TargetLock.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Characters/SL_EnemyCharacter.h"
#include "Characters/SL_PlayerCharacter.h"
#include "Components/CapsuleComponent.h"
#include "Components/Combat/SL_PlayerCombatComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/OverlapResult.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameplayTags/SL_GameplayTags.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "TimerManager.h"
#include "Utilities/SL_FunctionLibrary.h"

USL_GA_Player_RageHeavenlyStrike::USL_GA_Player_RageHeavenlyStrike()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	AbilityTags.AddTag(SL_GameplayTags::Player_Ability_RageHeavenlyStrike);
	ActivationRequiredTags.AddTag(SL_GameplayTags::Player_Status_Rage_Active);
}

void USL_GA_Player_RageHeavenlyStrike::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	AActor* AvatarActor = GetAvatarActorFromActorInfo();

	if (!AvatarActor || !USL_FunctionLibrary::NativeDoesActorHaveTag(AvatarActor, SL_GameplayTags::Player_Status_Rage_Active))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	// Heavy rage must fully end first so its EndAbility cannot wipe this shot's Fixed Combat.
	if (UAbilitySystemComponent* AbilitySystem = GetAbilitySystemComponentFromActorInfo())
	{
		FGameplayTagContainer CancelTags;
		CancelTags.AddTag(SL_GameplayTags::Player_Ability_RageHeavyBlink);
		AbilitySystem->CancelAbilities(&CancelTags);
	}

	if (ASL_PlayerCharacter* Player = GetPlayerCharacterFromActorInfo())
	{
		Player->RemoveCameraActionState(SL_GameplayTags::Player_ActionState_RageHeavyBlink);
	}

	ResolveLightAttackDamage();
	BeginHeavenlyStrike();
}

void USL_GA_Player_RageHeavenlyStrike::EndAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	bool bReplicateEndAbility, bool bWasCancelled)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(StrikeTravelTimer);
	}

	RestoreStrikeBody();

	if (ASL_PlayerCharacter* Player = GetPlayerCharacterFromActorInfo())
	{
		Player->RemoveCameraActionState(SL_GameplayTags::Player_ActionState_RageHeavenlyStrike);

		const bool bOtherFixedCombatShot =
			Player->GetCameraActionStates().HasTagExact(SL_GameplayTags::Player_ActionState_RageHeavyBlink)
			|| Player->GetCameraActionStates().HasTagExact(SL_GameplayTags::Player_ActionState_SpecialDash)
			|| Player->GetCameraActionStates().HasTagExact(SL_GameplayTags::Player_ActionState_SpecialJump)
			|| Player->GetCameraActionStates().HasTagExact(SL_GameplayTags::Player_ActionState_BossPhaseIntro);

		if (!bOtherFixedCombatShot)
		{
			Player->ClearFixedCombatCamera();
		}
	}

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void USL_GA_Player_RageHeavenlyStrike::ResolveLightAttackDamage()
{
	// An empty damage effect uses the equipped light attack's effect.
	ResolvedDamageEffectClass = DamageEffectClass;
	ResolvedHitSoundCue = WeaponHitSoundGameplayCueTag;

	if (ResolvedDamageEffectClass && ResolvedHitSoundCue.IsValid()) return;

	const UAbilitySystemComponent* AbilitySystem = GetAbilitySystemComponentFromActorInfo();

	if (!AbilitySystem) return;

	for (const FGameplayAbilitySpec& Spec : AbilitySystem->GetActivatableAbilities())
	{
		const USL_GA_Player_LightAttackMaster* LightAttack = Cast<USL_GA_Player_LightAttackMaster>(Spec.Ability);

		if (!LightAttack) continue;

		if (!ResolvedDamageEffectClass)
		{
			ResolvedDamageEffectClass = LightAttack->GetDamageEffectClass();
		}

		if (!ResolvedHitSoundCue.IsValid())
		{
			ResolvedHitSoundCue = LightAttack->GetWeaponHitSoundGameplayCueTag();
		}

		break;
	}
}

void USL_GA_Player_RageHeavenlyStrike::PlaceFixedCombatCamera(TObjectPtr<ASL_PlayerCharacter> Player, const TArray<TObjectPtr<AActor>>& Targets)
{
	if (!Player) return;

	Player->CaptureFixedCombatCamera();

	FVector LookAtLocation = Player->GetActorLocation();

	if (!Targets.IsEmpty())
	{
		FVector GroupLocation = FVector::ZeroVector;
		int32 Count = 0;

		for (AActor* Target : Targets)
		{
			if (!Target) continue;

			GroupLocation += Target->GetActorLocation();
			++Count;
		}

		if (Count > 0)
		{
			LookAtLocation = (LookAtLocation + GroupLocation / static_cast<float>(Count)) * 0.5f;
		}
	}

	Player->SetFixedCombatCameraLookAt(LookAtLocation);
}

void USL_GA_Player_RageHeavenlyStrike::BeginHeavenlyStrike()
{
	ASL_PlayerCharacter* Player = GetPlayerCharacterFromActorInfo();

	TArray<TObjectPtr<AActor>> Targets;

	GatherStrikeTargets(Targets);

	if (!Player || !StrikeMontage || Targets.IsEmpty())
	{
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
		return;
	}

	SwingStart = Player->GetActorLocation();

	Targets.Sort([this](const TObjectPtr<AActor>& A, const TObjectPtr<AActor>& B)
	{
		const float AlongA = A ? FVector::DotProduct(A->GetActorLocation() - SwingStart, SwingDirection) : 0.f;
		const float AlongB = B ? FVector::DotProduct(B->GetActorLocation() - SwingStart, SwingDirection) : 0.f;
		return AlongA < AlongB;
	});

	StrikeTargets.Reset();
	bMontageEndHandled = false;
	bFlashesFinished = false;
	FlashIndex = 0;

	for (AActor* Target : Targets)
	{
		StrikeTargets.Add(Target);
	}

	const float MontageLength = FMath::Max(StrikeMontage->GetPlayLength(), 0.05f);
	const float ChainTime = FlashTime * static_cast<float>(StrikeTargets.Num());

	// The flashes have to fit inside the one slash, so a bigger group just crosses faster.
	ActiveFlashTime = ChainTime > MontageLength * 0.7f
		? (MontageLength * 0.7f) / static_cast<float>(StrikeTargets.Num())
		: FlashTime;
	
	ActiveFlashTime = FMath::Max(ActiveFlashTime, 0.03f);

	PlaceFixedCombatCamera(Player, Targets);

	if (UCapsuleComponent* Capsule = Player->GetCapsuleComponent())
	{
		SavedCapsuleCollision = Capsule->GetCollisionEnabled();
		Capsule->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	if (UCharacterMovementComponent* Movement = Player->GetCharacterMovement())
	{
		Movement->StopMovementImmediately();
		Movement->DisableMovement();
	}

	// One slash plays for the whole move. The body flashes through each enemy on its own.
	Player->SetAnimRootMotionTranslationScale(0.f);
	Player->SetActorRotation(FRotator(0.f, SwingDirection.Rotation().Yaw, 0.f));

	if (USkeletalMeshComponent* CharacterMesh = Player->GetMesh())
	{
		if (UAnimInstance* AnimInstance = CharacterMesh->GetAnimInstance())
		{
			AnimInstance->StopAllMontages(0.05f);
		}
	}

	bStrikeBodyAltered = true;
	Player->AddCameraActionState(SL_GameplayTags::Player_ActionState_RageHeavenlyStrike);

	UAbilityTask_PlayMontageAndWait* PlayMontageTask = UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(
		this,
		NAME_None,
		StrikeMontage,
		1.f
	);
	PlayMontageTask->OnCompleted.AddDynamic(this, &USL_GA_Player_RageHeavenlyStrike::OnStrikeMontageFinished);
	PlayMontageTask->OnBlendOut.AddDynamic(this, &USL_GA_Player_RageHeavenlyStrike::OnStrikeMontageFinished);
	PlayMontageTask->OnInterrupted.AddDynamic(this, &USL_GA_Player_RageHeavenlyStrike::OnStrikeMontageFinished);
	PlayMontageTask->OnCancelled.AddDynamic(this, &USL_GA_Player_RageHeavenlyStrike::OnStrikeMontageFinished);
	PlayMontageTask->ReadyForActivation();

	BeginFlash();

	UWorld* World = GetWorld();

	if (!World)
	{
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
		return;
	}

	World->GetTimerManager().SetTimer(
		StrikeTravelTimer,
		this,
		&USL_GA_Player_RageHeavenlyStrike::TravelHeavenlyStrike,
		0.016f,
		true
	);
}

void USL_GA_Player_RageHeavenlyStrike::BeginFlash()
{
	ASL_PlayerCharacter* Player = GetPlayerCharacterFromActorInfo();

	if (!Player || FlashIndex >= StrikeTargets.Num())
	{
		bFlashesFinished = true;

		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().ClearTimer(StrikeTravelTimer);
		}

		if (bMontageEndHandled)
		{
			FinishHeavenlyStrike();
		}

		return;
	}

	AActor* Target = StrikeTargets[FlashIndex].Get();

	FlashStart = Player->GetActorLocation();
	FlashEnd = Target
		? Target->GetActorLocation() + SwingDirection * StopDistance
		: FlashStart + SwingDirection * StopDistance;
	FlashEnd.Z = SwingStart.Z;
	FlashElapsed = 0.f;
	bCurrentFlashDamaged = false;
}

void USL_GA_Player_RageHeavenlyStrike::TravelHeavenlyStrike()
{
	if (!IsActive()) return;

	ASL_PlayerCharacter* Player = GetPlayerCharacterFromActorInfo();

	if (!Player)
	{
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
		return;
	}

	FlashElapsed += 0.016f;

	const float Alpha = ActiveFlashTime > 0.f ? FMath::Clamp(FlashElapsed / ActiveFlashTime, 0.f, 1.f) : 1.f;
	const FVector Location = FMath::Lerp(FlashStart, FlashEnd, Alpha);

	Player->SetActorLocation(Location, false);
	Player->SetActorRotation(FRotator(0.f, SwingDirection.Rotation().Yaw, 0.f));

	if (!bCurrentFlashDamaged && Alpha >= 0.45f && StrikeTargets.IsValidIndex(FlashIndex))
	{
		bCurrentFlashDamaged = true;

		if (AActor* Target = StrikeTargets[FlashIndex].Get())
		{
			PlayLightningStrike(Target);
			ApplyStrikeDamage(Target);
		}
	}

	if (Alpha < 1.f) return;

	++FlashIndex;
	BeginFlash();
}

void USL_GA_Player_RageHeavenlyStrike::OnStrikeMontageFinished()
{
	if (bMontageEndHandled || !IsActive()) return;

	bMontageEndHandled = true;

	if (bFlashesFinished)
	{
		FinishHeavenlyStrike();
	}
}

void USL_GA_Player_RageHeavenlyStrike::FinishHeavenlyStrike()
{
	if (ASL_PlayerCharacter* Player = GetPlayerCharacterFromActorInfo())
	{
		Player->SetActorLocation(FlashEnd, false);
	}

	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}

void USL_GA_Player_RageHeavenlyStrike::RestoreStrikeBody()
{
	if (!bStrikeBodyAltered) return;

	bStrikeBodyAltered = false;

	ASL_PlayerCharacter* Player = GetPlayerCharacterFromActorInfo();

	if (!Player) return;

	Player->SetAnimRootMotionTranslationScale(1.f);

	if (UCapsuleComponent* Capsule = Player->GetCapsuleComponent())
	{
		Capsule->SetCollisionEnabled(SavedCapsuleCollision);
	}

	if (UCharacterMovementComponent* Movement = Player->GetCharacterMovement())
	{
		Movement->SetMovementMode(MOVE_Walking);
	}

	if (USkeletalMeshComponent* CharacterMesh = Player->GetMesh())
	{
		if (UAnimInstance* AnimInstance = CharacterMesh->GetAnimInstance())
		{
			AnimInstance->StopAllMontages(0.05f);
		}
	}
}

void USL_GA_Player_RageHeavenlyStrike::PlayLightningStrike(AActor* Target)
{
	if (!LightningStrikeFX || !Target) return;

	const FRotator StrikeRotation = SwingDirection.IsNearlyZero() ? FRotator::ZeroRotator : SwingDirection.Rotation();

	UNiagaraComponent* Strike = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
		this,
		LightningStrikeFX,
		Target->GetActorLocation(),
		StrikeRotation,
		FVector::OneVector,
		true,
		false,
		ENCPoolMethod::None,
		false
	);

	if (!Strike) return;

	// Sword-length slashes spawn with no size if this is set after the first tick.
	Strike->SetVariableFloat(TEXT("User.SwordLength"), 280.f);
	Strike->Activate(true);
}

void USL_GA_Player_RageHeavenlyStrike::ApplyStrikeDamage(AActor* Target)
{
	if (!IsLivingEnemy(Target) || !ResolvedDamageEffectClass) return;

	USL_PlayerCombatComponent* CombatComponent = GetPlayerCombatComponentFromActorInfo();

	if (!CombatComponent) return;

	const float WeaponDamage = CombatComponent->GetPlayerCurrentEquippedWeaponDamageAtLevel(
		static_cast<float>(GetAbilityLevel()) * RageDamageMultiplier
	);

	const FGameplayEffectSpecHandle DamageSpecHandle = MakePlayerDamageEffectSpecHandle(
		ResolvedDamageEffectClass,
		WeaponDamage,
		SL_GameplayTags::Player_SetByCaller_AttackType_Light,
		RageComboCount
	);

	if (!DamageSpecHandle.IsValid()) return;

	if (ResolvedHitSoundCue.IsValid())
	{
		FGameplayEffectContextHandle ContextHandle = DamageSpecHandle.Data->GetContext();
		K2_ExecuteGameplayCue(ResolvedHitSoundCue, ContextHandle);
	}

	const FActiveGameplayEffectHandle ActiveEffectHandle = NativeApplyEffectSpecHandleToTarget(Target, DamageSpecHandle);

	if (!ActiveEffectHandle.WasSuccessfullyApplied()) return;

	CombatComponent->SpawnHitBloodEffect(Target);

	FGameplayEventData HitReactPayload;
	HitReactPayload.Instigator = GetAvatarActorFromActorInfo();
	HitReactPayload.Target = Target;

	UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(
		Target,
		SL_GameplayTags::Shared_Event_HitReact,
		HitReactPayload
	);
}

void USL_GA_Player_RageHeavenlyStrike::GatherStrikeTargets(TArray<TObjectPtr<AActor>>& OutTargets)
{
	ASL_PlayerCharacter* Player = GetPlayerCharacterFromActorInfo();

	if (!Player) return;

	const AController* Controller = Player->GetController();

	SwingDirection = Controller
		? Controller->GetControlRotation().Vector().GetSafeNormal2D()
		: Player->GetActorForwardVector().GetSafeNormal2D();

	if (AActor* LockedTarget = FindLockedStrikeTarget())
	{
		if (IsLivingEnemy(LockedTarget) &&
			FVector::Dist2D(Player->GetActorLocation(), LockedTarget->GetActorLocation()) <= SearchDistance)
		{
			const FVector ToLocked = (LockedTarget->GetActorLocation() - Player->GetActorLocation()).GetSafeNormal2D();

			if (!ToLocked.IsNearlyZero())
			{
				SwingDirection = ToLocked;
			}
		}
	}

	if (SwingDirection.IsNearlyZero())
	{
		SwingDirection = Player->GetActorForwardVector().GetSafeNormal2D();
	}

	if (SwingDirection.IsNearlyZero()) return;

	UWorld* World = Player->GetWorld();

	if (!World) return;

	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(RageHeavenlyStrike), false, Player);
	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_Pawn);

	World->OverlapMultiByObjectType(
		Overlaps,
		Player->GetActorLocation(),
		FQuat::Identity,
		ObjectParams,
		FCollisionShape::MakeSphere(SearchDistance),
		QueryParams
	);

	const float MinDot = FMath::Cos(FMath::DegreesToRadians(SwingHalfAngle));

	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Enemy = Overlap.GetActor();

		if (!IsLivingEnemy(Enemy) || OutTargets.Contains(Enemy)) continue;

		const FVector Direction = (Enemy->GetActorLocation() - Player->GetActorLocation()).GetSafeNormal2D();

		if (Direction.IsNearlyZero()) continue;

		if (FVector::DotProduct(SwingDirection, Direction) < MinDot) continue;

		OutTargets.Add(Enemy);
	}
}

TObjectPtr<AActor> USL_GA_Player_RageHeavenlyStrike::FindLockedStrikeTarget() const
{
	const UAbilitySystemComponent* AbilitySystemComponent = GetAbilitySystemComponentFromActorInfo();

	if (!AbilitySystemComponent) return nullptr;

	for (const FGameplayAbilitySpec& AbilitySpec : AbilitySystemComponent->GetActivatableAbilities())
	{
		if (!AbilitySpec.IsActive()) continue;

		for (const UGameplayAbility* Instance : AbilitySpec.GetAbilityInstances())
		{
			const USL_GA_Player_TargetLock* TargetLock = Cast<USL_GA_Player_TargetLock>(Instance);

			if (!TargetLock || !TargetLock->IsActive()) continue;

			return TargetLock->GetCurrentLockedActor();
		}
	}

	return nullptr;
}

bool USL_GA_Player_RageHeavenlyStrike::IsLivingEnemy(AActor* Enemy) const
{
	if (!Cast<ASL_EnemyCharacter>(Enemy)) return false;

	return !USL_FunctionLibrary::NativeDoesActorHaveTag(Enemy, SL_GameplayTags::Shared_Status_Death);
}