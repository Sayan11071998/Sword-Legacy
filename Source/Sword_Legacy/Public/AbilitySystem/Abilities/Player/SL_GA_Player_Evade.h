#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/Abilities/SL_PlayerGameplayAbility.h"
#include "SL_GA_Player_Evade.generated.h"

struct FGameplayEventData;
class ASL_EvadeSilhouette;
class UAnimMontage;
class UMaterialInterface;

UCLASS()
class SWORD_LEGACY_API USL_GA_Player_Evade : public USL_PlayerGameplayAbility
{
	GENERATED_BODY()
	
public:
	USL_GA_Player_Evade();
	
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

	// Direction Montages
	UPROPERTY(EditDefaultsOnly, Category = "Evade")
	TObjectPtr<UAnimMontage> EvadeForwardMontage;

	UPROPERTY(EditDefaultsOnly, Category = "Evade")
	TObjectPtr<UAnimMontage> EvadeForwardRightMontage;

	UPROPERTY(EditDefaultsOnly, Category = "Evade")
	TObjectPtr<UAnimMontage> EvadeRightMontage;

	UPROPERTY(EditDefaultsOnly, Category = "Evade")
	TObjectPtr<UAnimMontage> EvadeBackRightMontage;

	UPROPERTY(EditDefaultsOnly, Category = "Evade")
	TObjectPtr<UAnimMontage> EvadeBackMontage;

	UPROPERTY(EditDefaultsOnly, Category = "Evade")
	TObjectPtr<UAnimMontage> EvadeBackLeftMontage;

	UPROPERTY(EditDefaultsOnly, Category = "Evade")
	TObjectPtr<UAnimMontage> EvadeLeftMontage;

	UPROPERTY(EditDefaultsOnly, Category = "Evade")
	TObjectPtr<UAnimMontage> EvadeForwardLeftMontage;

	// Used only when the matching direction montage is empty.
	UPROPERTY(EditDefaultsOnly, Category = "Evade")
	TObjectPtr<UAnimMontage> FallbackEvadeMontage;

	// How far the evade travels. The animation no longer decides this distance.
	UPROPERTY(EditDefaultsOnly, Category = "Evade", meta = (ClampMin = "0.0"))
	float EvadeDistance = 300.f;

	UPROPERTY(EditDefaultsOnly, Category = "Evade", meta = (ClampMin = "0.1"))
	float EvadePlayRate = 1.2f;

	// Perfect Evade
	UPROPERTY(EditDefaultsOnly, Category = "Evade|Perfect Evade", meta = (ClampMin = "0.0"))
	float PerfectEvadeMeleeRange = 260.f;

	UPROPERTY(EditDefaultsOnly, Category = "Evade|Perfect Evade", meta = (ClampMin = "0.0"))
	float PerfectEvadeProjectileRadius = 220.f;

	UPROPERTY(EditDefaultsOnly, Category = "Evade|Perfect Evade", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float PerfectEvadeProjectileFacingDot = 0.2f;

	UPROPERTY(EditDefaultsOnly, Category = "Evade|Perfect Evade", meta = (ClampMin = "0.01", ClampMax = "1.0"))
	float PerfectEvadeSlowMotionScale = 0.4f;

	UPROPERTY(EditDefaultsOnly, Category = "Evade|Perfect Evade", meta = (ClampMin = "0.0", Units = "s"))
	float PerfectEvadeSlowMotionTime = 0.16f;

	UPROPERTY(EditDefaultsOnly, Category = "Evade|Perfect Evade", meta = (ClampMin = "0.01"))
	float PerfectEvadePlayerTimeScale = 1.f;

	// Silhouette
	UPROPERTY(EditDefaultsOnly, Category = "Evade|Silhouette")
	TSubclassOf<ASL_EvadeSilhouette> SilhouetteClass;

	UPROPERTY(EditDefaultsOnly, Category = "Evade|Silhouette")
	TObjectPtr<UMaterialInterface> SilhouetteMaterial;

	// How long the frozen shadow stays before it vanishes.
	UPROPERTY(EditDefaultsOnly, Category = "Evade|Silhouette", meta = (ClampMin = "0.0"))
	float SilhouetteDuration = 0.22f;
	
private:
	// Montage
	FVector GetEvadeDirection();
	TObjectPtr<UAnimMontage> SelectEvadeMontage();
	TObjectPtr<UAnimMontage> GetFallbackEvadeMontage() const;

	// Movement
	void StartEvadeMovement(TObjectPtr<UAnimMontage> EvadeMontage);
	void IgnoreAnimationRootMotion();
	void RestoreAnimationRootMotion();

	// Invincibility
	void StartEvadeInvincibility();
	void ClearEvadeInvincibility();

	// Silhouette
	void SpawnEvadeSilhouette();

	// Perfect Evade
	void ListenForPerfectEvade();
	bool HasPerfectEvadeOpening();
	bool HasNearbyMeleeHitWindow();
	bool HasIncomingProjectile();
	void StartPerfectEvade();
	void StartPerfectEvadeSlowMotion();
	void RestorePerfectEvadeSlowMotion();
	float GetPerfectEvadeTimerRate(float RealTimeDuration) const;
	void SetPerfectEvadePlayerTimer(FTimerHandle& TimerHandle, FTimerDelegate TimerDelegate, float RealTimeDuration, bool bLoop);
	void ClearPerfectEvadePlayerTimer(FTimerHandle& TimerHandle);

	FTimerHandle SlowMotionTimerHandle;
	bool bEvadeInvincibleActive = false;
	bool bAnimationRootMotionIgnored = false;
	bool bPerfectEvadeSlowMotionActive = false;
	bool bPerfectEvadeStarted = false;
	bool bEvadeFinished = false;
	
	UFUNCTION()
	void OnMontageCompleted();

	UFUNCTION()
	void OnSlowMotionFinished();

	UFUNCTION()
	void OnPerfectEvadeEventReceived(FGameplayEventData Payload);
};