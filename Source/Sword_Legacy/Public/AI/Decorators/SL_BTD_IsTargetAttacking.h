#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTDecorator.h"
#include "SL_BTD_IsTargetAttacking.generated.h"

UCLASS(meta = (DisplayName = "Is Target Attacking"))
class SWORD_LEGACY_API USL_BTD_IsTargetAttacking : public UBTDecorator
{
	GENERATED_BODY()

public:
	USL_BTD_IsTargetAttacking();

	// ~ Begin UBTNode Interface
	virtual void InitializeFromAsset(UBehaviorTree& Asset) override;
	virtual FString GetStaticDescription() const override;
	virtual void TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
	// ~ End UBTNode Interface

protected:
	// ~ Begin UBTDecorator Interface
	virtual bool CalculateRawConditionValue(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) const override;
	// ~ End UBTDecorator Interface

	bool IsIncomingAttackActive(UBehaviorTreeComponent& OwnerComp) const;

private:
	UPROPERTY(EditAnywhere, Category = "Condition")
	FBlackboardKeySelector InTargetActorKey;

	UPROPERTY(EditAnywhere, Category = "Condition")
	bool bInverseConditionCheck;
};