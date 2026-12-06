#include "AbilitySystem/Abilities/Enemy/SL_GA_Enemy_EnterVanish.h"
#include "Characters/SL_EnemyCharacter.h"
#include "GameplayTags/SL_GameplayTags.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"
#include "Utilities/SL_FunctionLibrary.h"

USL_GA_Enemy_EnterVanish::USL_GA_Enemy_EnterVanish()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;

	AbilityTags.AddTag(SL_GameplayTags::Enemy_Ability_EnterVanish);

	ActivationBlockedTags.AddTag(SL_GameplayTags::Shared_Status_Death);
}

bool USL_GA_Enemy_EnterVanish::CanActivateAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags,
	const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	if (!Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags)) return false;

	AActor* Avatar = ActorInfo ? ActorInfo->AvatarActor.Get() : nullptr;

	if (!Avatar) return false;

	if (USL_FunctionLibrary::NativeDoesActorHaveTag(Avatar, SL_GameplayTags::Enemy_Status_Vanished)) return false;
	if (USL_FunctionLibrary::NativeDoesActorHaveTag(Avatar, SL_GameplayTags::Enemy_Status_Attacking)) return false;
	if (USL_FunctionLibrary::NativeDoesActorHaveTag(Avatar, SL_GameplayTags::Enemy_Status_Blocking)) return false;
	if (USL_FunctionLibrary::NativeDoesActorHaveTag(Avatar, SL_GameplayTags::Enemy_Status_Dodging)) return false;
	if (USL_FunctionLibrary::NativeDoesActorHaveTag(Avatar, SL_GameplayTags::Enemy_Status_Rebounding)) return false;

	return true;
}

void USL_GA_Enemy_EnterVanish::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	ASL_EnemyCharacter* EnemyCharacter = GetEnemyCharacterFromActorInfo();
	AActor* Avatar = GetAvatarActorFromActorInfo();

	if (!EnemyCharacter || !Avatar
		|| EnemyCharacter->IsVanished()
		|| USL_FunctionLibrary::NativeDoesActorHaveTag(Avatar, SL_GameplayTags::Shared_Status_Death))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);

		return;
	}

	if (VanishFX)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(
			this,
			VanishFX,
			EnemyCharacter->GetActorLocation(),
			EnemyCharacter->GetActorRotation(),
			FVector::OneVector,
			true,
			true,
			ENCPoolMethod::None,
			true
		);
	}

	if (VanishSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, VanishSound, EnemyCharacter->GetActorLocation());
	}

	EnemyCharacter->SetVanished(true);

	const bool bStartHold = MinimumVanishTime > 0.f;

	if (bStartHold)
	{
		USL_FunctionLibrary::AddGameplayTagToActorIfNone(Avatar, SL_GameplayTags::Enemy_Cooldown_VanishHold);
	}

	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);

	// EndAbility clears timers on this ability, so the hide time starts after it.
	if (bStartHold)
	{
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().SetTimer(
				VanishHoldTimer,
				this,
				&USL_GA_Enemy_EnterVanish::ClearVanishHold,
				MinimumVanishTime,
				false
			);
		}
	}
}

void USL_GA_Enemy_EnterVanish::ClearVanishHold()
{
	if (AActor* Avatar = GetAvatarActorFromActorInfo())
	{
		USL_FunctionLibrary::RemoveGameplayTagFromActorIfFound(Avatar, SL_GameplayTags::Enemy_Cooldown_VanishHold);
	}
}