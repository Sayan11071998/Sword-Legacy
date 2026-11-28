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
};