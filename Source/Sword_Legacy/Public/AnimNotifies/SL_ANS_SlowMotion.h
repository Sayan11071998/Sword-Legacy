#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "SL_ANS_SlowMotion.generated.h"

UCLASS(meta = (DisplayName = "SL ANS Slow Motion"))
class SWORD_LEGACY_API USL_ANS_SlowMotion : public UAnimNotifyState
{
	GENERATED_BODY()
	
public:
	// ~ Begin UAnimNotifyState Interface
	virtual void NotifyBegin(
		USkeletalMeshComponent* MeshComp,
		UAnimSequenceBase* Animation,
		float TotalDuration,
		const FAnimNotifyEventReference& EventReference	
	) override;
	
	virtual void NotifyEnd(
		USkeletalMeshComponent* MeshComp,
		UAnimSequenceBase* Animation,
		const FAnimNotifyEventReference& EventReference	
	) override;

	virtual FString GetNotifyName_Implementation() const override;
	// ~ End UAnimNotifyState Interface

protected:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Defaults", meta = (ClampMin = "0.01", ClampMax = "1.0"))
	float GlobalTimeDilationValue = 0.35f;
};