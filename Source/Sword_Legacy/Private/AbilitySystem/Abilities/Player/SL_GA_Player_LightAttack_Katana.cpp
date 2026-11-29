#include "AbilitySystem/Abilities/Player/SL_GA_Player_LightAttack_Katana.h"
#include "AbilitySystem/Abilities/Player/SL_GA_Player_RageHeavenlyStrike.h"
#include "AbilitySystem/SL_AbilitySystemComponent.h"
#include "AbilitySystemComponent.h"
#include "GameplayTags/SL_GameplayTags.h"
#include "Utilities/SL_FunctionLibrary.h"

USL_GA_Player_LightAttack_Katana::USL_GA_Player_LightAttack_Katana()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
}

void USL_GA_Player_LightAttack_Katana::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	AActor* AvatarActor = ActorInfo ? ActorInfo->AvatarActor.Get() : nullptr;

	const bool bRageActive = AvatarActor &&
		USL_FunctionLibrary::NativeDoesActorHaveTag(AvatarActor, SL_GameplayTags::Player_Status_Rage_Active);

	const bool bParryFollowUp = AvatarActor &&
		USL_FunctionLibrary::NativeDoesActorHaveTag(AvatarActor, SL_GameplayTags::Player_Status_JumpToFinisher);

	// Rage light is its own ability. A parry follow-up still plays the counter montage.
	if (bRageActive && !bParryFollowUp)
	{
		UGameplayAbility::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

		PrepareComboAttack();
		ResetComboCount();

		USL_AbilitySystemComponent* AbilitySystem = ActorInfo
			? Cast<USL_AbilitySystemComponent>(ActorInfo->AbilitySystemComponent.Get())
			: nullptr;

		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);

		if (AbilitySystem)
		{
			TryStartRageHeavenlyStrike(ActorInfo);
		}

		return;
	}

	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
}

bool USL_GA_Player_LightAttack_Katana::TryStartRageHeavenlyStrike(const FGameplayAbilityActorInfo* ActorInfo) const
{
	USL_AbilitySystemComponent* AbilitySystem = ActorInfo
		? Cast<USL_AbilitySystemComponent>(ActorInfo->AbilitySystemComponent.Get())
		: nullptr;

	if (!AbilitySystem) return false;

	if (AbilitySystem->TryActivateAbilityByTag(SL_GameplayTags::Player_Ability_RageHeavenlyStrike))
	{
		return true;
	}

	// A Blueprint grant can wipe the asset tag, so also look for the strike class.
	for (const FGameplayAbilitySpec& Spec : AbilitySystem->GetActivatableAbilities())
	{
		if (!Spec.Ability || !Spec.Ability->GetClass()->IsChildOf(USL_GA_Player_RageHeavenlyStrike::StaticClass())) continue;

		if (Spec.IsActive()) return true;

		return AbilitySystem->TryActivateAbility(Spec.Handle);
	}

	return false;
}