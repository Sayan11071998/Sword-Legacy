#include "AbilitySystem/Abilities/Enemy/SL_GA_Enemy_Heal.h"
#include "AbilitySystem/Effects/SL_GE_Enemy_Heal.h"
#include "AbilitySystem/SL_AttributeSet.h"
#include "AbilitySystemComponent.h"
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

	UAbilitySystemComponent* AbilitySystem = GetAbilitySystemComponentFromActorInfo();

	if (!AbilitySystem)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	const float MaxHealth = AbilitySystem->GetNumericAttribute(USL_AttributeSet::GetMaxHealthAttribute());
	const float HealAmount = MaxHealth * HealPercentOfMax;

	FGameplayEffectSpecHandle HealSpec = MakeOutgoingGameplayEffectSpec(USL_GE_Enemy_Heal::StaticClass(), GetAbilityLevel());

	if (!HealSpec.IsValid() || HealAmount <= 0.f)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	HealSpec.Data->SetSetByCallerMagnitude(SL_GameplayTags::Enemy_SetByCaller_Heal, HealAmount);
	ApplyGameplayEffectSpecToOwner(Handle, ActorInfo, ActivationInfo, HealSpec);

	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}