#pragma once

#include "Core/CameraNode.h"
#include "SL_FixedCombatCameraNode.generated.h"

UCLASS(meta = (DisplayName = "SL Fixed Combat Camera", CameraNodeCategories = "Common,Transform"))
class SWORD_LEGACY_API USL_FixedCombatCameraNode : public UCameraNode
{
	GENERATED_BODY()

public:
	// X moves along the camera view. Negative pulls back. Y moves right. Z moves up.
	UPROPERTY(EditAnywhere, Category = "Camera")
	FVector LocationOffset = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, Category = "Camera")
	FRotator RotationOffset = FRotator::ZeroRotator;

protected:
	// ~ Begin UCameraNode Interface
	virtual FCameraNodeEvaluatorPtr OnBuildEvaluator(FCameraNodeEvaluatorBuilder& Builder) const override;
	// ~ End UCameraNode Interface
};