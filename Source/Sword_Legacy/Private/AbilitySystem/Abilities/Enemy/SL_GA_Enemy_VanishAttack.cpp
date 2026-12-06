#include "AbilitySystem/Abilities/Enemy/SL_GA_Enemy_VanishAttack.h"
#include "Abilities/Tasks/AbilityTask_WaitDelay.h"
#include "AIController.h"
#include "Characters/SL_EnemyCharacter.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameplayTags/SL_GameplayTags.h"
#include "Kismet/KismetMathLibrary.h"
#include "NavigationSystem.h"
#include "TimerManager.h"
#include "Utilities/SL_FunctionLibrary.h"

USL_GA_Enemy_VanishAttack::USL_GA_Enemy_VanishAttack()
{
	AbilityTags.AddTag(SL_GameplayTags::Enemy_Ability_VanishAttack);
	ActivationBlockedTags.AddTag(SL_GameplayTags::Enemy_Cooldown_VanishAttack);

	AttackWarpDistance = 450.f;
	AttackStopDistance = 140.f;
	AttackWarpHalfAngle = 180.f;
}

void USL_GA_Enemy_VanishAttack::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	// The melee parent starts the swing immediately. This attack waits until the body comes back.
	USL_EnemyGameplayAbility::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	bCooldownStarted = false;

	AActor* Avatar = GetAvatarActorFromActorInfo();
	const bool bCannotStart = !Avatar || !MontageToPlay
		|| USL_FunctionLibrary::NativeDoesActorHaveTag(Avatar, SL_GameplayTags::Enemy_Status_Rebounding)
		|| USL_FunctionLibrary::NativeDoesActorHaveTag(Avatar, SL_GameplayTags::Enemy_Status_UnderAttack)
		|| USL_FunctionLibrary::NativeDoesActorHaveTag(Avatar, SL_GameplayTags::Shared_Status_Death);

	if (bCannotStart)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);

		return;
	}

	ListenForMeleeHit();

	AActor* Target = GetBlackboardAttackTarget();

	if (!Target)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);

		return;
	}

	if (APawn* EnemyPawn = Cast<APawn>(Avatar))
	{
		if (AAIController* AIController = Cast<AAIController>(EnemyPawn->GetController()))
		{
			AIController->StopMovement();
		}
	}

	if (ASL_EnemyCharacter* EnemyCharacter = GetEnemyCharacterFromActorInfo())
	{
		const FRotator LookAtRot = UKismetMathLibrary::FindLookAtRotation(
			EnemyCharacter->GetActorLocation(),
			Target->GetActorLocation()
		);

		EnemyCharacter->SetActorRotation(FRotator(0.f, LookAtRot.Yaw, 0.f));
	}

	if (TellTime <= 0.f)
	{
		BeginFade();

		return;
	}

	UAbilityTask_WaitDelay* TellTask = UAbilityTask_WaitDelay::WaitDelay(this, TellTime);
	if (!TellTask)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);

		return;
	}

	TellTask->OnFinish.AddDynamic(this, &USL_GA_Enemy_VanishAttack::BeginFade);
	TellTask->ReadyForActivation();
}

void USL_GA_Enemy_VanishAttack::EndAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	bool bReplicateEndAbility, bool bWasCancelled)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(FadeTimer);
	}

	RestoreBody();

	const bool bStartCooldown = MontageToPlay && VanishCooldown > 0.f && !bCooldownStarted;
	if (bStartCooldown)
	{
		bCooldownStarted = true;

		if (AActor* Avatar = GetAvatarActorFromActorInfo())
		{
			USL_FunctionLibrary::AddGameplayTagToActorIfNone(Avatar, SL_GameplayTags::Enemy_Cooldown_VanishAttack);
		}
	}

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);

	// EndAbility clears timers on this ability, so the cooldown is started after it.
	if (bStartCooldown)
	{
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().SetTimer(
				VanishCooldownTimer,
				this,
				&USL_GA_Enemy_VanishAttack::ClearVanishCooldown,
				VanishCooldown,
				false
			);
		}
	}
}

void USL_GA_Enemy_VanishAttack::BeginFade()
{
	if (!IsActive()) return;

	HideBody();

	if (FadeTime <= 0.f)
	{
		FinishVanishAndStrike();

		return;
	}

	FadeElapsed = 0.f;

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(FadeTimer, this, &USL_GA_Enemy_VanishAttack::TickFade, 0.016f, true);
	}
}

void USL_GA_Enemy_VanishAttack::TickFade()
{
	if (!IsActive())
	{
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().ClearTimer(FadeTimer);
		}

		return;
	}

	FadeElapsed += 0.016f;
	const float Alpha = FMath::Clamp(FadeElapsed / FMath::Max(FadeTime, 0.01f), 0.f, 1.f);

	if (ASL_EnemyCharacter* EnemyCharacter = GetEnemyCharacterFromActorInfo())
	{
		EnemyCharacter->ApplyDissolveAmount(Alpha);
	}

	if (Alpha < 1.f) return;

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(FadeTimer);
	}

	FinishVanishAndStrike();
}

void USL_GA_Enemy_VanishAttack::FinishVanishAndStrike()
{
	if (!IsActive()) return;

	if (ASL_EnemyCharacter* EnemyCharacter = GetEnemyCharacterFromActorInfo())
	{
		EnemyCharacter->ApplyDissolveAmount(1.f);
	}

	if (!PlaceAtStrikeRange(GetBlackboardAttackTarget()))
	{
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);

		return;
	}

	RestoreBody();
	PlayMeleeAttackMontage();
}

void USL_GA_Enemy_VanishAttack::HideBody()
{
	ASL_EnemyCharacter* EnemyCharacter = GetEnemyCharacterFromActorInfo();

	if (!EnemyCharacter || bBodyHidden) return;

	if (UCapsuleComponent* Capsule = EnemyCharacter->GetCapsuleComponent())
	{
		SavedCapsuleCollision = Capsule->GetCollisionEnabled();
		Capsule->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	if (UCharacterMovementComponent* Movement = EnemyCharacter->GetCharacterMovement())
	{
		Movement->StopMovementImmediately();
		Movement->DisableMovement();
	}

	bBodyHidden = true;
}

void USL_GA_Enemy_VanishAttack::RestoreBody()
{
	ASL_EnemyCharacter* EnemyCharacter = GetEnemyCharacterFromActorInfo();

	if (!EnemyCharacter) return;

	EnemyCharacter->ApplyDissolveAmount(0.f);

	if (!bBodyHidden) return;

	if (UCapsuleComponent* Capsule = EnemyCharacter->GetCapsuleComponent())
	{
		Capsule->SetCollisionEnabled(SavedCapsuleCollision);
	}

	if (UCharacterMovementComponent* Movement = EnemyCharacter->GetCharacterMovement())
	{
		Movement->StopMovementImmediately();
		Movement->SetMovementMode(MOVE_Walking);
	}

	bBodyHidden = false;
}

bool USL_GA_Enemy_VanishAttack::PlaceAtStrikeRange(AActor* Target)
{
	ACharacter* EnemyCharacter = Cast<ACharacter>(GetAvatarActorFromActorInfo());

	if (!EnemyCharacter || !Target) return false;

	const FVector TargetLocation = Target->GetActorLocation();
	FVector AwayFromTarget = EnemyCharacter->GetActorLocation() - TargetLocation;
	AwayFromTarget.Z = 0.f;

	if (!AwayFromTarget.Normalize())
	{
		AwayFromTarget = -Target->GetActorForwardVector();
		AwayFromTarget.Z = 0.f;

		if (!AwayFromTarget.Normalize()) return false;
	}

	UNavigationSystemV1* NavSystem = FNavigationSystem::GetCurrent<UNavigationSystemV1>(EnemyCharacter->GetWorld());

	const float CapsuleHalfHeight = EnemyCharacter->GetCapsuleComponent()
		? EnemyCharacter->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()
		: 0.f;

	const float YawOffsets[] = {0.f, 35.f, -35.f, 70.f, -70.f, 180.f};

	for (const float YawOffset : YawOffsets)
	{
		const FVector Direction = AwayFromTarget.RotateAngleAxis(YawOffset, FVector::UpVector);
		FVector DesiredLocation = TargetLocation + Direction * AppearDistance;
		DesiredLocation.Z = EnemyCharacter->GetActorLocation().Z;

		if (NavSystem)
		{
			FNavLocation ProjectedLocation;

			if (!NavSystem->ProjectPointToNavigation(DesiredLocation, ProjectedLocation, FVector(120.f, 120.f, 200.f)))
			{
				continue;
			}

			DesiredLocation = ProjectedLocation.Location;
			DesiredLocation.Z += CapsuleHalfHeight;
		}

		if (!EnemyCharacter->SetActorLocation(DesiredLocation, false)) continue;

		const FRotator FaceTarget = (TargetLocation - EnemyCharacter->GetActorLocation()).Rotation();
		EnemyCharacter->SetActorRotation(FRotator(0.f, FaceTarget.Yaw, 0.f));

		return true;
	}

	return false;
}

void USL_GA_Enemy_VanishAttack::ClearVanishCooldown()
{
	if (AActor* Avatar = GetAvatarActorFromActorInfo())
	{
		USL_FunctionLibrary::RemoveGameplayTagFromActorIfFound(Avatar, SL_GameplayTags::Enemy_Cooldown_VanishAttack);
	}
}