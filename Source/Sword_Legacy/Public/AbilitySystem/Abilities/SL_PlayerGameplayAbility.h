#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/Abilities/SL_GameplayAbility.h"
#include "Engine/EngineTypes.h"
#include "RootMotionModifier.h"
#include "SL_PlayerGameplayAbility.generated.h"

class USL_PlayerUIComponent;
class USL_PlayerCombatComponent;
class ASL_PlayerController;
class ASL_PlayerCharacter;
class UMotionWarpingComponent;

UCLASS()
class SWORD_LEGACY_API USL_RootMotionModifier_MeleeSpacing : public URootMotionModifier
{
	GENERATED_BODY()

public:
	UPROPERTY()
	TWeakObjectPtr<USL_PlayerGameplayAbility> SourceAbility;

	// ~ Begin URootMotionModifier Interface
	virtual void Update(const FMotionWarpingUpdateContext& Context) override;
	virtual FTransform ProcessRootMotion(const FTransform& InRootMotion, float DeltaSeconds) override;
	// ~ End URootMotionModifier Interface
};

UCLASS()
class SWORD_LEGACY_API USL_PlayerGameplayAbility : public USL_GameplayAbility
{
	GENERATED_BODY()
	
public:
	// Actor Info
	UFUNCTION(BlueprintPure, Category = "Player|Ability")
	ASL_PlayerCharacter* GetPlayerCharacterFromActorInfo();
	
	UFUNCTION(BlueprintPure, Category = "Player|Ability")
	ASL_PlayerController* GetPlayerControllerFromActorInfo();
	
	UFUNCTION(BlueprintPure, Category = "Player|Ability")
	USL_PlayerCombatComponent* GetPlayerCombatComponentFromActorInfo();
	
	UFUNCTION(BlueprintPure, Category = "Player|Ability")
	USL_PlayerUIComponent* GetPlayerUIComponentFromActorInfo();
	
	// Damage And Cooldown
	UFUNCTION(BlueprintPure, Category = "Player|Ability")
	FGameplayEffectSpecHandle MakePlayerDamageEffectSpecHandle(
		TSubclassOf<UGameplayEffect> EffectClass,
		float InWeaponBaseDamage,
		FGameplayTag InCurrentAttackTypeTag,
		int32 InUsedComboCount	
	);
	
	UFUNCTION(BlueprintCallable, Category = "Player|Ability")
	bool GetAbilityRemainingCooldownByTag(FGameplayTag InCooldownTag, float& TotalCooldownTime, float& RemainingCooldownTime);

	// Incoming Attack
	void WarnEnemyOfIncomingAttack(AActor* Enemy);

	// Motion Warp
	AActor* GetMeleeSpacingTarget();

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

	void SetupMeleeMotionWarp(FName WarpTargetName, float WarpDistance, float StopDistance, float HalfAngle);

private:
	// Motion Warp
	void ApplyMeleeMotionWarp();
	void ClearMeleeMotionWarp();
	void ClearIncomingAttackWarnings();
	void MaintainMeleeSpacing();

	UFUNCTION()
	void OnMeleeMovementUpdated(float DeltaSeconds, FVector OldLocation, FVector OldVelocity);

	UFUNCTION()
	void OnMeleeWarpPreUpdate(UMotionWarpingComponent* MotionWarping);

	// Target Pick
	TObjectPtr<AActor> FindMeleeWarpTarget(const ASL_PlayerCharacter* Player, float WarpDistance, float HalfAngle) const;
	TObjectPtr<AActor> FindSoftLockTarget(const ASL_PlayerCharacter* Player, float WarpDistance, float HalfAngle) const;
	TObjectPtr<AActor> FindLockedWarpTarget() const;
	bool IsEnemyInMeleeWarpRange(const ASL_PlayerCharacter* Player, AActor* Enemy, float WarpDistance) const;

	TArray<TWeakObjectPtr<AActor>> WarnedEnemies;

	TWeakObjectPtr<USL_RootMotionModifier_MeleeSpacing> SpacingModifier;

	FTimerHandle MeleeWarpTimer;
	FName ActiveWarpTargetName = NAME_None;
	float ActiveWarpDistance = 0.f;
	float ActiveWarpStopDistance = 0.f;
	float ActiveWarpHalfAngle = 0.f;
	bool bHasSoftLock = false;
	TWeakObjectPtr<AActor> SoftLockTarget;

	TWeakObjectPtr<ASL_PlayerCharacter> CachedPlayerCharacter;
	TWeakObjectPtr<ASL_PlayerController> CachedPlayerController;

public:
	FORCEINLINE float GetActiveMeleeStopDistance() const { return ActiveWarpStopDistance; }
};