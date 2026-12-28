#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/Abilities/SL_EnemyGameplayAbility.h"
#include "Navigation/PathFollowingComponent.h"
#include "SL_GA_Enemy_Patrol.generated.h"

class AAIController;
class ASL_EnemyPatrolRoute;

UCLASS()
class SWORD_LEGACY_API USL_GA_Enemy_Patrol : public USL_EnemyGameplayAbility
{
	GENERATED_BODY()

public:
	USL_GA_Enemy_Patrol();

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

private:
	// Path
	void MoveToCurrentPoint();
	void AdvancePatrolPoint();
	void FinishPointWait();

	int32 PatrolPointIndex = 0;
	int32 PatrolDirection = 1;
	float SavedWalkSpeed = 0.f;
	bool bWaitingAtPoint = false;

	FTimerHandle PointWaitTimer;

	TWeakObjectPtr<ASL_EnemyPatrolRoute> PatrolRoute;
	TWeakObjectPtr<AAIController> PatrolController;

	UFUNCTION()
	void OnPatrolMoveCompleted(FAIRequestID RequestID, EPathFollowingResult::Type Result);

	// Patrol
	UPROPERTY(EditDefaultsOnly, Category = "Patrol", meta = (ClampMin = "0.0"))
	float PatrolWalkSpeed = 160.f;

	UPROPERTY(EditDefaultsOnly, Category = "Patrol", meta = (ClampMin = "0.0"))
	float AcceptanceRadius = 80.f;

	UPROPERTY(EditDefaultsOnly, Category = "Patrol", meta = (ClampMin = "0.0", Units = "s"))
	float RetryMoveDelaySeconds = 0.6f;
};