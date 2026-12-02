#pragma once

#include "GameplayTagContainer.h"
#include "SL_CameraTypes.generated.h"

USTRUCT(BlueprintType)
struct FSL_CameraChooserContext
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Camera")
	FGameplayTagContainer ActionStates;
};