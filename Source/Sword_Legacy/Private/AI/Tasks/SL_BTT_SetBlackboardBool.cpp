#include "AI/Tasks/SL_BTT_SetBlackboardBool.h"
#include "AIController.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BehaviorTree/BlackboardData.h"

USL_BTT_SetBlackboardBool::USL_BTT_SetBlackboardBool()
{
	NodeName = TEXT("Set Blackboard Bool");

	BoolKey.AddBoolFilter(this, GET_MEMBER_NAME_CHECKED(ThisClass, BoolKey));
}

void USL_BTT_SetBlackboardBool::InitializeFromAsset(UBehaviorTree& Asset)
{
	Super::InitializeFromAsset(Asset);

	if (UBlackboardData* BBAsset = GetBlackboardAsset())
	{
		BoolKey.ResolveSelectedKey(*BBAsset);
	}
}

FString USL_BTT_SetBlackboardBool::GetStaticDescription() const
{
	const FString KeyDescription = BoolKey.SelectedKeyName.IsNone() ? TEXT("None") : BoolKey.SelectedKeyName.ToString();

	return FString::Printf(TEXT("Set %s to %s"), *KeyDescription, bValue ? TEXT("true") : TEXT("false"));
}

EBTNodeResult::Type USL_BTT_SetBlackboardBool::OnEnemyExecuteTask(AAIController* OwnerController, ASL_EnemyCharacter* OwningEnemyCharacter)
{
	UBlackboardComponent* Blackboard = OwnerController ? OwnerController->GetBlackboardComponent() : nullptr;

	if (!Blackboard || BoolKey.SelectedKeyName.IsNone())
	{
		return EBTNodeResult::Failed;
	}

	Blackboard->SetValueAsBool(BoolKey.SelectedKeyName, bValue);

	return EBTNodeResult::Succeeded;
}