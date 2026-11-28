#include "Cameras/SL_ActionStateCameraDirector.h"
#include "Build/CameraBuildLog.h"
#include "Characters/SL_PlayerCharacter.h"
#include "Core/CameraEvaluationContext.h"
#include "Core/CameraRigAsset.h"
#include "Logging/TokenizedMessage.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(SL_ActionStateCameraDirector)

#define LOCTEXT_NAMESPACE "SL_ActionStateCameraDirector"

namespace UE::Cameras
{

class FSL_ActionStateCameraDirectorEvaluator : public FCameraDirectorEvaluator
{
	UE_DECLARE_CAMERA_DIRECTOR_EVALUATOR(SWORD_LEGACY_API, FSL_ActionStateCameraDirectorEvaluator)

protected:
	virtual void OnRun(const FCameraDirectorEvaluationParams& Params, FCameraDirectorEvaluationResult& OutResult) override
	{
		const USL_ActionStateCameraDirector* Director = GetCameraDirectorAs<USL_ActionStateCameraDirector>();

		if (!Director) return;

		const TSharedPtr<FCameraEvaluationContext> Context = GetEvaluationContext();

		UObject* Owner = Context ? Context->GetOwner() : nullptr;

		const UActorComponent* OwnerComponent = Cast<UActorComponent>(Owner);

		ASL_PlayerCharacter* Player = Cast<ASL_PlayerCharacter>(OwnerComponent ? OwnerComponent->GetOwner() : Owner);

		UCameraRigAsset* RigToRun = Director->DefaultCameraRig;

		if (Player)
		{
			for (const FSL_CameraRigByActionState& Entry : Director->ActionStateRigs)
			{
				if (Entry.CameraRig && Entry.ActionState.IsValid() && Player->GetCameraActionStates().HasTagExact(Entry.ActionState))
				{
					RigToRun = Entry.CameraRig;
					break;
				}
			}
		}

		if (RigToRun)
		{
			OutResult.Add(Context, RigToRun);
		}
	}
};

UE_DEFINE_CAMERA_DIRECTOR_EVALUATOR(FSL_ActionStateCameraDirectorEvaluator)

}

USL_ActionStateCameraDirector::USL_ActionStateCameraDirector(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer) { }

FCameraDirectorEvaluatorPtr USL_ActionStateCameraDirector::OnBuildEvaluator(FCameraDirectorEvaluatorBuilder& Builder) const
{
	using namespace UE::Cameras;

	return Builder.BuildEvaluator<FSL_ActionStateCameraDirectorEvaluator>();
}

void USL_ActionStateCameraDirector::OnBuildCameraDirector(UE::Cameras::FCameraBuildLog& BuildLog)
{
	if (!DefaultCameraRig)
	{
		BuildLog.AddMessage(EMessageSeverity::Error, this, LOCTEXT("MissingDefaultRig", "No default camera rig is set."));
	}
}

void USL_ActionStateCameraDirector::OnGatherRigUsageInfo(FCameraDirectorRigUsageInfo& UsageInfo) const
{
	if (DefaultCameraRig)
	{
		UsageInfo.CameraRigs.Add(DefaultCameraRig);
	}

	for (const FSL_CameraRigByActionState& Entry : ActionStateRigs)
	{
		if (Entry.CameraRig)
		{
			UsageInfo.CameraRigs.Add(Entry.CameraRig);
		}
	}
}

#undef LOCTEXT_NAMESPACE