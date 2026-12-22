#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/Abilities/SL_PlayerGameplayAbility.h"
#include "SL_GA_Player_Rage.generated.h"

UCLASS()
class SWORD_LEGACY_API USL_GA_Player_Rage : public USL_PlayerGameplayAbility
{
	GENERATED_BODY()

public:
	USL_GA_Player_Rage();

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

	UPROPERTY(EditDefaultsOnly, Category = "Rage")
	TObjectPtr<UAnimMontage> RageActivationMontage;

	UPROPERTY(EditDefaultsOnly, Category = "Rage")
	TSubclassOf<UGameplayEffect> RageCostEffectClass;

	UPROPERTY(EditDefaultsOnly, Category = "Rage|Weapon")
	FName RageSocketName = TEXT("KatanaRageSocket");

	UPROPERTY(EditDefaultsOnly, Category = "Rage|Weapon")
	FName EquippedSocketName = TEXT("KatanaEquippedSocket");

private:
	// Weapon Socket
	bool AttachEquippedWeaponToSocket(FName SocketName);
	void RestoreEquippedWeaponSocket();

	// Activation
	UFUNCTION()
	void OnMontageFinished();

	UFUNCTION()
	void OnActivateRageEventReceived(FGameplayEventData Payload);

	UFUNCTION()
	void OnAttachWeaponEventReceived(FGameplayEventData Payload);
	
	UFUNCTION()
	void OnRageNoneTagAdded();

	FActiveGameplayEffectHandle AppliedRageCostEffectHandle;
	bool bWeaponAttachedToRageSocket = false;
};