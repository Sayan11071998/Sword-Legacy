#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/Abilities/SL_EnemyGameplayAbility.h"
#include "SL_GA_Enemy_PhaseIntro.generated.h"

class ASL_PlayerCharacter;
class UAnimMontage;

UCLASS()
class SWORD_LEGACY_API USL_GA_Enemy_PhaseIntro : public USL_EnemyGameplayAbility
{
	GENERATED_BODY()

public:
	USL_GA_Enemy_PhaseIntro();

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

	UPROPERTY(EditDefaultsOnly, Category = "Phase Intro")
	TObjectPtr<UAnimMontage> PhaseIntroMontage;

	// Added to the enemy actor location for the fixed-camera look-at.
	UPROPERTY(EditDefaultsOnly, Category = "Phase Intro", meta = (ClampMin = "0.0"))
	float CameraLookAtHeightOffset = 70.f;

private:
	UFUNCTION()
	void OnPhaseIntroMontageFinished();

	void BeginPresentation();
	void EndPresentation();
	ASL_PlayerCharacter* FindPlayerCharacter() const;
	void CancelPlayerCombatAbilities(ASL_PlayerCharacter* Player) const;

	TWeakObjectPtr<ASL_PlayerCharacter> LockedPlayer;
	bool bPresentationActive = false;
	bool bPhaseIntroFinished = false;
};