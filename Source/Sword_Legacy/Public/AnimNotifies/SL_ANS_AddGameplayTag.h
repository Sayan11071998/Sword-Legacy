#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "GameplayTagContainer.h"
#include "SL_ANS_AddGameplayTag.generated.h"

UCLASS(meta = (DisplayName = "SL ANS Add Gameplay Tag"))
class SWORD_LEGACY_API USL_ANS_AddGameplayTag : public UAnimNotifyState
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
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "GameplayTag", meta = (Categories = "Player.ActionState"))
	FGameplayTagContainer GameplayTags;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "GameplayTag")
	bool bRemoveOnEnd = true;
};