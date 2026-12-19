#include "AbilitySystem/Abilities/Enemy/SL_GA_Enemy_DeathBase.h"
#include "AbilitySystemComponent.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "AIController.h"
#include "BrainComponent.h"
#include "Animation/AnimInstance.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Characters/SL_EnemyCharacter.h"
#include "Interfaces/SL_EnemyDeathInterface.h"
#include "GameplayTags/SL_GameplayTags.h"

USL_GA_Enemy_DeathBase::USL_GA_Enemy_DeathBase()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerExecution;
	
	FAbilityTriggerData TriggerData;
	TriggerData.TriggerTag = SL_GameplayTags::Shared_Status_Death;
	TriggerData.TriggerSource = EGameplayAbilityTriggerSource::OwnedTagAdded;
	AbilityTriggers.Add(TriggerData);

	// A killing blow can land while a pose is still looping. Drop those abilities before the death montage starts.
	CancelAbilitiesWithTag.AddTag(SL_GameplayTags::Enemy_Ability_Block);
	CancelAbilitiesWithTag.AddTag(SL_GameplayTags::Enemy_Ability_Melee);
	CancelAbilitiesWithTag.AddTag(SL_GameplayTags::Enemy_Ability_HeavyMelee);
	CancelAbilitiesWithTag.AddTag(SL_GameplayTags::Enemy_Ability_Combo);
	CancelAbilitiesWithTag.AddTag(SL_GameplayTags::Enemy_Ability_DashAttack);
	CancelAbilitiesWithTag.AddTag(SL_GameplayTags::Enemy_Ability_VanishAttack);
	CancelAbilitiesWithTag.AddTag(SL_GameplayTags::Enemy_Ability_EnterVanish);
	CancelAbilitiesWithTag.AddTag(SL_GameplayTags::Enemy_Ability_Reveal);
	CancelAbilitiesWithTag.AddTag(SL_GameplayTags::Enemy_Ability_SideDodge);
	CancelAbilitiesWithTag.AddTag(SL_GameplayTags::Enemy_Ability_ParryRebound);
}

void USL_GA_Enemy_DeathBase::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	if (UAbilitySystemComponent* AbilitySystem = GetAbilitySystemComponentFromActorInfo())
	{
		FGameplayTagContainer TagsToCancel;
		TagsToCancel.AddTag(SL_GameplayTags::Enemy_Ability_Block);
		TagsToCancel.AddTag(SL_GameplayTags::Enemy_Ability_Melee);
		TagsToCancel.AddTag(SL_GameplayTags::Enemy_Ability_HeavyMelee);
		TagsToCancel.AddTag(SL_GameplayTags::Enemy_Ability_Combo);
		TagsToCancel.AddTag(SL_GameplayTags::Enemy_Ability_DashAttack);
		TagsToCancel.AddTag(SL_GameplayTags::Enemy_Ability_VanishAttack);
		TagsToCancel.AddTag(SL_GameplayTags::Enemy_Ability_EnterVanish);
		TagsToCancel.AddTag(SL_GameplayTags::Enemy_Ability_Reveal);
		TagsToCancel.AddTag(SL_GameplayTags::Enemy_Ability_SideDodge);
		TagsToCancel.AddTag(SL_GameplayTags::Enemy_Ability_ParryRebound);
		AbilitySystem->CancelAbilities(&TagsToCancel, nullptr, this);
	}

	if (ASL_EnemyCharacter* EnemyCharacter = Cast<ASL_EnemyCharacter>(GetAvatarActorFromActorInfo()))
	{
		EnemyCharacter->SetVanished(false);
	}

	if (APawn* Pawn = Cast<APawn>(GetAvatarActorFromActorInfo()))
	{
		if (AAIController* AIController = Cast<AAIController>(Pawn->GetController()))
		{
			if (UBrainComponent* Brain = AIController->GetBrainComponent())
			{
				Brain->StopLogic(TEXT("Death"));
			}

			AIController->StopMovement();
		}

		if (ACharacter* Character = Cast<ACharacter>(Pawn))
		{
			if (UCharacterMovementComponent* Movement = Character->GetCharacterMovement())
			{
				Movement->StopMovementImmediately();
			}

			if (UAnimInstance* AnimInstance = Character->GetMesh() ? Character->GetMesh()->GetAnimInstance() : nullptr)
			{
				AnimInstance->StopAllMontages(0.f);
			}
		}
	}

	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
	
	if (!MontagesToPlay.IsEmpty())
	{
		const int32 RandomIndex = FMath::RandRange(0, MontagesToPlay.Num() - 1);
		
		if (UAnimMontage* SelectedMontage = MontagesToPlay[RandomIndex])
		{
			UAbilityTask_PlayMontageAndWait* PlayMontageTask = UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(
				this,
				NAME_None,
				SelectedMontage
			);
			PlayMontageTask->OnCompleted.AddDynamic(this, &USL_GA_Enemy_DeathBase::OnDeathFinished);
			PlayMontageTask->OnBlendOut.AddDynamic(this, &USL_GA_Enemy_DeathBase::OnDeathFinished);
			PlayMontageTask->OnInterrupted.AddDynamic(this, &USL_GA_Enemy_DeathBase::OnDeathFinished);
			PlayMontageTask->OnCancelled.AddDynamic(this, &USL_GA_Enemy_DeathBase::OnDeathFinished);
			PlayMontageTask->ReadyForActivation();
		}
	}
	else
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
	}
	
	if (DeathSoundGameplayCueTag.IsValid())
	{
		FGameplayEffectContextHandle ContextHandle = GetAbilitySystemComponentFromActorInfo()->MakeEffectContext();
		K2_ExecuteGameplayCue(DeathSoundGameplayCueTag, ContextHandle);
	}
}

void USL_GA_Enemy_DeathBase::EndAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	bool bReplicateEndAbility, bool bWasCancelled)
{
	if (AActor* AvatarActor = ActorInfo->AvatarActor.Get())
	{
		if (AvatarActor->Implements<USL_EnemyDeathInterface>())
		{
			ISL_EnemyDeathInterface::Execute_OnEnemyDied(AvatarActor, DeathNiagaraSystem);
		}
	}
	
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void USL_GA_Enemy_DeathBase::OnDeathFinished()
{
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}