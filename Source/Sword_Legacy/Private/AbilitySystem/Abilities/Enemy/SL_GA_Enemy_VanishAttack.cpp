#include "AbilitySystem/Abilities/Enemy/SL_GA_Enemy_VanishAttack.h"
#include "AbilitySystem/SL_AbilitySystemComponent.h"
#include "Characters/SL_EnemyCharacter.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/Character.h"
#include "GameplayTags/SL_GameplayTags.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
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

bool USL_GA_Enemy_VanishAttack::CanActivateAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags,
	const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	if (!Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags)) return false;

	const AActor* Avatar = ActorInfo ? ActorInfo->AvatarActor.Get() : nullptr;
	if (!Avatar) return false;

	return !USL_FunctionLibrary::NativeDoesActorHaveTag(const_cast<AActor*>(Avatar), SL_GameplayTags::Enemy_Cooldown_VanishHold);
}

void USL_GA_Enemy_VanishAttack::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	USL_EnemyGameplayAbility::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	bCooldownStarted = false;
	bAppeared = false;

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
	if (!Target || !PlaceAtStrikeRange(Target))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	if (ASL_EnemyCharacter* EnemyCharacter = GetEnemyCharacterFromActorInfo())
	{
		if (RevealSound)
		{
			UGameplayStatics::PlaySoundAtLocation(this, RevealSound, EnemyCharacter->GetActorLocation());
		}

		EnemyCharacter->SetVanished(false);
	}

	bAppeared = true;
	PlayMeleeAttackMontage();
}

void USL_GA_Enemy_VanishAttack::EndAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	bool bReplicateEndAbility, bool bWasCancelled)
{
	const bool bRevanish = !bWasCancelled && bAppeared;
	const bool bStayOut = bWasCancelled && bAppeared;
	const bool bStartCooldown = bAppeared && MontageToPlay && VanishCooldown > 0.f && !bCooldownStarted;

	if (bStartCooldown)
	{
		bCooldownStarted = true;

		if (AActor* Avatar = GetAvatarActorFromActorInfo())
		{
			USL_FunctionLibrary::AddGameplayTagToActorIfNone(Avatar, SL_GameplayTags::Enemy_Cooldown_VanishAttack);
		}
	}

	USL_AbilitySystemComponent* AbilitySystem = nullptr;

	if (ASL_EnemyCharacter* EnemyCharacter = GetEnemyCharacterFromActorInfo())
	{
		AbilitySystem = EnemyCharacter->GetCharacterAbilitySystemComponent();

		if (bStayOut)
		{
			EnemyCharacter->BeginVisibleWindow();
		}
	}

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);

	// A finished swing drops them back into the vanished state. A hit leaves them out.
	if (bRevanish && AbilitySystem)
	{
		AbilitySystem->TryActivateAbilityByTag(SL_GameplayTags::Enemy_Ability_EnterVanish);
	}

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