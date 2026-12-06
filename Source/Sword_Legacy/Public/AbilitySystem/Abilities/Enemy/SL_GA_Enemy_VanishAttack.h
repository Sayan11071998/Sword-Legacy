#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/Abilities/Enemy/SL_GA_Enemy_MeleeAttack_Base.h"
#include "Engine/EngineTypes.h"
#include "SL_GA_Enemy_VanishAttack.generated.h"

UCLASS()
class SWORD_LEGACY_API USL_GA_Enemy_VanishAttack : public USL_GA_Enemy_MeleeAttack_Base
{
	GENERATED_BODY()

public:
	USL_GA_Enemy_VanishAttack();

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

	UPROPERTY(EditDefaultsOnly, Category = "Vanish Attack", meta = (ClampMin = "0.0"))
	float TellTime = 0.2f;

	UPROPERTY(EditDefaultsOnly, Category = "Vanish Attack", meta = (ClampMin = "0.0"))
	float FadeTime = 0.12f;

	UPROPERTY(EditDefaultsOnly, Category = "Vanish Attack", meta = (ClampMin = "0.0"))
	float AppearDistance = 180.f;

	UPROPERTY(EditDefaultsOnly, Category = "Vanish Attack", meta = (ClampMin = "0.0"))
	float VanishCooldown = 8.f;

private:
	UFUNCTION()
	void BeginFade();

	void TickFade();
	void FinishVanishAndStrike();
	void HideBody();
	void RestoreBody();
	bool PlaceAtStrikeRange(AActor* Target);

	UFUNCTION()
	void ClearVanishCooldown();

	FTimerHandle FadeTimer;
	FTimerHandle VanishCooldownTimer;

	float FadeElapsed = 0.f;

	bool bBodyHidden = false;
	bool bCooldownStarted = false;

	ECollisionEnabled::Type SavedCapsuleCollision = ECollisionEnabled::QueryAndPhysics;
};