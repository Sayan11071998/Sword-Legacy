#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/Abilities/SL_PlayerGameplayAbility.h"
#include "SL_GA_Player_Roll.generated.h"

class UAnimMontage;

UCLASS()
class SWORD_LEGACY_API USL_GA_Player_Roll : public USL_PlayerGameplayAbility
{
	GENERATED_BODY()
	
public:
	USL_GA_Player_Roll();
	
protected:
	// ~ Begin UGameplayAbility Interface
	virtual void ActivateAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		const FGameplayEventData* TriggerEventData
	) override;
	// ~ End UGameplayAbility Interface
	
	UPROPERTY(EditDefaultsOnly, Category = "Roll")
	TObjectPtr<UAnimMontage> RollMontage;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Roll")
	TArray<TEnumAsByte<EObjectTypeQuery>> ObjectTypes;
	
	UPROPERTY(EditDefaultsOnly, Category = "Roll")
	FScalableFloat RollingDistanceScalableFloat;
	
	UPROPERTY(EditDefaultsOnly, Category = "Roll")
	float DelayDuration = 0.05f;
	
	UPROPERTY(EditDefaultsOnly, Category = "Roll")
	float TraceHeight;
	
	UPROPERTY(EditDefaultsOnly, Category = "Roll")
	FName RotationWarpTargetName;
	
	UPROPERTY(EditDefaultsOnly, Category = "Roll")
	FName LocationWarpTargetName;
	
private:
	void ComputeRollDirectionAndDistance();
	
	UFUNCTION()
	void OnDelayFinished();
	
	UFUNCTION()
	void OnMontageCompleted();
};