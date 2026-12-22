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

	// How far the evade travels. The animation no longer decides this distance.
	UPROPERTY(EditDefaultsOnly, Category = "Evade", meta = (ClampMin = "0.0"))
	float EvadeDistance = 300.f;

	// Silhouette
	UPROPERTY(EditDefaultsOnly, Category = "Evade|Silhouette")
	TObjectPtr<UMaterialInterface> SilhouetteMaterial;

	// How long the frozen shadow stays before it vanishes.
	UPROPERTY(EditDefaultsOnly, Category = "Evade|Silhouette", meta = (ClampMin = "0.0"))
	float SilhouetteDuration = 0.22f;
	
private:
	// Montage
	FVector GetEvadeDirection();
	UAnimMontage* SelectEvadeMontage();
	UAnimMontage* GetFallbackEvadeMontage() const;

	// Movement
	void StartEvadeMovement(UAnimMontage* EvadeMontage);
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
	void StartPerfectEvadeCamera();
	void ClearPerfectEvadeCamera();
	float GetPerfectEvadeTimerRate(float RealTimeDuration) const;
	void SetPerfectEvadePlayerTimer(FTimerHandle& TimerHandle, FTimerDelegate TimerDelegate, float RealTimeDuration, bool bLoop);
	void ClearPerfectEvadePlayerTimer(FTimerHandle& TimerHandle);

	FTimerHandle SlowMotionTimerHandle;
	bool bEvadeInvincibleActive = false;
	bool bAnimationRootMotionIgnored = false;
	bool bPerfectEvadeSlowMotionActive = false;
	bool bPerfectEvadeStarted = false;
	bool bPerfectEvadeCameraActive = false;
	bool bEvadeFinished = false;
	
	UFUNCTION()
	void OnMontageCompleted();

	UFUNCTION()
	void OnSlowMotionFinished();

	UFUNCTION()
	void OnPerfectEvadeEventReceived(FGameplayEventData Payload);
};