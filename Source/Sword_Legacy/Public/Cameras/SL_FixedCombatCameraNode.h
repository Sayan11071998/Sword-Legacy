#pragma once

#include "Core/CameraNode.h"
#include "SL_FixedCombatCameraNode.generated.h"

UCLASS(meta = (DisplayName = "SL Fixed Combat Camera", CameraNodeCategories = "Common,Transform"))
class SWORD_LEGACY_API USL_FixedCombatCameraNode : public UCameraNode
{
	GENERATED_BODY()

public:
	// Added on the captured view. X moves along the view, negative pulls back. Y moves right. Z moves up.
	// Zero uses the built-in pull-back of -280, 40, 90. The shot then aims at the fight and holds.
	UPROPERTY(EditAnywhere, Category = "Camera")
	FVector LocationOffset = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, Category = "Camera")
	FRotator RotationOffset = FRotator::ZeroRotator;

protected:
	// ~ Begin UCameraNode Interface
	virtual FCameraNodeEvaluatorPtr OnBuildEvaluator(FCameraNodeEvaluatorBuilder& Builder) const override;
	// ~ End UCameraNode Interface
};