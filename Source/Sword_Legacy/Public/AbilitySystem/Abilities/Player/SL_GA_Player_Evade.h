#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/Abilities/SL_PlayerGameplayAbility.h"
#include "SL_GA_Player_Evade.generated.h"

struct FGameplayEventData;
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

	// Timing
	UPROPERTY(EditDefaultsOnly, Category = "Evade", meta = (ClampMin = "0.1"))
	float EvadePlayRate = 1.2f;

	// Scales the evade montage root motion. 1 keeps the authored distance.
	UPROPERTY(EditDefaultsOnly, Category = "Evade", meta = (ClampMin = "0.1", ClampMax = "1.5"))
	float EvadeDistanceScale = 1.f;

	// 0 keeps the player invincible until the evade ends.
	UPROPERTY(EditDefaultsOnly, Category = "Evade", meta = (ClampMin = "0.0"))
	float InvincibleDuration = 0.45f;

	// Silhouette
	UPROPERTY(EditDefaultsOnly, Category = "Evade|Silhouette")
	TObjectPtr<UMaterialInterface> SilhouetteMaterial;

	UPROPERTY(EditDefaultsOnly, Category = "Evade|Silhouette", meta = (ClampMin = "0.0"))
	float SilhouetteHoldDuration = 0.08f;

	UPROPERTY(EditDefaultsOnly, Category = "Evade|Silhouette", meta = (ClampMin = "0.0"))
	float SilhouetteCatchUpDuration = 0.2f;

	// Perfect Evade
	UPROPERTY(EditDefaultsOnly, Category = "Evade|Perfect Evade", meta = (ClampMin = "0.0"))
	float PerfectEvadeCheckRadius = 450.f;

	UPROPERTY(EditDefaultsOnly, Category = "Evade|Perfect Evade", meta = (ClampMin = "0.0"))
	float PerfectEvadeProjectileRadius = 280.f;

	UPROPERTY(EditDefaultsOnly, Category = "Evade|Perfect Evade", meta = (ClampMin = "0.01", ClampMax = "1.0"))
	float PerfectEvadeTimeDilation = 0.16f;

	// Real-time seconds. Slow motion does not stretch this timer.
	UPROPERTY(EditDefaultsOnly, Category = "Evade|Perfect Evade", meta = (ClampMin = "0.0"))
	float PerfectEvadeDilationDuration = 1.f;

	// 1 keeps the player moving at normal real-time speed while the world slows.
	UPROPERTY(EditDefaultsOnly, Category = "Evade|Perfect Evade", meta = (ClampMin = "0.1", ClampMax = "1.0"))
	float EvadePlayerTimeScale = 1.f;
	
private:
	// Montage
	UAnimMontage* SelectEvadeMontage();
	UAnimMontage* GetFallbackEvadeMontage() const;
	void ApplyEvadeDistanceScale();
	void RestoreEvadeDistanceScale();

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
	void StartPerfectEvadeCamera();
	void ClearPerfectEvadeCamera();
	float GetPerfectEvadeTimerRate(float RealTimeDuration) const;
	void SetPerfectEvadePlayerTimer(FTimerHandle& TimerHandle, FTimerDelegate TimerDelegate, float RealTimeDuration, bool bLoop);
	void ClearPerfectEvadePlayerTimer(FTimerHandle& TimerHandle);

	FTimerHandle InvincibleTimerHandle;
	FTimerHandle SlowMotionTimerHandle;
	bool bEvadeInvincibleActive = false;
	bool bEvadeDistanceScaled = false;
	bool bPerfectEvadeSlowMotionActive = false;
	bool bPerfectEvadeStarted = false;
	bool bPerfectEvadeCameraActive = false;
	bool bEvadeFinished = false;
	
	UFUNCTION()
	void OnMontageCompleted();

	UFUNCTION()
	void OnInvincibleWindowFinished();

	UFUNCTION()
	void OnSlowMotionFinished();

	UFUNCTION()
	void OnPerfectEvadeEventReceived(FGameplayEventData Payload);
};