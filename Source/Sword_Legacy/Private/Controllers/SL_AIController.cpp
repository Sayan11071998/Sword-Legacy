#include "Controllers/SL_AIController.h"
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
	AISenseConfig_Sight->SightRadius = 5000.f;
	AISenseConfig_Sight->LoseSightRadius = 0.f;
	AISenseConfig_Sight->PeripheralVisionAngleDegrees = 360.f;
	
	EnemyPerceptionComponent = CreateDefaultSubobject<UAIPerceptionComponent>(TEXT("EnemyPerceptionComponent"));
	EnemyPerceptionComponent->ConfigureSense(*AISenseConfig_Sight);
	EnemyPerceptionComponent->SetDominantSense(UAISenseConfig_Sight::StaticClass());
	EnemyPerceptionComponent->OnTargetPerceptionUpdated.AddUniqueDynamic(this, &ASL_AIController::OnEnemyPerceptionUpdated);
	
	SetGenericTeamId(FGenericTeamId(1));
}

void ASL_AIController::BeginPlay()
{
	Super::BeginPlay();
	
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
			BlackboardComponent->SetValueAsObject(FName("TargetActor"), Actor);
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

	StartCombatLogic();
}

void ASL_AIController::OnGameplayReady()
{
	UnbindLoadingScreen();
	StartCombatLogic();
}

void ASL_AIController::StartCombatLogic()
{
	if (bCombatLogicStarted) return;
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
			BlackboardComp->SetValueAsFloat(FName("DefaultMaxWalkSpeed"), DefaultMaxWalkSpeed);
		}
	}
}

void ASL_AIController::StopCombat()
{
	// Player death. Stop the tree, the swing already playing, and any new target.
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