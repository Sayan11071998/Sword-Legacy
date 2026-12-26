#include "AbilitySystem/Abilities/Enemy/SL_GA_Enemy_Patrol.h"
#include "AI/SL_EnemyPatrolRoute.h"
#include "AIController.h"
#include "Characters/SL_EnemyCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameplayTags/SL_GameplayTags.h"
#include "TimerManager.h"

USL_GA_Enemy_Patrol::USL_GA_Enemy_Patrol()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;

	AbilityTags.AddTag(SL_GameplayTags::Enemy_Ability_Patrol);
	ActivationOwnedTags.AddTag(SL_GameplayTags::Enemy_Status_Patrolling);
	ActivationBlockedTags.AddTag(SL_GameplayTags::Shared_Status_Death);
}

void USL_GA_Enemy_Patrol::ActivateAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	ASL_EnemyCharacter* EnemyCharacter = GetEnemyCharacterFromActorInfo();
	PatrolRoute = EnemyCharacter ? EnemyCharacter->GetPatrolRoute() : nullptr;
	PatrolController = EnemyCharacter ? Cast<AAIController>(EnemyCharacter->GetController()) : nullptr;

	if (!PatrolRoute.IsValid() || !PatrolRoute->HasPatrolPath() || !PatrolController.IsValid())
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	if (UCharacterMovementComponent* Movement = EnemyCharacter->GetCharacterMovement())
	{
		SavedWalkSpeed = Movement->MaxWalkSpeed;
		Movement->MaxWalkSpeed = PatrolWalkSpeed;
	}

	PatrolPointIndex = 0;
	PatrolDirection = 1;
	bWaitingAtPoint = false;

	PatrolController->ReceiveMoveCompleted.AddUniqueDynamic(this, &USL_GA_Enemy_Patrol::OnPatrolMoveCompleted);
	MoveToCurrentPoint();
}

void USL_GA_Enemy_Patrol::EndAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	bool bReplicateEndAbility,
	bool bWasCancelled)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(PointWaitTimer);
	}

	if (PatrolController.IsValid())
	{
		PatrolController->ReceiveMoveCompleted.RemoveDynamic(this, &USL_GA_Enemy_Patrol::OnPatrolMoveCompleted);
		PatrolController->StopMovement();
	}

	if (ASL_EnemyCharacter* EnemyCharacter = GetEnemyCharacterFromActorInfo())
	{
		if (UCharacterMovementComponent* Movement = EnemyCharacter->GetCharacterMovement())
		{
			if (SavedWalkSpeed > 0.f)
			{
				Movement->MaxWalkSpeed = SavedWalkSpeed;
			}
		}
	}

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void USL_GA_Enemy_Patrol::MoveToCurrentPoint()
{
	if (!PatrolRoute.IsValid() || !PatrolController.IsValid()) return;

	const TArray<FVector> PatrolPoints = PatrolRoute->GetPatrolPoints();

	if (!PatrolPoints.IsValidIndex(PatrolPointIndex))
	{
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
		return;
	}

	bWaitingAtPoint = false;
	PatrolController->MoveToLocation(PatrolPoints[PatrolPointIndex], AcceptanceRadius);
}

void USL_GA_Enemy_Patrol::OnPatrolMoveCompleted(FAIRequestID RequestID, EPathFollowingResult::Type Result)
{
	if (!IsActive() || bWaitingAtPoint) return;

	if (Result != EPathFollowingResult::Success)
	{
		// A blocked step should not freeze the patrol. Wait, then try the same point again.
		bWaitingAtPoint = true;

		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().SetTimer(PointWaitTimer, this, &USL_GA_Enemy_Patrol::MoveToCurrentPoint, RetryMoveDelaySeconds, false);
		}

		return;
	}

	const float WaitSeconds = PatrolRoute.IsValid() ? PatrolRoute->GetWaitAtPointSeconds() : 0.f;

	if (WaitSeconds <= 0.f)
	{
		AdvancePatrolPoint();
		return;
	}

	bWaitingAtPoint = true;

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(PointWaitTimer, this, &USL_GA_Enemy_Patrol::FinishPointWait, WaitSeconds, false);
	}
}

void USL_GA_Enemy_Patrol::FinishPointWait()
{
	if (!IsActive()) return;

	AdvancePatrolPoint();
}

void USL_GA_Enemy_Patrol::AdvancePatrolPoint()
{
	if (!PatrolRoute.IsValid()) return;

	const int32 PointCount = PatrolRoute->GetPatrolPoints().Num();

	if (PointCount < 2)
	{
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
		return;
	}

	if (PatrolRoute->ShouldLoopPath())
	{
		PatrolPointIndex = (PatrolPointIndex + 1) % PointCount;
	}
	else
	{
		// Walk the path, then turn around and walk it back.
		PatrolPointIndex += PatrolDirection;
		if (PatrolPointIndex >= PointCount)
		{
			PatrolDirection = -1;
			PatrolPointIndex = PointCount - 2;
		}
		else if (PatrolPointIndex < 0)
		{
			PatrolDirection = 1;
			PatrolPointIndex = 1;
		}
	}

	MoveToCurrentPoint();
}