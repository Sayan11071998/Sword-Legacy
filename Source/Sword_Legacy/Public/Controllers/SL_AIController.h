#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "SL_AIController.generated.h"

struct FAIStimulus;
class UAISenseConfig_Sight;

UCLASS()
class SWORD_LEGACY_API ASL_AIController : public AAIController
{
	GENERATED_BODY()
	
public:
	ASL_AIController(const FObjectInitializer& ObjectInitializer);
	
	// ~ Begin IGenericTeamAgentInterface Interface
	virtual ETeamAttitude::Type GetTeamAttitudeTowards(const AActor& Other) const override;
	// ~ End IGenericTeamAgentInterface Interface

	// Combat
	void StopCombat();
	void EnterCombat();
	void NotifyStartupAbilitiesReady();
	
protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	
	// ~ Begin AAIController Interface
	virtual void OnPossess(APawn* InPawn) override;
	// ~ End AAIController Interface
	
	UFUNCTION()
	virtual void OnEnemyPerceptionUpdated(AActor* Actor, FAIStimulus Stimulus);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	TObjectPtr<UAIPerceptionComponent> EnemyPerceptionComponent;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	TObjectPtr<UAISenseConfig_Sight> AISenseConfig_Sight;
	
	UPROPERTY(EditDefaultsOnly, Category = "AI")
	TObjectPtr<UBehaviorTree> BehaviorTreeToRun;

	// Sight
	UPROPERTY(EditDefaultsOnly, Category = "AI|Sight", meta = (ClampMin = "0.0"))
	float SightRadius = 5000.f;

	UPROPERTY(EditDefaultsOnly, Category = "AI|Sight", meta = (ClampMin = "0.0"))
	float LoseSightRadius = 0.f;

	UPROPERTY(EditDefaultsOnly, Category = "AI|Sight", meta = (ClampMin = "0.0", ClampMax = "360.0"))
	float PeripheralVisionAngleDegrees = 360.f;

	// Blackboard
	UPROPERTY(EditDefaultsOnly, Category = "AI|Blackboard")
	FName TargetActorBlackboardKey = FName(TEXT("TargetActor"));

	UPROPERTY(EditDefaultsOnly, Category = "AI|Blackboard")
	FName DefaultMaxWalkSpeedBlackboardKey = FName(TEXT("DefaultMaxWalkSpeed"));
	
private:
	// Combat
	void TryStartCombatLogic();
	void StartEncounterLogic();
	void StartPatrolLogic();
	void StartCombatLogic();
	void OnGameplayReady();
	void SetEnemyPerceptionEnabled(bool bEnabled);
	void SetCombatTargetToPlayer();
	void UnbindLoadingScreen();
	
	bool bCombatLogicStarted = false;
	bool bPatrolLogicStarted = false;
	bool bCombatRequested = false;
	bool bWaitingForLoadingScreen = false;
	bool bStartupAbilitiesReady = false;
	bool bWaitingForStartupAbilities = false;

	// Crowd
	UPROPERTY(EditDefaultsOnly, Category = "Detour Crowd Avoidance Config")
	bool bEnableDetourCrowdAvoidance = true;
	
	UPROPERTY(EditDefaultsOnly, Category = "Detour Crowd Avoidance Config", meta = (EditCondition = "bEnableDetourCrowdAvoidance", UIMin = "1", UIMax = "4"))
	int32 DetourCrowdAvoidanceQuality = 4;
	
	UPROPERTY(EditDefaultsOnly, Category = "Detour Crowd Avoidance Config", meta = (EditCondition = "bEnableDetourCrowdAvoidance"))
	float CollisionQueryRange = 600.f;
};