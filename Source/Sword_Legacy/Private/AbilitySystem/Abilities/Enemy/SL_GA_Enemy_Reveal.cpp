#include "AbilitySystem/Abilities/Enemy/SL_GA_Enemy_Reveal.h"
#include "Characters/SL_EnemyCharacter.h"
#include "GameplayTags/SL_GameplayTags.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Utilities/SL_FunctionLibrary.h"

USL_GA_Enemy_Reveal::USL_GA_Enemy_Reveal()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;

	AbilityTags.AddTag(SL_GameplayTags::Enemy_Ability_Reveal);

	ActivationBlockedTags.AddTag(SL_GameplayTags::Shared_Status_Death);
}

bool USL_GA_Enemy_Reveal::CanActivateAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags,
	const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	if (!Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags)) return false;

	const AActor* Avatar = ActorInfo ? ActorInfo->AvatarActor.Get() : nullptr;

	if (!Avatar) return false;

	return !USL_FunctionLibrary::NativeDoesActorHaveTag(const_cast<AActor*>(Avatar), SL_GameplayTags::Enemy_Cooldown_VanishHold);
}

void USL_GA_Enemy_Reveal::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	AActor* Avatar = GetAvatarActorFromActorInfo();

	if (!Avatar || USL_FunctionLibrary::NativeDoesActorHaveTag(Avatar, SL_GameplayTags::Shared_Status_Death))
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

		EnemyCharacter->BeginVisibleWindow(VisibleDuration);
	}

	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}