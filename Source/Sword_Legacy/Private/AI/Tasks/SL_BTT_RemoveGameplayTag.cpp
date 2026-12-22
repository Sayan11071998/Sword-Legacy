#include "AI/Tasks/SL_BTT_RemoveGameplayTag.h"
#include "Characters/SL_EnemyCharacter.h"
#include "GameplayTags/SL_GameplayTags.h"
#include "Utilities/SL_FunctionLibrary.h"

USL_BTT_RemoveGameplayTag::USL_BTT_RemoveGameplayTag()
{
	NodeName = TEXT("Remove Gameplay Tag");
}

FString USL_BTT_RemoveGameplayTag::GetStaticDescription() const
{
	const FString TagDescription = TagToRemove.IsValid() ? TagToRemove.ToString() : TEXT("None");

	return FString::Printf(TEXT("Remove tag: %s"), *TagDescription);
}

EBTNodeResult::Type USL_BTT_RemoveGameplayTag::OnEnemyExecuteTask(AAIController* OwnerController, ASL_EnemyCharacter* OwningEnemyCharacter)
{
	USL_FunctionLibrary::RemoveGameplayTagFromActorIfFound(OwningEnemyCharacter, TagToRemove);

	return EBTNodeResult::Succeeded;
}