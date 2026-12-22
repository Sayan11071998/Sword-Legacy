#include "AI/Decorators/SL_BTD_IsTargetAttacking.h"
#include "AIController.h"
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
	FlowAbortMode = EBTFlowAbortMode::None;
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

	return FString::Printf(TEXT("Condition: Expect %sincoming player attack"), *InverseText);
}

bool USL_BTD_IsTargetAttacking::CalculateRawConditionValue(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) const
{
	const bool bIncomingAttack = IsIncomingAttackActive(OwnerComp);

	return bInverseConditionCheck ? !bIncomingAttack : bIncomingAttack;
}

void USL_BTD_IsTargetAttacking::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	Super::TickNode(OwnerComp, NodeMemory, DeltaSeconds);

	ConditionalFlowAbort(OwnerComp, EBTDecoratorAbortRequest::ConditionResultChanged);
}

bool USL_BTD_IsTargetAttacking::IsIncomingAttackActive(UBehaviorTreeComponent& OwnerComp) const
{
	const AAIController* AIController = OwnerComp.GetAIOwner();
	AActor* OwnerPawn = AIController ? AIController->GetPawn() : nullptr;

	if (!OwnerPawn) return false;

	UAbilitySystemComponent* AbilitySystemComponent = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(OwnerPawn);
	
	if (!AbilitySystemComponent) return false;

	return AbilitySystemComponent->HasMatchingGameplayTag(SL_GameplayTags::Enemy_Status_IncomingAttack);
}