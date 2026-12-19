#pragma once

#include "CoreMinimal.h"
#include "Components/Combat/SL_PawnCombatComponent.h"
#include "SL_PlayerCombatComponent.generated.h"

class ASL_PlayerWeapon;

UCLASS()
class SWORD_LEGACY_API USL_PlayerCombatComponent : public USL_PawnCombatComponent
{
	GENERATED_BODY()

public:
	USL_PlayerCombatComponent();

	// ~ Begin UActorComponent Interface
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	// ~ End UActorComponent Interface

	// ~ Begin USL_PawnCombatComponent Interface
	virtual void OnHitTargetActor(AActor* HitActor) override;
	virtual void OnWeaponPulledFromTargetActor(AActor* InteractedActor) override;
	// ~ End USL_PawnCombatComponent Interface

	void SetMeleeHitAssistTarget(AActor* Target);
	TObjectPtr<AActor> GetMeleeHitAssistTarget() const;

	UFUNCTION(BlueprintCallable, Category = "Pawn|Combat")
	ASL_PlayerWeapon* GetPlayerCarriedWeaponByTag(FGameplayTag InWeaponTag) const;

	UFUNCTION(BlueprintCallable, Category = "Pawn|Combat")
	ASL_PlayerWeapon* GetPlayerCurrentEquippedWeapon() const;

	UFUNCTION(BlueprintCallable, Category = "Pawn|Combat")
	float GetPlayerCurrentEquippedWeaponDamageAtLevel(float InLevel) const;

protected:
	// ~ Begin USL_PawnCombatComponent Interface
	virtual void ToggleCurrentEquippedWeaponCollision(bool bShouldEnable) override;
	// ~ End USL_PawnCombatComponent Interface

	UPROPERTY(EditDefaultsOnly, Category = "Combat|MeleeHit", meta = (ClampMin = "0", ClampMax = "90"))
	float MeleeHitAssistHalfAngle = 70.f;

	UPROPERTY(EditDefaultsOnly, Category = "Combat|MeleeHit", meta = (ClampMin = "0"))
	float MeleeHitAssistExtraRange = 35.f;

private:
	void UpdateWeaponMeleeTraces();
	void TrySpeculativeAssistHit();

	bool bWeaponCollisionActive = false;
	bool bHasLastWeaponTraceTransform = false;
	FTransform LastWeaponTraceTransform = FTransform::Identity;

	TWeakObjectPtr<AActor> MeleeHitAssistTarget;
};