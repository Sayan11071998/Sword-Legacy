#include "Controllers/SL_AIController.h"
#include "Level/SL_BossArena.h"
#include "AbilitySystem/SL_AbilitySystemComponent.h"
#include "AI/SL_EnemyPatrolRoute.h"
#include "Characters/SL_EnemyCharacter.h"
#include "GameplayTags/SL_GameplayTags.h"
#include "Navigation/CrowdFollowingComponent.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AISense_Sight.h"
#include "Perception/AISenseConfig_Sight.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Animation/AnimInstance.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BrainComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/GameInstance.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Subsystems/SL_LoadingScreenSubsystem.h"

ASL_AIController::ASL_AIController(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer.SetDefaultSubobjectClass<UCrowdFollowingComponent>("PathFollowingComponent"))
{
	AISenseConfig_Sight = CreateDefaultSubobject<UAISenseConfig_Sight>(TEXT("EnemyAISenseConfig_Sight"));
	AISenseConfig_Sight->DetectionByAffiliation.bDetectEnemies = true;
	AISenseConfig_Sight->DetectionByAffiliation.bDetectFriendlies = false;
	AISenseConfig_Sight->DetectionByAffiliation.bDetectNeutrals = false;
	AISenseConfig_Sight->SightRadius = SightRadius;
	AISenseConfig_Sight->LoseSightRadius = LoseSightRadius;
	AISenseConfig_Sight->PeripheralVisionAngleDegrees = PeripheralVisionAngleDegrees;
	
	EnemyPerceptionComponent = CreateDefaultSubobject<UAIPerceptionComponent>(TEXT("EnemyPerceptionComponent"));
	EnemyPerceptionComponent->ConfigureSense(*AISenseConfig_Sight);
	EnemyPerceptionComponent->SetDominantSense(UAISenseConfig_Sight::StaticClass());
	EnemyPerceptionComponent->OnTargetPerceptionUpdated.AddUniqueDynamic(this, &ASL_AIController::OnEnemyPerceptionUpdated);
	
	SetGenericTeamId(FGenericTeamId(1));
}

void ASL_AIController::BeginPlay()
{
	Super::BeginPlay();

	if (AISenseConfig_Sight && EnemyPerceptionComponent)
	{
		AISenseConfig_Sight->SightRadius = SightRadius;
		AISenseConfig_Sight->LoseSightRadius = LoseSightRadius;
		AISenseConfig_Sight->PeripheralVisionAngleDegrees = PeripheralVisionAngleDegrees;
		EnemyPerceptionComponent->ConfigureSense(*AISenseConfig_Sight);
	}
	
	if (UCrowdFollowingComponent* CrowdComp = Cast<UCrowdFollowingComponent>(GetPathFollowingComponent()))
	{
		CrowdComp->SetCrowdSimulationState(bEnableDetourCrowdAvoidance ? ECrowdSimulationState::Enabled : ECrowdSimulationState::Disabled);

		switch (DetourCrowdAvoidanceQuality)
		{
		case 1:
			CrowdComp->SetCrowdAvoidanceQuality(ECrowdAvoidanceQuality::Low);
			break;
			
		case 2:
			CrowdComp->SetCrowdAvoidanceQuality(ECrowdAvoidanceQuality::Medium);
			break;
			
		case 3:
			CrowdComp->SetCrowdAvoidanceQuality(ECrowdAvoidanceQuality::Good);
			break;
			
		case 4:
			CrowdComp->SetCrowdAvoidanceQuality(ECrowdAvoidanceQuality::High);
			break;
			
		default:
			break;
		}
		
		CrowdComp->SetAvoidanceGroup(1);
		CrowdComp->SetGroupsToAvoid(1);
		CrowdComp->SetCrowdCollisionQueryRange(CollisionQueryRange);
	}
}

void ASL_AIController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UnbindLoadingScreen();
	Super::EndPlay(EndPlayReason);
}

ETeamAttitude::Type ASL_AIController::GetTeamAttitudeTowards(const AActor& Other) const
{
	const APawn* PawnToCheck = Cast<const APawn>(&Other);
	if (!PawnToCheck) return ETeamAttitude::Neutral;
	
	const IGenericTeamAgentInterface* OtherTeamAgent = Cast<const IGenericTeamAgentInterface>(PawnToCheck->GetController());
	
	if (OtherTeamAgent && OtherTeamAgent->GetGenericTeamId()< GetGenericTeamId())
	{
		return ETeamAttitude::Hostile;
	}
	
	return ETeamAttitude::Friendly;
}

void ASL_AIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	SetEnemyPerceptionEnabled(false);
	TryStartCombatLogic();
}

void ASL_AIController::OnEnemyPerceptionUpdated(AActor* Actor, FAIStimulus Stimulus)
{
	if (!bCombatLogicStarted) return;

	if (UBlackboardComponent* BlackboardComponent = GetBlackboardComponent())
	{
		if (Stimulus.WasSuccessfullySensed() && Actor)
		{
			BlackboardComponent->SetValueAsObject(TargetActorBlackboardKey, Actor);
		}
	}
}

void ASL_AIController::TryStartCombatLogic()
{
	UWorld* World = GetWorld();
	UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	USL_LoadingScreenSubsystem* LoadingScreen = GameInstance ? GameInstance->GetSubsystem<USL_LoadingScreenSubsystem>() : nullptr;

	if (LoadingScreen && !LoadingScreen->IsGameplayReady())
	{
		SetEnemyPerceptionEnabled(false);

		if (!bWaitingForLoadingScreen)
		{
			bWaitingForLoadingScreen = true;
			LoadingScreen->OnGameplayReady.AddUObject(this, &ASL_AIController::OnGameplayReady);
		}
		
		return;
	}

	StartEncounterLogic();
}

void ASL_AIController::OnGameplayReady()
{
	UnbindLoadingScreen();

	if (bCombatRequested)
	{
		EnterCombat();
		return;
	}

	StartEncounterLogic();
}

void ASL_AIController::StartEncounterLogic()
{
	if (bCombatLogicStarted || bPatrolLogicStarted) return;

	const ASL_BossArena* BossArena = ASL_BossArena::FindArenaForBoss(GetPawn());

	if (BossArena && !BossArena->IsEncounterStarted())
	{
		SetEnemyPerceptionEnabled(false);
		return;
	}

	const ASL_EnemyCharacter* EnemyCharacter = Cast<ASL_EnemyCharacter>(GetPawn());
	const ASL_EnemyPatrolRoute* PatrolRoute = EnemyCharacter ? EnemyCharacter->GetPatrolRoute() : nullptr;

	// A route keeps the enemy on patrol until the player enters that route's region.
	if (PatrolRoute && PatrolRoute->HasPatrolPath() && !PatrolRoute->IsPlayerInsideRegion())
	{
		StartPatrolLogic();
		return;
	}

	StartCombatLogic();

	if (PatrolRoute)
	{
		SetCombatTargetToPlayer();
	}
}

void ASL_AIController::StartPatrolLogic()
{
	if (bCombatLogicStarted || bPatrolLogicStarted) return;

	// The patrol ability is granted by the Enemy DA, which finishes loading after possess.
	if (!bStartupAbilitiesReady)
	{
		bWaitingForStartupAbilities = true;
		return;
	}

	ASL_EnemyCharacter* EnemyCharacter = Cast<ASL_EnemyCharacter>(GetPawn());
	USL_AbilitySystemComponent* AbilitySystem = EnemyCharacter ? EnemyCharacter->GetCharacterAbilitySystemComponent() : nullptr;
	
	if (!AbilitySystem) return;

	if (!AbilitySystem->TryActivateAbilityByTag(SL_GameplayTags::Enemy_Ability_Patrol))
	{
		return;
	}

	SetEnemyPerceptionEnabled(false);
	bPatrolLogicStarted = true;
}

void ASL_AIController::NotifyStartupAbilitiesReady()
{
	bStartupAbilitiesReady = true;

	if (!bWaitingForStartupAbilities) return;

	bWaitingForStartupAbilities = false;

	const UGameInstance* GameInstance = GetGameInstance();
	const USL_LoadingScreenSubsystem* LoadingScreen = GameInstance ? GameInstance->GetSubsystem<USL_LoadingScreenSubsystem>() : nullptr;

	if (LoadingScreen && !LoadingScreen->IsGameplayReady())
	{
		TryStartCombatLogic();
		return;
	}

	if (bCombatRequested)
	{
		EnterCombat();
		return;
	}

	StartEncounterLogic();
}

void ASL_AIController::EnterCombat()
{
	if (bCombatLogicStarted) return;

	const ASL_BossArena* BossArena = ASL_BossArena::FindArenaForBoss(GetPawn());

	if (BossArena && !BossArena->IsEncounterStarted()) return;

	bCombatRequested = true;

	const UGameInstance* GameInstance = GetGameInstance();
	const USL_LoadingScreenSubsystem* LoadingScreen = GameInstance ? GameInstance->GetSubsystem<USL_LoadingScreenSubsystem>() : nullptr;

	if (LoadingScreen && !LoadingScreen->IsGameplayReady())
	{
		TryStartCombatLogic();
		return;
	}

	if (UAbilitySystemComponent* AbilitySystem = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(GetPawn()))
	{
		FGameplayTagContainer PatrolTags;
		PatrolTags.AddTag(SL_GameplayTags::Enemy_Ability_Patrol);
		AbilitySystem->CancelAbilities(&PatrolTags);
	}

	bPatrolLogicStarted = false;
	StartCombatLogic();
	SetCombatTargetToPlayer();
}

void ASL_AIController::StartCombatLogic()
{
	if (bCombatLogicStarted) return;

	const ASL_BossArena* BossArena = ASL_BossArena::FindArenaForBoss(GetPawn());

	if (BossArena && !BossArena->IsEncounterStarted()) return;

	bCombatLogicStarted = true;

	SetEnemyPerceptionEnabled(true);

	if (BehaviorTreeToRun)
	{
		RunBehaviorTree(BehaviorTreeToRun);
	}

	if (ACharacter* PossessedCharacter = Cast<ACharacter>(GetPawn()))
	{
		if (UBlackboardComponent* BlackboardComp = GetBlackboardComponent())
		{
			const float DefaultMaxWalkSpeed = PossessedCharacter->GetCharacterMovement()->MaxWalkSpeed;
			BlackboardComp->SetValueAsFloat(DefaultMaxWalkSpeedBlackboardKey, DefaultMaxWalkSpeed);
		}
	}
}

void ASL_AIController::SetCombatTargetToPlayer()
{
	UWorld* World = GetWorld();
	UBlackboardComponent* BlackboardComp = GetBlackboardComponent();

	if (!World || !BlackboardComp) return;

	if (APawn* PlayerPawn = World->GetFirstPlayerController() ? World->GetFirstPlayerController()->GetPawn() : nullptr)
	{
		BlackboardComp->SetValueAsObject(TargetActorBlackboardKey, PlayerPawn);
	}
}

void ASL_AIController::StopCombat()
{
	// Player death. Stop the tree, the swing already playing, and any new target.
	if (UAbilitySystemComponent* AbilitySystem = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(GetPawn()))
	{
		FGameplayTagContainer PatrolTags;
		PatrolTags.AddTag(SL_GameplayTags::Enemy_Ability_Patrol);
		AbilitySystem->CancelAbilities(&PatrolTags);
	}

	bPatrolLogicStarted = false;

	if (UBrainComponent* Brain = GetBrainComponent())
	{
		Brain->StopLogic(TEXT("PlayerDeath"));
	}

	StopMovement();
	SetEnemyPerceptionEnabled(false);

	ACharacter* ControlledCharacter = Cast<ACharacter>(GetPawn());

	if (!ControlledCharacter) return;

	if (UCharacterMovementComponent* Movement = ControlledCharacter->GetCharacterMovement())
	{
		Movement->StopMovementImmediately();
	}

	if (USkeletalMeshComponent* CharacterMesh = ControlledCharacter->GetMesh())
	{
		if (UAnimInstance* AnimInstance = CharacterMesh->GetAnimInstance())
		{
			AnimInstance->StopAllMontages(0.1f);
		}
	}

	if (UAbilitySystemComponent* AbilitySystem = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(ControlledCharacter))
	{
		AbilitySystem->CancelAllAbilities();
	}
}

void ASL_AIController::SetEnemyPerceptionEnabled(bool bEnabled)
{
	if (EnemyPerceptionComponent)
	{
		EnemyPerceptionComponent->SetSenseEnabled(UAISense_Sight::StaticClass(), bEnabled);
	}
}

void ASL_AIController::UnbindLoadingScreen()
{
	UWorld* World = GetWorld();
	UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;

	if (USL_LoadingScreenSubsystem* LoadingScreen = GameInstance ? GameInstance->GetSubsystem<USL_LoadingScreenSubsystem>() : nullptr)
	{
		LoadingScreen->OnGameplayReady.RemoveAll(this);
	}

	bWaitingForLoadingScreen = false;
}