#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "GameplayTagContainer.h"
#include "SL_ANS_CombatCameraShot.generated.h"

class ASL_PlayerCharacter;

// Live side combat shot: tracks the player↔enemy fight axis each tick. Set Action State Tag per use.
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

	virtual void NotifyTick(
		USkeletalMeshComponent* MeshComp,
		UAnimSequenceBase* Animation,
		float FrameDeltaTime,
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
	void ApplyLiveCombatCameraShot(ASL_PlayerCharacter* Player) const;

	// Required. Wire this Action State on CA_Player to a Fixed Combat camera rig.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera", meta = (Categories = "Player.ActionState"))
	FGameplayTag ActionStateTag;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera", meta = (ClampMin = "50"))
	float SideDistance = 320.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera")
	float CameraHeightOffset = 75.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera")
	float LookAtHeightOffset = 70.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera")
	bool bPreferRightSide = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera", meta = (ClampMin = "0"))
	float ForwardLookDistance = 250.f;

	// 0 = look at player, 1 = look at enemy. Higher keeps the strike nearer frame center
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera", meta = (ClampMin = "0", ClampMax = "1"))
	float LookAtEnemyBias = 0.6f;

	// Keep the camera orbiting the fight midpoint while the notify runs
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera")
	bool bUpdateEveryFrame = true;
};