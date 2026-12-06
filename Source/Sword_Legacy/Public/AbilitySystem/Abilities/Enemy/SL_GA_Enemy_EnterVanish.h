#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/Abilities/SL_EnemyGameplayAbility.h"
#include "SL_GA_Enemy_EnterVanish.generated.h"

class UNiagaraSystem;
class USoundBase;

UCLASS()
class SWORD_LEGACY_API USL_GA_Enemy_EnterVanish : public USL_EnemyGameplayAbility
{
	GENERATED_BODY()

public:
	USL_GA_Enemy_EnterVanish();

protected:
	// ~ Begin UGameplayAbility Interface
	virtual bool CanActivateAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayTagContainer* SourceTags,
		const FGameplayTagContainer* TargetTags,
		FGameplayTagContainer* OptionalRelevantTags
	) const override;

	virtual void ActivateAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		const FGameplayEventData* TriggerEventData
	) override;
	// ~ End UGameplayAbility Interface

	UPROPERTY(EditDefaultsOnly, Category = "Vanish")
	TObjectPtr<UNiagaraSystem> VanishFX;

	UPROPERTY(EditDefaultsOnly, Category = "Vanish")
	TObjectPtr<USoundBase> VanishSound;

	UPROPERTY(EditDefaultsOnly, Category = "Vanish", meta = (ClampMin = "0.0"))
	float MinimumVanishTime = 2.5f;

private:
	UFUNCTION()
	void ClearVanishHold();

	FTimerHandle VanishHoldTimer;
};