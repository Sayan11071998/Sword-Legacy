#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/Abilities/SL_EnemyGameplayAbility.h"
#include "SL_GA_Enemy_MeleeAttack_Base.generated.h"

UCLASS()
class SWORD_LEGACY_API USL_GA_Enemy_MeleeAttack_Base : public USL_EnemyGameplayAbility
{
	GENERATED_BODY()
	
public:
	USL_GA_Enemy_MeleeAttack_Base();

	// Motion Warp
	void SetupMeleeMotionWarp(AActor* Target);
	
protected:
	// ~ Begin UGameplayAbility Interface
	virtual void ActivateAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		const FGameplayEventData* TriggerEventData	
	) override;

	virtual void EndAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		bool bReplicateEndAbility,
		bool bWasCancelled
	) override;
	// ~ End UGameplayAbility Interface

	void ListenForMeleeHit();
	AActor* GetBlackboardAttackTarget() const;

	UFUNCTION(BlueprintCallable, Category = "Melee Attack")
	void HandleApplyDamage(FGameplayEventData Payload);

	UFUNCTION()
	void PlayMeleeAttackMontage();
	
	UPROPERTY(EditDefaultsOnly, Category = "Melee Attack")
	TObjectPtr<UAnimMontage> MontageToPlay;
	
	UPROPERTY(EditDefaultsOnly, Category = "Melee Attack")
	TSubclassOf<UGameplayEffect> DamageEffectClass;
	
	UPROPERTY(EditDefaultsOnly, Category = "Melee Attack")
	FScalableFloat InDamageScalableFloat;
	
	UPROPERTY(EditDefaultsOnly, Category = "Melee Attack")
	FGameplayTag WeaponHitSoundGameplayCueTag;
	
	UPROPERTY(EditDefaultsOnly, Category = "Melee Attack")
	float UnblockableAttackWarningSpawnOffset;
	
	UPROPERTY(EditDefaultsOnly, Category = "Melee Attack")
	float UnblockableWarningDelay = 0.2f;

	// Motion Warp
	UPROPERTY(EditDefaultsOnly, Category = "Combat|MotionWarp")
	FName AttackWarpTargetName = TEXT("AttackTarget");

	UPROPERTY(EditDefaultsOnly, Category = "Combat|MotionWarp", meta = (ClampMin = "0"))
	float AttackWarpDistance = 350.f;

	// Contact margin beyond capsule radii. Values above 80 remap to 40.
	UPROPERTY(EditDefaultsOnly, Category = "Combat|MotionWarp", meta = (ClampMin = "0"))
	float AttackStopDistance = 40.f;

	UPROPERTY(EditDefaultsOnly, Category = "Combat|MotionWarp", meta = (ClampMin = "0", ClampMax = "180"))
	float AttackWarpHalfAngle = 70.f;
	
private:
	// Motion Warp
	void RefreshMeleeMotionWarp();
	void ClearWarpModifiers() const;
	float ComputeMeleeStopDistance(const AActor* Enemy, const AActor* Target) const;

	FTimerHandle MeleeWarpTimer;
	FVector LastWarpDirection = FVector::ZeroVector;

	UFUNCTION()
	void OnMeleeAttackFinished();
};