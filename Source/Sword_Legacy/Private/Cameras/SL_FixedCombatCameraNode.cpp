#include "Cameras/SL_FixedCombatCameraNode.h"
#include "Characters/SL_PlayerCharacter.h"
#include "Core/CameraEvaluationContext.h"
#include "Core/CameraNodeEvaluator.h"
#include "Core/CameraPose.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(SL_FixedCombatCameraNode)

namespace UE::Cameras
{

class FSL_FixedCombatCameraNodeEvaluator : public FCameraNodeEvaluator
{
	UE_DECLARE_CAMERA_NODE_EVALUATOR(SWORD_LEGACY_API, FSL_FixedCombatCameraNodeEvaluator)

protected:
	virtual void OnInitialize(const FCameraNodeEvaluatorInitializeParams& Params, FCameraNodeEvaluationResult& OutResult) override
	{
		SetNodeEvaluatorFlags(ECameraNodeEvaluatorFlags::None);
	}

	virtual void OnRun(const FCameraNodeEvaluationParams& Params, FCameraNodeEvaluationResult& OutResult) override
	{
		UObject* Owner = Params.EvaluationContext ? Params.EvaluationContext->GetOwner() : nullptr;

		const UActorComponent* OwnerComponent = Cast<UActorComponent>(Owner);
		const ASL_PlayerCharacter* Player = Cast<ASL_PlayerCharacter>(OwnerComponent ? OwnerComponent->GetOwner() : Owner);
		
		if (!Player || !Player->HasFixedCombatCamera()) return;

		const USL_FixedCombatCameraNode* FixedNode = GetCameraNodeAs<USL_FixedCombatCameraNode>();
		const FTransform& FixedTransform = Player->GetFixedCombatCameraTransform();
		const FQuat FixedRotation = FixedTransform.GetRotation();
		const FVector DefaultFramingOffset(-280.f, 40.f, 90.f);
		const FVector FramingOffset = FixedNode->LocationOffset.IsNearlyZero() ? DefaultFramingOffset : FixedNode->LocationOffset;
		const FVector OffsetLocation = FixedTransform.GetLocation() + FixedRotation.RotateVector(FramingOffset);

		FQuat OffsetRotation = FixedRotation * FixedNode->RotationOffset.Quaternion();

		if (Player->HasFixedCombatCameraLookAt())
		{
			const FVector LookDirection = Player->GetFixedCombatCameraLookAt() - OffsetLocation;

			if (!LookDirection.IsNearlyZero())
			{
				OffsetRotation = FQuat(LookDirection.Rotation()) * FixedNode->RotationOffset.Quaternion();
			}
		}

		FTransform3d CameraTransform = OutResult.CameraPose.GetTransform();
		CameraTransform.SetLocation(FVector3d(OffsetLocation));
		CameraTransform.SetRotation(FQuat4d(OffsetRotation));
		
		OutResult.CameraPose.SetTransform(CameraTransform);
	}
};

UE_DEFINE_CAMERA_NODE_EVALUATOR(FSL_FixedCombatCameraNodeEvaluator)

}

FCameraNodeEvaluatorPtr USL_FixedCombatCameraNode::OnBuildEvaluator(FCameraNodeEvaluatorBuilder& Builder) const
{
	using namespace UE::Cameras;

	return Builder.BuildEvaluator<FSL_FixedCombatCameraNodeEvaluator>();
}