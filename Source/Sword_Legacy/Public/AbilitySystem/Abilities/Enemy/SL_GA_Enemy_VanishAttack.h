#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/Abilities/Enemy/SL_GA_Enemy_MeleeAttack_Base.h"
#include "SL_GA_Enemy_VanishAttack.generated.h"

class USoundBase;

UCLASS()
class SWORD_LEGACY_API USL_GA_Enemy_VanishAttack : public USL_GA_Enemy_MeleeAttack_Base
{
	GENERATED_BODY()

public:
	USL_GA_Enemy_VanishAttack();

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

	virtual void EndAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		bool bReplicateEndAbility,
		bool bWasCancelled
	) override;
	// ~ End UGameplayAbility Interface

	UPROPERTY(EditDefaultsOnly, Category = "Vanish Attack", meta = (ClampMin = "0.0"))
	float AppearDistance = 180.f;

	UPROPERTY(EditDefaultsOnly, Category = "Vanish Attack")
	TObjectPtr<USoundBase> RevealSound;

	UPROPERTY(EditDefaultsOnly, Category = "Vanish Attack", meta = (ClampMin = "0.0"))
	float VanishCooldown = 4.5f;

private:
	bool PlaceAtStrikeRange(AActor* Target);

	UFUNCTION()
	void ClearVanishCooldown();

	FTimerHandle VanishCooldownTimer;
	bool bAppeared = false;
	bool bCooldownStarted = false;
};