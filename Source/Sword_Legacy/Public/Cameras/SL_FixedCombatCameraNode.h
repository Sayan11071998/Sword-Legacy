#pragma once

#include "Core/CameraNode.h"
#include "SL_FixedCombatCameraNode.generated.h"

UCLASS(meta = (DisplayName = "SL Fixed Combat Camera", CameraNodeCategories = "Common,Transform"))
class SWORD_LEGACY_API USL_FixedCombatCameraNode : public UCameraNode
{
	GENERATED_BODY()

protected:
	// ~ Begin UCameraNode Interface
	virtual FCameraNodeEvaluatorPtr OnBuildEvaluator(FCameraNodeEvaluatorBuilder& Builder) const override;
	// ~ End UCameraNode Interface

public:
	// Zero uses the built-in pull-back. The shot then aims at the fight.
	UPROPERTY(EditAnywhere, Category = "Camera")
	FVector LocationOffset = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, Category = "Camera")
	FRotator RotationOffset = FRotator::ZeroRotator;
};