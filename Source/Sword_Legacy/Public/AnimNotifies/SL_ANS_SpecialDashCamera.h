#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "GameplayTagContainer.h"
#include "SL_ANS_SpecialDashCamera.generated.h"

UCLASS(meta = (DisplayName = "SL ANS Special Dash Camera"))
class SWORD_LEGACY_API USL_ANS_SpecialDashCamera : public UAnimNotifyState
{
	GENERATED_BODY()

public:
	// ~ Begin UAnimNotifyState Interface
	virtual void NotifyBegin(
		USkeletalMeshComponent* MeshComp,
		UAnimSequenceBase* Animation,
		float TotalDuration,
		const FAnimNotifyEventReference& EventReference
	) override;

	virtual void NotifyEnd(
		USkeletalMeshComponent* MeshComp,
		UAnimSequenceBase* Animation,
		const FAnimNotifyEventReference& EventReference
	) override;

	virtual FString GetNotifyName_Implementation() const override;
	// ~ End UAnimNotifyState Interface

protected:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera", meta = (Categories = "Player.ActionState"))
	FGameplayTag ActionStateTag;

	// Distance beside the fight line (player → look-at).
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera", meta = (ClampMin = "50"))
	float SideDistance = 380.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera")
	float CameraHeightOffset = 90.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera")
	float LookAtHeightOffset = 70.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera")
	bool bPreferRightSide = true;

	// How far ahead of the player to aim when no soft-lock target is found.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera", meta = (ClampMin = "0"))
	float ForwardLookDistance = 250.f;
};