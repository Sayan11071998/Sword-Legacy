#include "Cameras/SL_ActionStateCameraDirector.h"
#include "Build/CameraBuildLog.h"
#include "Characters/SL_PlayerCharacter.h"
#include "Core/CameraDirectorEvaluator.h"
#include "Core/CameraEvaluationContext.h"
#include "Core/CameraRigAsset.h"
#include "Core/CameraRigInstanceID.h"
#include "Core/CameraRigTransition.h"
#include "GameplayTags/SL_GameplayTags.h"
#include "Logging/TokenizedMessage.h"
#include "Nodes/Blends/OrbitBlendCameraNode.h"
#include "Nodes/Blends/SmoothBlendCameraNode.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(SL_ActionStateCameraDirector)

#define LOCTEXT_NAMESPACE "SL_ActionStateCameraDirector"

namespace UE::Cameras
{

static bool IsLocomotionCameraActionState(const FGameplayTag& ActionState)
{
	return ActionState == SL_GameplayTags::Player_ActionState_Idle
		|| ActionState == SL_GameplayTags::Player_ActionState_Moving
		|| ActionState == SL_GameplayTags::Player_ActionState_Sprinting;
}

static int32 GetCameraActionStatePriority(const FGameplayTag& ActionState)
{
	if (ActionState == SL_GameplayTags::Player_ActionState_BossPhaseIntro) return 100;

	if (ActionState == SL_GameplayTags::Player_ActionState_RageHeavenlyStrike
		|| ActionState == SL_GameplayTags::Player_ActionState_RageHeavyBlink)
	{
		return 90;
	}

	if (ActionState == SL_GameplayTags::Player_ActionState_SpecialDash
		|| ActionState == SL_GameplayTags::Player_ActionState_SpecialJump)
	{
		return 80;
	}

	if (ActionState == SL_GameplayTags::Player_ActionState_Dodging) return 70;

	if (ActionState == SL_GameplayTags::Player_ActionState_Parrying) return 60;

	if (ActionState == SL_GameplayTags::Player_ActionState_LockOn) return 50;

	if (ActionState == SL_GameplayTags::Player_ActionState_Attacking) return 40;

	if (IsLocomotionCameraActionState(ActionState)) return 10;

	return 20;
}

class FSL_ActionStateCameraDirectorEvaluator : public FCameraDirectorEvaluator
{
	UE_DECLARE_CAMERA_DIRECTOR_EVALUATOR(SWORD_LEGACY_API, FSL_ActionStateCameraDirectorEvaluator)

private:
	TObjectPtr<const UCameraRigAsset> ActiveRig;

protected:
	virtual void OnRun(const FCameraDirectorEvaluationParams& Params, FCameraDirectorEvaluationResult& OutResult) override
	{
		const USL_ActionStateCameraDirector* Director = GetCameraDirectorAs<USL_ActionStateCameraDirector>();

		if (!Director) return;

		const TSharedPtr<FCameraEvaluationContext> Context = GetEvaluationContext();

		UObject* Owner = Context ? Context->GetOwner() : nullptr;

		const UActorComponent* OwnerComponent = Cast<UActorComponent>(Owner);

		ASL_PlayerCharacter* Player = Cast<ASL_PlayerCharacter>(OwnerComponent ? OwnerComponent->GetOwner() : Owner);

		// Higher combat shots win over lock-on and locomotion, even if those rows are listed first.
		UCameraRigAsset* RigToRun = nullptr;
		int32 BestPriority = -1;

		if (Player)
		{
			for (const FSL_CameraRigByActionState& Entry : Director->ActionStateRigs)
			{
				if (!Entry.CameraRig || !Entry.ActionState.IsValid()) continue;

				if (!Player->GetCameraActionStates().HasTagExact(Entry.ActionState)) continue;

				const int32 Priority = GetCameraActionStatePriority(Entry.ActionState);

				if (Priority > BestPriority)
				{
					BestPriority = Priority;
					RigToRun = Entry.CameraRig;
				}
			}
		}

		if (!RigToRun)
		{
			RigToRun = Director->DefaultCameraRig.Get();
		}

		if (!RigToRun) return;

		UCameraRigAsset* DodgeRig = nullptr;
		for (const FSL_CameraRigByActionState& Entry : Director->ActionStateRigs)
		{
			if (Entry.ActionState == SL_GameplayTags::Player_ActionState_Dodging)
			{
				DodgeRig = Entry.CameraRig;
				break;
			}
		}

		// Perfect evade is a short beat, so the pull-back and return stay faster than other camera blends.
		const bool bDodgeCameraTransition = DodgeRig && (RigToRun == DodgeRig || ActiveRig == DodgeRig);
		const float BlendTime = bDodgeCameraTransition ? 0.1f : Director->RigBlendTime;

		USL_ActionStateCameraDirector* MutableDirector = const_cast<USL_ActionStateCameraDirector*>(Director);
		MutableDirector->EnsureRigTransition(BlendTime);

		FCameraRigActivationDeactivationRequest Request(Context, RigToRun);

		if (ActiveRig && ActiveRig != RigToRun)
		{
			// Freeze the rig we are leaving. The blink moves the player while this blend is still running.
			FCameraRigActivationDeactivationRequest DeactivateRequest(Context, ActiveRig);
			DeactivateRequest.RequestType = ECameraRigActivationDeactivationRequestType::Deactivate;
			OutResult.Requests.Add(DeactivateRequest);

			if (BlendTime > 0.f)
			{
				Request.TransitionOverride = Director->GetRigTransition();
			}
		}

		ActiveRig = RigToRun;
		OutResult.Requests.Add(Request);

		if (Director->GlobalCollisionCameraRig)
		{
			FCameraRigActivationDeactivationRequest GlobalRequest(Context, Director->GlobalCollisionCameraRig);
			GlobalRequest.Layer = ECameraRigLayer::Global;
			OutResult.Requests.Add(GlobalRequest);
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

void USL_ActionStateCameraDirector::EnsureRigTransition(float BlendTime)
{
	if (!RigTransition)
	{
		RigTransition = NewObject<UCameraRigTransition>(this);
	}

	UOrbitBlendCameraNode* OrbitBlend = Cast<UOrbitBlendCameraNode>(RigTransition->Blend);
	if (!OrbitBlend)
	{
		OrbitBlend = NewObject<UOrbitBlendCameraNode>(RigTransition);
		RigTransition->Blend = OrbitBlend;
	}

	USmoothBlendCameraNode* BlendNode = Cast<USmoothBlendCameraNode>(OrbitBlend->DrivingBlend);
	if (!BlendNode)
	{
		BlendNode = NewObject<USmoothBlendCameraNode>(OrbitBlend);
		BlendNode->SetCameraBlendType(ESmoothCameraBlendType::SmoothStep);
		OrbitBlend->SetDrivingBlend(BlendNode);
	}

	BlendNode->SetDefaultBlendTime(BlendTime);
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

	if (GlobalCollisionCameraRig)
	{
		UsageInfo.CameraRigs.Add(GlobalCollisionCameraRig);
	}
}

#undef LOCTEXT_NAMESPACE