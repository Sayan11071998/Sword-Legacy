#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "UObject/Interface.h"
#include "SL_AnimNotifyTagReceiverInterface.generated.h"

UINTERFACE(BlueprintType)
class USL_AnimNotifyTagReceiverInterface : public UInterface
{
	GENERATED_BODY()
};

class SWORD_LEGACY_API ISL_AnimNotifyTagReceiverInterface
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, Category = "AnimNotify|GameplayTag")
	void OnAnimNotifyAddGameplayTags(const FGameplayTagContainer& GameplayTags);

	UFUNCTION(BlueprintNativeEvent, Category = "AnimNotify|GameplayTag")
	void OnAnimNotifyRemoveGameplayTags(const FGameplayTagContainer& GameplayTags);
};