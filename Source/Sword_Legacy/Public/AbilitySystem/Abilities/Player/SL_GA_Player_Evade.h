#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/Abilities/SL_PlayerGameplayAbility.h"
#include "SL_GA_Player_Evade.generated.h"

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
	
private:
	// Montage
	UAnimMontage* SelectEvadeMontage();
	UAnimMontage* GetFallbackEvadeMontage() const;

	// Invincibility
	void StartEvadeInvincibility();
	void ClearEvadeInvincibility();

	// Silhouette
	void SpawnEvadeSilhouette();

	FTimerHandle InvincibleTimerHandle;
	bool bEvadeInvincibleActive = false;
	bool bEvadeFinished = false;
	
	UFUNCTION()
	void OnMontageCompleted();

	UFUNCTION()
	void OnInvincibleWindowFinished();
};