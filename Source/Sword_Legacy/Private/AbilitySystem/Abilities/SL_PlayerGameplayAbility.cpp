#include "AbilitySystem/Abilities/SL_PlayerGameplayAbility.h"
#include "AbilitySystem/Abilities/Player/SL_GA_Player_TargetLock.h"
#include "Characters/SL_EnemyCharacter.h"
#include "Characters/SL_PlayerCharacter.h"
#include "Controllers/SL_PlayerController.h"
#include "AbilitySystem/SL_AbilitySystemComponent.h"
#include "AbilitySystemComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/Combat/SL_PlayerCombatComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameplayTags/SL_GameplayTags.h"
#include "MotionWarpingComponent.h"
#include "MotionWarpingAdapter.h"
#include "Animation/AnimMontage.h"
#include "TimerManager.h"
#include "Utilities/SL_FunctionLibrary.h"

ASL_PlayerCharacter* USL_PlayerGameplayAbility::GetPlayerCharacterFromActorInfo()
{
	if (!CachedPlayerCharacter.IsValid())
	{
		CachedPlayerCharacter = Cast<ASL_PlayerCharacter>(CurrentActorInfo->AvatarActor);
	}
	
	return CachedPlayerCharacter.IsValid() ? CachedPlayerCharacter.Get() : nullptr;
}

ASL_PlayerController* USL_PlayerGameplayAbility::GetPlayerControllerFromActorInfo()
{
	if (!CachedPlayerController.IsValid())
	{
		CachedPlayerController = Cast<ASL_PlayerController>(CurrentActorInfo->PlayerController);
	}
	
	return CachedPlayerController.IsValid() ? CachedPlayerController.Get() : nullptr;
}

USL_PlayerCombatComponent* USL_PlayerGameplayAbility::GetPlayerCombatComponentFromActorInfo()
{
	if (ASL_PlayerCharacter* PlayerCharacter = GetPlayerCharacterFromActorInfo())
	{
		return PlayerCharacter->GetPlayerCombatComponent();
	}
	
	return nullptr;
}

USL_PlayerUIComponent* USL_PlayerGameplayAbility::GetPlayerUIComponentFromActorInfo()
{
	if (ASL_PlayerCharacter* PlayerCharacter = GetPlayerCharacterFromActorInfo())
	{
		return PlayerCharacter->GetPlayerUIComponent();
	}
	
	return nullptr;
}

FGameplayEffectSpecHandle USL_PlayerGameplayAbility::MakePlayerDamageEffectSpecHandle(
	TSubclassOf<UGameplayEffect> EffectClass, float InWeaponBaseDamage, FGameplayTag InCurrentAttackTypeTag,
	int32 InUsedComboCount)
{
	check(EffectClass);
	
	FGameplayEffectContextHandle ContextHandle = GetPawnAbilitySystemComponentFromActorInfo()->MakeEffectContext();
	ContextHandle.SetAbility(this);
	ContextHandle.AddSourceObject(GetAvatarActorFromActorInfo());
	ContextHandle.AddInstigator(GetAvatarActorFromActorInfo(), GetAvatarActorFromActorInfo());
	
	FGameplayEffectSpecHandle EffectSpecHandle = GetPawnAbilitySystemComponentFromActorInfo()->MakeOutgoingSpec(
		EffectClass,
		GetAbilityLevel(),
		ContextHandle
	);
	
	EffectSpecHandle.Data->SetSetByCallerMagnitude(SL_GameplayTags::Shared_SetByCaller_BaseDamage, InWeaponBaseDamage);
	
	if (InCurrentAttackTypeTag.IsValid())
	{
		EffectSpecHandle.Data->SetSetByCallerMagnitude(InCurrentAttackTypeTag, InUsedComboCount);
	}
	
	return EffectSpecHandle;
}

bool USL_PlayerGameplayAbility::GetAbilityRemainingCooldownByTag(FGameplayTag InCooldownTag, float& TotalCooldownTime,
	float& RemainingCooldownTime)
{
	check(InCooldownTag.IsValid());
	
	FGameplayEffectQuery CooldownQuery = FGameplayEffectQuery::MakeQuery_MatchAnyOwningTags(InCooldownTag.GetSingleTagContainer());
	
	TArray<TPair<float, float>> TimeRemainingAndDuration = GetAbilitySystemComponentFromActorInfo()->GetActiveEffectsTimeRemainingAndDuration(CooldownQuery);
	
	if (!TimeRemainingAndDuration.IsEmpty())
	{
		RemainingCooldownTime = TimeRemainingAndDuration[0].Key;
		TotalCooldownTime = TimeRemainingAndDuration[0].Value;
	}
	
	return RemainingCooldownTime > 0.f;
}

void USL_PlayerGameplayAbility::EndAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	bool bReplicateEndAbility, bool bWasCancelled)
{
	ClearMeleeMotionWarp();
	ClearIncomingAttackWarnings();

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void USL_PlayerGameplayAbility::WarnEnemyOfIncomingAttack(AActor* Enemy)
{
	if (!Enemy) return;

	if (USL_FunctionLibrary::NativeDoesActorHaveTag(Enemy, SL_GameplayTags::Shared_Status_Death)) return;

	if (USL_FunctionLibrary::NativeDoesActorHaveTag(Enemy, SL_GameplayTags::Enemy_Status_Vanished)) return;

	USL_FunctionLibrary::AddGameplayTagToActorIfNone(Enemy, SL_GameplayTags::Enemy_Status_IncomingAttack);

	for (const TWeakObjectPtr<AActor>& WarnedEnemy : WarnedEnemies)
	{
		if (WarnedEnemy.Get() == Enemy) return;
	}

	WarnedEnemies.Add(Enemy);
}

void USL_PlayerGameplayAbility::ClearIncomingAttackWarnings()
{
	for (const TWeakObjectPtr<AActor>& WarnedEnemy : WarnedEnemies)
	{
		AActor* Enemy = WarnedEnemy.Get();

		if (!Enemy) continue;

		if (USL_FunctionLibrary::NativeDoesActorHaveTag(Enemy, SL_GameplayTags::Enemy_Status_Blocking)) continue;

		USL_FunctionLibrary::RemoveGameplayTagFromActorIfFound(Enemy, SL_GameplayTags::Enemy_Status_IncomingAttack);
	}

	WarnedEnemies.Reset();
}

void USL_PlayerGameplayAbility::SetupMeleeMotionWarp(FName WarpTargetName, float WarpDistance, float ContactMargin, float HalfAngle)
{
	if (WarpTargetName.IsNone()) return;

	ActiveWarpTargetName = WarpTargetName;
	ActiveWarpDistance = WarpDistance;
	ActiveMeleeContactMargin = ContactMargin;
	ActiveWarpHalfAngle = HalfAngle;
	bHasSoftLock = false;
	SoftLockTarget = nullptr;

	if (ASL_PlayerCharacter* Player = GetPlayerCharacterFromActorInfo())
	{
		AActor* LockedTarget = FindLockedWarpTarget();

		// Hard lock wins while that enemy is in range. Soft lock is picked once and kept for this swing.
		const bool bUsingHardLock = LockedTarget && IsEnemyInMeleeWarpRange(Player, LockedTarget, WarpDistance);

		if (!bUsingHardLock)
		{
			if (AActor* CameraTarget = FindSoftLockTarget(Player, WarpDistance, HalfAngle))
			{
				bHasSoftLock = true;
				SoftLockTarget = CameraTarget;

				FVector ToTarget = CameraTarget->GetActorLocation() - Player->GetActorLocation();
				ToTarget.Z = 0.f;

				if (!ToTarget.IsNearlyZero())
				{
					Player->SetActorRotation(FRotator(0.f, ToTarget.Rotation().Yaw, 0.f));
				}
			}
		}
		else
		{
			bHasSoftLock = true;
			SoftLockTarget = LockedTarget;
		}

		if (USL_PlayerCombatComponent* CombatComp = GetPlayerCombatComponentFromActorInfo())
		{
			CombatComp->SetMeleeHitAssistTarget(SoftLockTarget.Get());
		}
	}

	ApplyMeleeMotionWarp();

	if (ASL_PlayerCharacter* Player = GetPlayerCharacterFromActorInfo())
	{
		if (UMotionWarpingComponent* MotionWarping = Player->GetMotionWarpingComponent())
		{
			MotionWarping->OnPreUpdate.RemoveDynamic(this, &USL_PlayerGameplayAbility::OnMeleeWarpPreUpdate);
			MotionWarping->OnPreUpdate.AddDynamic(this, &USL_PlayerGameplayAbility::OnMeleeWarpPreUpdate);
		}
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(
			MeleeWarpTimer,
			FTimerDelegate::CreateUObject(this, &USL_PlayerGameplayAbility::ApplyMeleeMotionWarp),
			0.016f,
			true
		);
	}
}

void USL_PlayerGameplayAbility::ClearMeleeMotionWarp()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(MeleeWarpTimer);
	}

	if (ASL_PlayerCharacter* Player = GetPlayerCharacterFromActorInfo())
	{
		if (UMotionWarpingComponent* MotionWarping = Player->GetMotionWarpingComponent())
		{
			MotionWarping->OnPreUpdate.RemoveDynamic(this, &USL_PlayerGameplayAbility::OnMeleeWarpPreUpdate);

			if (!ActiveWarpTargetName.IsNone())
			{
				MotionWarping->RemoveWarpTarget(ActiveWarpTargetName);
			}
		}
	}

	if (SpacingModifier.IsValid())
	{
		SpacingModifier->SourceAbility = nullptr;
		SpacingModifier->SetState(ERootMotionModifierState::MarkedForRemoval);
		SpacingModifier = nullptr;
	}

	if (USL_PlayerCombatComponent* CombatComp = GetPlayerCombatComponentFromActorInfo())
	{
		CombatComp->SetMeleeHitAssistTarget(nullptr);
	}

	ActiveWarpTargetName = NAME_None;
	ActiveWarpDistance = 0.f;
	ActiveMeleeContactMargin = 40.f;
	ActiveWarpHalfAngle = 0.f;
	bHasSoftLock = false;
	SoftLockTarget = nullptr;
}

void USL_PlayerGameplayAbility::OnMeleeWarpPreUpdate(UMotionWarpingComponent* MotionWarping)
{
	if (!MotionWarping || ActiveWarpTargetName.IsNone()) return;

	const ASL_PlayerCharacter* Player = GetPlayerCharacterFromActorInfo();

	if (!Player || !Player->GetRootMotionAnimMontageInstance()) return;

	// The spacing clamp has to sit on the montage playing right now, so it is rebuilt before each warp update.
	if (SpacingModifier.IsValid())
	{
		SpacingModifier->SourceAbility = nullptr;
		SpacingModifier->SetState(ERootMotionModifierState::MarkedForRemoval);
	}

	USL_RootMotionModifier_MeleeSpacing* NewModifier = NewObject<USL_RootMotionModifier_MeleeSpacing>(MotionWarping);
	NewModifier->SourceAbility = this;
	NewModifier->StartTime = 0.f;
	NewModifier->EndTime = 1000.f;

	if (const FAnimMontageInstance* MontageInstance = Player->GetRootMotionAnimMontageInstance())
	{
		NewModifier->Animation = MontageInstance->Montage;
	}

	MotionWarping->AddModifier(NewModifier);
	SpacingModifier = NewModifier;
}

AActor* USL_PlayerGameplayAbility::GetMeleeSpacingTarget()
{
	const ASL_PlayerCharacter* Player = GetPlayerCharacterFromActorInfo();

	if (!Player || ActiveWarpTargetName.IsNone()) return nullptr;

	return FindMeleeWarpTarget(Player, ActiveWarpDistance, ActiveWarpHalfAngle);
}

void USL_RootMotionModifier_MeleeSpacing::Update(const FMotionWarpingUpdateContext& Context)
{
	if (!SourceAbility.IsValid())
	{
		SetState(ERootMotionModifierState::MarkedForRemoval);
		return;
	}

	PreviousPosition = Context.PreviousPosition;
	CurrentPosition = Context.CurrentPosition;
	Weight = Context.Weight;
	PlayRate = Context.PlayRate;

	if (GetState() != ERootMotionModifierState::Active)
	{
		SetState(ERootMotionModifierState::Active);
	}
}

FTransform USL_RootMotionModifier_MeleeSpacing::ProcessRootMotion(const FTransform& InRootMotion, float /*DeltaSeconds*/)
{
	USL_PlayerGameplayAbility* Ability = SourceAbility.Get();

	const UMotionWarpingBaseAdapter* Adapter = GetOwnerAdapter();

	AActor* Actor = GetActorOwner();

	if (!Ability || !Adapter || !Actor) return InRootMotion;

	AActor* Target = Ability->GetMeleeSpacingTarget();
	if (!Target) return InRootMotion;

	const float StopDistance = Ability->GetActiveMeleeStopDistance();
	if (StopDistance <= 0.f) return InRootMotion;

	const FTransform MeshTransform = FTransform(Adapter->GetBaseVisualRotationOffset(), Adapter->GetBaseVisualTranslationOffset()) * Actor->GetActorTransform();
	FVector ToTarget = MeshTransform.InverseTransformPositionNoScale(Target->GetActorLocation());
	ToTarget.Z = 0.f;

	const float Distance = ToTarget.Size();

	FVector Direction = ToTarget.GetSafeNormal();

	if (Direction.IsNearlyZero())
	{
		FVector LocalForward = MeshTransform.InverseTransformVectorNoScale(Actor->GetActorForwardVector());
		LocalForward.Z = 0.f;
		Direction = LocalForward.GetSafeNormal();
	}

	if (Direction.IsNearlyZero()) return InRootMotion;

	FVector Delta = InRootMotion.GetTranslation();
	FVector Horizontal = Delta;
	Horizontal.Z = 0.f;

	// Cut only the part of this frame that would step closer than the stop distance.
	const float Inward = FVector::DotProduct(Horizontal, Direction);
	const float AllowedInward = FMath::Max(0.f, Distance - StopDistance);

	if (Inward <= AllowedInward) return InRootMotion;

	Horizontal -= Direction * (Inward - AllowedInward);
	Delta.X = Horizontal.X;
	Delta.Y = Horizontal.Y;

	FTransform ClampedRootMotion = InRootMotion;
	ClampedRootMotion.SetTranslation(Delta);

	return ClampedRootMotion;
}

void USL_PlayerGameplayAbility::ApplyMeleeMotionWarp()
{
	ASL_PlayerCharacter* Player = GetPlayerCharacterFromActorInfo();

	if (!Player || ActiveWarpTargetName.IsNone()) return;

	UMotionWarpingComponent* MotionWarping = Player->GetMotionWarpingComponent();

	if (!MotionWarping) return;

	USL_PlayerCombatComponent* CombatComp = GetPlayerCombatComponentFromActorInfo();

	AActor* Target = FindMeleeWarpTarget(Player, ActiveWarpDistance, ActiveWarpHalfAngle);

	if (!Target)
	{
		if (CombatComp)
		{
			CombatComp->SetMeleeHitAssistTarget(nullptr);
		}

		MotionWarping->RemoveWarpTarget(ActiveWarpTargetName);

		return;
	}

	if (CombatComp)
	{
		CombatComp->SetMeleeHitAssistTarget(Target);
	}

	const FVector PlayerLocation = Player->GetActorLocation();

	FVector ToTarget = Target->GetActorLocation() - PlayerLocation;
	ToTarget.Z = 0.f;

	const FVector Direction = ToTarget.GetSafeNormal();

	if (Direction.IsNearlyZero())
	{
		MotionWarping->RemoveWarpTarget(ActiveWarpTargetName);
		return;
	}

	const float StopDistance = ComputeMeleeStopDistance(Player, Target);

	// Stop at capsule edge plus contact margin so the blade can still reach.
	FVector WarpLocation = Target->GetActorLocation() - Direction * StopDistance;
	WarpLocation.Z = PlayerLocation.Z;

	const FRotator WarpRotation(0.f, Direction.Rotation().Yaw, 0.f);

	MotionWarping->AddOrUpdateWarpTargetFromLocationAndRotation(ActiveWarpTargetName, WarpLocation, WarpRotation);
}

float USL_PlayerGameplayAbility::ComputeMeleeStopDistance(const ASL_PlayerCharacter* Player, const AActor* Target) const
{
	float PlayerRadius = 42.f;

	if (Player)
	{
		if (const UCapsuleComponent* PlayerCapsule = Player->GetCapsuleComponent())
		{
			PlayerRadius = PlayerCapsule->GetScaledCapsuleRadius();
		}
	}

	float TargetRadius = 42.f;

	if (const ACharacter* TargetCharacter = Cast<ACharacter>(Target))
	{
		if (const UCapsuleComponent* TargetCapsule = TargetCharacter->GetCapsuleComponent())
		{
			TargetRadius = TargetCapsule->GetScaledCapsuleRadius();
		}
	}

	float ContactMargin = ActiveMeleeContactMargin;

	// Older absolute stop distances (~130) convert to a blade contact margin so hits stay reliable.
	if (ContactMargin > 80.f)
	{
		ContactMargin = 40.f;
	}

	return PlayerRadius + TargetRadius + FMath::Max(ContactMargin, 10.f);
}

float USL_PlayerGameplayAbility::GetActiveMeleeStopDistance()
{
	return ComputeMeleeStopDistance(GetPlayerCharacterFromActorInfo(), GetMeleeSpacingTarget());
}

TObjectPtr<AActor> USL_PlayerGameplayAbility::FindMeleeWarpTarget(const ASL_PlayerCharacter* Player, float WarpDistance, float HalfAngle) const
{
	if (!Player) return nullptr;

	if (AActor* LockedTarget = FindLockedWarpTarget())
	{
		if (IsEnemyInMeleeWarpRange(Player, LockedTarget, WarpDistance))
		{
			return LockedTarget;
		}
	}

	if (bHasSoftLock)
	{
		// Do not swap targets mid-swing. If this enemy leaves range, the swing does not warp.
		AActor* CommittedTarget = SoftLockTarget.Get();

		if (CommittedTarget && IsEnemyInMeleeWarpRange(Player, CommittedTarget, WarpDistance))
		{
			return CommittedTarget;
		}

		return nullptr;
	}

	UWorld* World = Player->GetWorld();

	if (!World) return nullptr;

	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(MeleeAttackWarp), false, Player);
	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_Pawn);

	World->OverlapMultiByObjectType(
		Overlaps,
		Player->GetActorLocation(),
		FQuat::Identity,
		ObjectParams,
		FCollisionShape::MakeSphere(WarpDistance),
		QueryParams
	);

	const FVector Forward = Player->GetActorForwardVector().GetSafeNormal2D();
	const float MinDot = FMath::Cos(FMath::DegreesToRadians(HalfAngle));

	AActor* BestEnemy = nullptr;
	float BestDistanceSq = TNumericLimits<float>::Max();

	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Enemy = Overlap.GetActor();

		if (!IsEnemyInMeleeWarpRange(Player, Enemy, WarpDistance)) continue;

		const FVector ToEnemy = (Enemy->GetActorLocation() - Player->GetActorLocation()).GetSafeNormal2D();

		if (FVector::DotProduct(Forward, ToEnemy) < MinDot) continue;

		const float DistanceSq = FVector::DistSquared2D(Player->GetActorLocation(), Enemy->GetActorLocation());
		
		if (DistanceSq < BestDistanceSq)
		{
			BestDistanceSq = DistanceSq;
			BestEnemy = Enemy;
		}
	}

	return BestEnemy;
}

TObjectPtr<AActor> USL_PlayerGameplayAbility::FindSoftLockTarget(const ASL_PlayerCharacter* Player, float WarpDistance, float HalfAngle) const
{
	if (!Player) return nullptr;

	UWorld* World = Player->GetWorld();

	if (!World) return nullptr;

	const AController* Controller = Player->GetController();
	FVector AimDirection = Controller
		? Controller->GetControlRotation().Vector().GetSafeNormal2D()
		: Player->GetActorForwardVector().GetSafeNormal2D();

	if (AimDirection.IsNearlyZero())
	{
		AimDirection = Player->GetActorForwardVector().GetSafeNormal2D();
	}

	if (AimDirection.IsNearlyZero()) return nullptr;

	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(MeleeSoftLock), false, Player);
	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_Pawn);

	World->OverlapMultiByObjectType(
		Overlaps,
		Player->GetActorLocation(),
		FQuat::Identity,
		ObjectParams,
		FCollisionShape::MakeSphere(WarpDistance),
		QueryParams
	);

	const float CameraHalfAngle = FMath::Min(HalfAngle, 90.f);
	AActor* BestEnemy = nullptr;
	float BestScore = TNumericLimits<float>::Max();

	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Enemy = Overlap.GetActor();

		if (!IsEnemyInMeleeWarpRange(Player, Enemy, WarpDistance)) continue;

		const FVector ToEnemy = Enemy->GetActorLocation() - Player->GetActorLocation();
		const float Distance = ToEnemy.Size2D();
		const FVector Direction = ToEnemy.GetSafeNormal2D();
		
		if (Direction.IsNearlyZero()) continue;

		const float Dot = FVector::DotProduct(AimDirection, Direction);
		const float AngleDegrees = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(Dot, -1.f, 1.f)));

		if (AngleDegrees > CameraHalfAngle) continue;

		// Camera angle, plus a small distance bias so a closer enemy can beat one that is only a little more centered.
		const float DistanceBias = WarpDistance > 0.f ? (Distance / WarpDistance) * 12.f : 0.f;
		const float Score = AngleDegrees + DistanceBias;

		if (Score < BestScore)
		{
			BestScore = Score;
			BestEnemy = Enemy;
		}
	}

	return BestEnemy;
}

TObjectPtr<AActor> USL_PlayerGameplayAbility::FindLockedWarpTarget() const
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

bool USL_PlayerGameplayAbility::IsEnemyInMeleeWarpRange(const ASL_PlayerCharacter* Player, AActor* Enemy, float WarpDistance) const
{
	ASL_EnemyCharacter* EnemyCharacter = Cast<ASL_EnemyCharacter>(Enemy);

	if (!Player || !EnemyCharacter) return false;

	if (USL_FunctionLibrary::NativeDoesActorHaveTag(EnemyCharacter, SL_GameplayTags::Shared_Status_Death)) return false;

	if (USL_FunctionLibrary::NativeDoesActorHaveTag(EnemyCharacter, SL_GameplayTags::Enemy_Status_Vanished)) return false;

	return FVector::Dist2D(Player->GetActorLocation(), EnemyCharacter->GetActorLocation()) <= WarpDistance;
}