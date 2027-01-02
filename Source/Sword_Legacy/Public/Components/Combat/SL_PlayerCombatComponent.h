#pragma once

#include "CoreMinimal.h"
#include "Components/Combat/SL_PawnCombatComponent.h"
#include "SL_PlayerCombatComponent.generated.h"

class ASL_PlayerWeapon;
class UNiagaraSystem;

UCLASS()
class SWORD_LEGACY_API USL_PlayerCombatComponent : public USL_PawnCombatComponent
{
	GENERATED_BODY()
	
public:
	// ~ Begin UActorComponent Interface
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	// ~ End UActorComponent Interface

	// ~ Begin USL_PawnCombatComponent Interface
	virtual void OnHitTargetActor(AActor* HitActor) override;
	virtual void OnWeaponPulledFromTargetActor(AActor* InteractedActor) override;
	// ~ End USL_PawnCombatComponent Interface

	void SetMeleeHitAssistTarget(AActor* Target);

	void SpawnHitBloodEffect(TObjectPtr<AActor> TargetActor);

	void SpawnReceivedHitBloodEffect(TObjectPtr<AActor> Attacker);
	
	UFUNCTION(BlueprintCallable, Category = "Pawn|Combat")
	ASL_PlayerWeapon* GetPlayerCarriedWeaponByTag(FGameplayTag InWeaponTag) const;
	
	UFUNCTION(BlueprintCallable, Category = "Pawn|Combat")
	ASL_PlayerWeapon* GetPlayerCurrentEquippedWeapon() const;
	
	UFUNCTION(BlueprintCallable, Category = "Pawn|Combat")
	float GetPlayerCurrentEquippedWeaponDamageAtLevel(float InLevel) const;

protected:
	UPROPERTY(EditDefaultsOnly, Category = "Combat|MeleeHit", meta = (ClampMin = "0", ClampMax = "90"))
	float MeleeHitAssistHalfAngle = 70.f;

	UPROPERTY(EditDefaultsOnly, Category = "Combat|MeleeHit", meta = (ClampMin = "0"))
	float MeleeHitAssistExtraRange = 35.f;

	// Blood
	UPROPERTY(EditDefaultsOnly, Category = "Combat|Blood")
	TObjectPtr<UNiagaraSystem> BloodHitFX;

	UPROPERTY(EditDefaultsOnly, Category = "Combat|Blood")
	TObjectPtr<UNiagaraSystem> BloodReceivedFX;

private:
	// Assist Hit
	void TrySpeculativeAssistHit();

	void SpawnBloodEffect(TObjectPtr<UNiagaraSystem> BloodFX, TObjectPtr<AActor> Victim, TObjectPtr<AActor> Attacker);

	TWeakObjectPtr<AActor> MeleeHitAssistTarget;

public:
	FORCEINLINE TObjectPtr<AActor> GetMeleeHitAssistTarget() const { return MeleeHitAssistTarget.Get(); }
};