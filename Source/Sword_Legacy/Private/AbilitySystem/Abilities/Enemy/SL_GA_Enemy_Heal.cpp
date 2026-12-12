#include "AbilitySystem/Abilities/Enemy/SL_GA_Enemy_Heal.h"
#include "GameplayEffect.h"
#include "GameplayTags/SL_GameplayTags.h"

USL_GA_Enemy_Heal::USL_GA_Enemy_Heal()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;

	AbilityTags.AddTag(SL_GameplayTags::Enemy_Ability_Heal);

	ActivationBlockedTags.AddTag(SL_GameplayTags::Shared_Status_Death);
}

void USL_GA_Enemy_Heal::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	if (!HealEffectClass)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	FGameplayEffectSpecHandle HealSpec = MakeOutgoingGameplayEffectSpec(HealEffectClass, GetAbilityLevel());

	if (!HealSpec.IsValid())
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	ApplyGameplayEffectSpecToOwner(Handle, ActorInfo, ActivationInfo, HealSpec);

	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}