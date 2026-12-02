#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/Abilities/SL_PlayerGameplayAbility.h"
#include "Engine/EngineTypes.h"
#include "SL_GA_Player_RageHeavenlyStrike.generated.h"

class AActor;
class ASL_PlayerCharacter;
class UAnimMontage;
class UGameplayEffect;
class UNiagaraSystem;

UCLASS()
class SWORD_LEGACY_API USL_GA_Player_RageHeavenlyStrike : public USL_PlayerGameplayAbility
{
	GENERATED_BODY()

public:
	USL_GA_Player_RageHeavenlyStrike();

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

	UPROPERTY(EditDefaultsOnly, Category = "Rage Heavenly Strike")
	TObjectPtr<UAnimMontage> StrikeMontage;

	UPROPERTY(EditDefaultsOnly, Category = "Rage Heavenly Strike")
	TObjectPtr<UNiagaraSystem> LightningStrikeFX;

	UPROPERTY(EditDefaultsOnly, Category = "Rage Heavenly Strike", meta = (ClampMin = "0"))
	float SearchDistance = 900.f;

	UPROPERTY(EditDefaultsOnly, Category = "Rage Heavenly Strike", meta = (ClampMin = "0", ClampMax = "180"))
	float SwingHalfAngle = 80.f;

	UPROPERTY(EditDefaultsOnly, Category = "Rage Heavenly Strike", meta = (ClampMin = "0.03"))
	float FlashTime = 0.06f;

	UPROPERTY(EditDefaultsOnly, Category = "Rage Heavenly Strike", meta = (ClampMin = "0"))
	float StopDistance = 140.f;

	UPROPERTY(EditDefaultsOnly, Category = "Rage Heavenly Strike")
	TSubclassOf<UGameplayEffect> DamageEffectClass;

	UPROPERTY(EditDefaultsOnly, Category = "Rage Heavenly Strike")
	FGameplayTag WeaponHitSoundGameplayCueTag;

	UPROPERTY(EditDefaultsOnly, Category = "Rage Heavenly Strike")
	float RageDamageMultiplier = 2.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Rage Heavenly Strike", meta = (ClampMin = "1"))
	int32 RageComboCount = 3;

private:
	// Strike
	void BeginHeavenlyStrike();
	void PlaceFixedCombatCamera(TObjectPtr<ASL_PlayerCharacter> Player, const TArray<TObjectPtr<AActor>>& Targets);
	void BeginFlash();
	void TravelHeavenlyStrike();
	void FinishHeavenlyStrike();
	void RestoreStrikeBody();

	UFUNCTION()
	void OnStrikeMontageFinished();

	// Damage
	void ApplyStrikeDamage(AActor* Target);
	void PlayLightningStrike(AActor* Target);
	void ResolveLightAttackDamage();

	// Target
	void GatherStrikeTargets(TArray<TObjectPtr<AActor>>& OutTargets);
	TObjectPtr<AActor> FindLockedStrikeTarget() const;
	bool IsLivingEnemy(AActor* Enemy) const;

	FTimerHandle StrikeTravelTimer;

	TArray<TWeakObjectPtr<AActor>> StrikeTargets;

	FVector SwingStart = FVector::ZeroVector;
	FVector FlashStart = FVector::ZeroVector;
	FVector FlashEnd = FVector::ZeroVector;
	FVector SwingDirection = FVector::ForwardVector;

	float FlashElapsed = 0.f;
	float ActiveFlashTime = 0.06f;

	int32 FlashIndex = 0;

	bool bCurrentFlashDamaged = false;
	bool bFlashesFinished = false;
	bool bStrikeBodyAltered = false;
	bool bMontageEndHandled = false;

	ECollisionEnabled::Type SavedCapsuleCollision = ECollisionEnabled::QueryAndPhysics;

	TSubclassOf<UGameplayEffect> ResolvedDamageEffectClass;

	FGameplayTag ResolvedHitSoundCue;
};