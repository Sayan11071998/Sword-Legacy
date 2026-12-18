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

	UPROPERTY(EditDefaultsOnly, Category = "Combat|MotionWarp")
	FName AttackWarpTargetName = TEXT("AttackTarget");

	UPROPERTY(EditDefaultsOnly, Category = "Combat|MotionWarp", meta = (ClampMin = "0"))
	float AttackWarpDistance = 350.f;

	// Blade contact margin beyond capsule radii. Values above 80 are treated as legacy absolute stops and remapped
	UPROPERTY(EditDefaultsOnly, Category = "Combat|MotionWarp", meta = (ClampMin = "0"))
	float AttackStopDistance = 40.f;

	UPROPERTY(EditDefaultsOnly, Category = "Combat|MotionWarp", meta = (ClampMin = "0", ClampMax = "180"))
	float AttackWarpHalfAngle = 70.f;
	
	UFUNCTION(BlueprintCallable, Category = "Melee Attack")
	void HandleApplyDamage(FGameplayEventData Payload);

	void ListenForMeleeHit();

	UFUNCTION()
	void PlayMeleeAttackMontage();

	AActor* GetBlackboardAttackTarget() const;
	
private:
	// Motion Warp
	void RefreshMeleeMotionWarp();
	void ClearWarpModifiers() const;

	UFUNCTION()
	void OnMeleeAttackFinished();

	FTimerHandle MeleeWarpTimer;
	FVector LastWarpDirection = FVector::ZeroVector;
};