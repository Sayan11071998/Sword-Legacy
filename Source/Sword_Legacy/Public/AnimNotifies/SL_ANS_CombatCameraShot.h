#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "GameplayTagContainer.h"
#include "SL_ANS_CombatCameraShot.generated.h"

// Side Fixed Combat shot for any montage. Set Action State Tag per use (SpecialDash, rage, etc.).
UCLASS(meta = (DisplayName = "SL ANS Combat Camera Shot"))
class SWORD_LEGACY_API USL_ANS_CombatCameraShot : public UAnimNotifyState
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
	// Required. Wire this Action State on CA_Player to a Fixed Combat camera rig.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera", meta = (Categories = "Player.ActionState"))
	FGameplayTag ActionStateTag;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera", meta = (ClampMin = "50"))
	float SideDistance = 380.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera")
	float CameraHeightOffset = 90.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera")
	float LookAtHeightOffset = 70.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera")
	bool bPreferRightSide = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera", meta = (ClampMin = "0"))
	float ForwardLookDistance = 250.f;
};