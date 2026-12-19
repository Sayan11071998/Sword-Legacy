#include "AI/Decorators/SL_BTD_IsTargetAttacking.h"
#include "AbilitySystem/Abilities/Player/SL_GA_Player_ComboAttack.h"
#include "AbilitySystem/Abilities/Player/SL_GA_Player_HeavyWeaponAbility_Katana.h"
#include "AbilitySystem/Abilities/Player/SL_GA_Player_LightWeaponAbility_Katana.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BehaviorTree/BlackboardData.h"
#include "GameplayTags/SL_GameplayTags.h"

USL_BTD_IsTargetAttacking::USL_BTD_IsTargetAttacking()
{
	NodeName = TEXT("Is Target Attacking");

	bInverseConditionCheck = false;
	FlowAbortMode = EBTFlowAbortMode::LowerPriority;
	INIT_DECORATOR_NODE_NOTIFY_FLAGS();

	InTargetActorKey.AddObjectFilter(this, GET_MEMBER_NAME_CHECKED(ThisClass, InTargetActorKey), AActor::StaticClass());
	InTargetActorKey.SelectedKeyName = TEXT("TargetActor");
}

void USL_BTD_IsTargetAttacking::InitializeFromAsset(UBehaviorTree& Asset)
{
	Super::InitializeFromAsset(Asset);

	if (UBlackboardData* BBAsset = GetBlackboardAsset())
	{
		InTargetActorKey.ResolveSelectedKey(*BBAsset);
	}
}

FString USL_BTD_IsTargetAttacking::GetStaticDescription() const
{
	const FString InverseText = bInverseConditionCheck ? TEXT("NOT ") : TEXT("");

	return FString::Printf(TEXT("Condition: Expect %s%s to be attacking"), *InverseText, *InTargetActorKey.SelectedKeyName.ToString());
}

bool USL_BTD_IsTargetAttacking::CalculateRawConditionValue(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) const
{
	UBlackboardComponent* BlackboardComp = OwnerComp.GetBlackboardComponent();

	if (!BlackboardComp)
	{
		return bInverseConditionCheck;
	}

	const AActor* TargetActor = Cast<AActor>(BlackboardComp->GetValueAsObject(InTargetActorKey.SelectedKeyName));
	const bool bIsAttacking = IsTargetAttacking(TargetActor);

	return bInverseConditionCheck ? !bIsAttacking : bIsAttacking;
}

void USL_BTD_IsTargetAttacking::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	Super::TickNode(OwnerComp, NodeMemory, DeltaSeconds);

	ConditionalFlowAbort(OwnerComp, EBTDecoratorAbortRequest::ConditionResultChanged);
}

bool USL_BTD_IsTargetAttacking::IsTargetAttacking(const AActor* TargetActor) const
{
	if (!TargetActor) return false;

	UAbilitySystemComponent* AbilitySystemComponent = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(const_cast<AActor*>(TargetActor));
	
	if (!AbilitySystemComponent) return false;

	if (AbilitySystemComponent->HasMatchingGameplayTag(SL_GameplayTags::Player_Status_Blocking)) return false;

	for (const FGameplayAbilitySpec& AbilitySpec : AbilitySystemComponent->GetActivatableAbilities())
	{
		if (!AbilitySpec.IsActive() || !AbilitySpec.Ability) continue;

		const UClass* AbilityClass = AbilitySpec.Ability->GetClass();

		if (AbilityClass->IsChildOf(USL_GA_Player_ComboAttack::StaticClass())
			|| AbilityClass->IsChildOf(USL_GA_Player_LightWeaponAbility_Katana::StaticClass())
			|| AbilityClass->IsChildOf(USL_GA_Player_HeavyWeaponAbility_Katana::StaticClass()))
		{
			return true;
		}
	}

	return false;
}