#pragma once

#include "CoreMinimal.h"
#include "AI/Tasks/SL_BTT_EnemyBase.h"
#include "GameplayTagContainer.h"
#include "SL_BTT_RemoveGameplayTag.generated.h"

UCLASS()
class SWORD_LEGACY_API USL_BTT_RemoveGameplayTag : public USL_BTT_EnemyBase
{
	GENERATED_BODY()

public:
	USL_BTT_RemoveGameplayTag();

	// ~ Begin UBTNode Interface
	virtual FString GetStaticDescription() const override;
	// ~ End UBTNode Interface

protected:
	// ~ Begin USL_BTT_EnemyBase Interface
	virtual EBTNodeResult::Type OnEnemyExecuteTask(AAIController* OwnerController, ASL_EnemyCharacter* OwningEnemyCharacter) override;
	// ~ End USL_BTT_EnemyBase Interface

private:
	UPROPERTY(EditAnywhere, Category = "Tag")
	FGameplayTag TagToRemove;
};