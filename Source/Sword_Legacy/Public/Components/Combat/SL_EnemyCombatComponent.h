#pragma once

#include "CoreMinimal.h"
#include "Components/Combat/SL_PawnCombatComponent.h"
#include "SL_EnemyCombatComponent.generated.h"

UCLASS()
class SWORD_LEGACY_API USL_EnemyCombatComponent : public USL_PawnCombatComponent
{
	GENERATED_BODY()
	
public:
	// ~ Begin UActorComponent Interface
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	// ~ End UActorComponent Interface

	// ~ Begin USL_PawnCombatComponent Interface
	virtual void OnHitTargetActor(AActor* HitActor) override;
	virtual bool IsMeleeHitWindowActive() const override;
	// ~ End USL_PawnCombatComponent Interface

	void SetMeleeHitAssistTarget(AActor* Target);
	
protected:
	// ~ Begin USL_PawnCombatComponent Interface
	virtual void ToggleCurrentEquippedWeaponCollision(bool bShouldEnable) override;
	virtual void ToggleBodyCollisionBoxCollision(bool bShouldEnable, ESL_ToggleDamageType ToggleDamageType) override;
	// ~ End USL_PawnCombatComponent Interface

	UPROPERTY(EditDefaultsOnly, Category = "Combat|MeleeHit", meta = (ClampMin = "0", ClampMax = "90"))
	float MeleeHitAssistHalfAngle = 75.f;

	UPROPERTY(EditDefaultsOnly, Category = "Combat|MeleeHit", meta = (ClampMin = "0"))
	float MeleeHitAssistExtraRange = 40.f;
	
private:
	// Melee Trace
	void RefreshMeleeTraceTickState();
	void UpdateActiveMeleeTraces();
	void TrySpeculativeAssistHit();

	bool bLeftHandCollisionActive = false;
	bool bRightHandCollisionActive = false;
	bool bHasLastLeftHandTraceTransform = false;
	bool bHasLastRightHandTraceTransform = false;
	FTransform LastLeftHandTraceTransform = FTransform::Identity;
	FTransform LastRightHandTraceTransform = FTransform::Identity;
	TWeakObjectPtr<AActor> MeleeHitAssistTarget;
};