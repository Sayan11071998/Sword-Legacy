#pragma once

#include "Core/CameraDirector.h"
#include "GameplayTagContainer.h"
#include "SL_ActionStateCameraDirector.generated.h"

class UCameraRigAsset;
class UCameraRigTransition;

USTRUCT(BlueprintType)
struct FSL_CameraRigByActionState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Camera", meta = (Categories = "Player.ActionState"))
	FGameplayTag ActionState;

	UPROPERTY(EditAnywhere, Category = "Camera", meta = (UseSelfCameraRigPicker = true))
	TObjectPtr<UCameraRigAsset> CameraRig;
};

UCLASS(EditInlineNew, meta = (DisplayName = "SL Action State Camera Director"))
class SWORD_LEGACY_API USL_ActionStateCameraDirector : public UCameraDirector
{
	GENERATED_BODY()

public:
	USL_ActionStateCameraDirector(const FObjectInitializer& ObjectInitializer);

	void EnsureRigTransition();

protected:
	virtual FCameraDirectorEvaluatorPtr OnBuildEvaluator(FCameraDirectorEvaluatorBuilder& Builder) const override;
	virtual void OnBuildCameraDirector(UE::Cameras::FCameraBuildLog& BuildLog) override;
	virtual void OnGatherRigUsageInfo(FCameraDirectorRigUsageInfo& UsageInfo) const override;

public:
	UPROPERTY(EditAnywhere, Category = "Camera", meta = (UseSelfCameraRigPicker = true))
	TObjectPtr<UCameraRigAsset> DefaultCameraRig;

	UPROPERTY(EditAnywhere, Category = "Camera")
	TArray<FSL_CameraRigByActionState> ActionStateRigs;

	// Ashen/GASP pattern: Collision Push runs on the Global layer after the active main rig.
	UPROPERTY(EditAnywhere, Category = "Camera", meta = (UseSelfCameraRigPicker = true))
	TObjectPtr<UCameraRigAsset> GlobalCollisionCameraRig;

	UPROPERTY(EditAnywhere, Category = "Camera", meta = (ClampMin = "0"))
	float RigBlendTime = 0.4f;

private:
	UPROPERTY()
	TObjectPtr<UCameraRigTransition> RigTransition;

public:
	FORCEINLINE const UCameraRigTransition* GetRigTransition() const { return RigTransition; }
};