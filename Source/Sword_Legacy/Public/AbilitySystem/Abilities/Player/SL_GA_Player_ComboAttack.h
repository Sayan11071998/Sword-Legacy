#pragma once

#include "CoreMinimal.h"
#include "GameplayAbilitySpecHandle.h"
#include "AbilitySystem/Abilities/SL_PlayerGameplayAbility.h"
#include "SL_GA_Player_ComboAttack.generated.h"

class UAnimMontage;
class UAbilityTask_PlayMontageAndWait;
class UWorld;

UCLASS(Abstract)
class SWORD_LEGACY_API USL_GA_Player_ComboAttack : public USL_PlayerGameplayAbility
{
	GENERATED_BODY()

public:
	// Combo Window
	void ReceiveComboInput(FGameplayAbilitySpecHandle NextHandle);
	void OpenComboWindow(UAnimMontage* SourceMontage);
	void CloseComboWindow(UAnimMontage* SourceMontage);

protected:
	// ~ Begin UGameplayAbility Interface
	virtual void EndAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		bool bReplicateEndAbility,
		bool bWasCancelled
	) override;
	// ~ End UGameplayAbility Interface

	// Combo Count
	void PrepareComboAttack();
	void BindComboMontage(UAbilityTask_PlayMontageAndWait* MontageTask, UAnimMontage* Montage);

	int32 GetComboCount() const;
	void SetComboCount(int32 NewComboCount);
	void ResetComboCount();

	UPROPERTY(EditDefaultsOnly, Category = "Combat")
	float ComboResetTime = 0.3f;

private:
	// Combo Chain
	void RequestComboChain();
	void UnbindActiveMontageTask();
	void StartComboResetTimer(UWorld* World);
	void ClearComboResetTimer();

	UFUNCTION()
	void OnComboMontageCompleted();

	UPROPERTY()
	TObjectPtr<UAbilityTask_PlayMontageAndWait> ActiveMontageTask = nullptr;

	UPROPERTY()
	TObjectPtr<UAnimMontage> PlayingMontage = nullptr;

	FTimerHandle ComboCountResetTimerHandle;
	FGameplayAbilitySpecHandle BufferedComboHandle;

	bool bComboWindowOpen = false;
	bool bComboInputBuffered = false;
	bool bComboChainRequested = false;
	bool bMontageEndHandled = false;
};