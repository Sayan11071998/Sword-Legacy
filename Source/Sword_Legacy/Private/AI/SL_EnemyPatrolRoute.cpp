#include "AI/SL_EnemyPatrolRoute.h"
#include "Characters/SL_EnemyCharacter.h"
#include "Components/BoxComponent.h"
#include "Components/SplineComponent.h"
#include "Controllers/SL_AIController.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"

ASL_EnemyPatrolRoute::ASL_EnemyPatrolRoute()
{
	PrimaryActorTick.bCanEverTick = false;

	PatrolSpline = CreateDefaultSubobject<USplineComponent>(TEXT("PatrolSpline"));
	SetRootComponent(PatrolSpline);
	PatrolSpline->SetClosedLoop(false);

	AggroRegion = CreateDefaultSubobject<UBoxComponent>(TEXT("AggroRegion"));
	AggroRegion->SetupAttachment(PatrolSpline);
	AggroRegion->SetBoxExtent(FVector(700.f, 700.f, 250.f));
	AggroRegion->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	AggroRegion->SetCollisionObjectType(ECC_WorldDynamic);
	AggroRegion->SetCollisionResponseToAllChannels(ECR_Ignore);
	AggroRegion->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	AggroRegion->SetGenerateOverlapEvents(true);
	AggroRegion->SetHiddenInGame(true);
	AggroRegion->ShapeColor = FColor(220, 70, 40);
}

void ASL_EnemyPatrolRoute::BeginPlay()
{
	Super::BeginPlay();

	AggroRegion->OnComponentBeginOverlap.AddDynamic(this, &ASL_EnemyPatrolRoute::OnAggroRegionBeginOverlap);

	if (IsPlayerInsideRegion())
	{
		AlertPatrollingEnemies();
	}
}

bool ASL_EnemyPatrolRoute::HasPatrolPath() const
{
	return PatrolSpline && PatrolSpline->GetNumberOfSplinePoints() >= 2;
}

TArray<FVector> ASL_EnemyPatrolRoute::GetPatrolPoints() const
{
	TArray<FVector> PatrolPoints;

	if (!PatrolSpline) return PatrolPoints;

	const int32 PointCount = PatrolSpline->GetNumberOfSplinePoints();
	PatrolPoints.Reserve(PointCount);

	for (int32 PointIndex = 0; PointIndex < PointCount; ++PointIndex)
	{
		PatrolPoints.Add(PatrolSpline->GetLocationAtSplinePoint(PointIndex, ESplineCoordinateSpace::World));
	}

	return PatrolPoints;
}

bool ASL_EnemyPatrolRoute::IsPlayerInsideRegion() const
{
	if (!AggroRegion) return false;

	TArray<AActor*> OverlappingActors;
	AggroRegion->GetOverlappingActors(OverlappingActors, APawn::StaticClass());

	for (AActor* OverlappingActor : OverlappingActors)
	{
		const APawn* Pawn = Cast<APawn>(OverlappingActor);

		if (Pawn && Pawn->IsPlayerControlled())
		{
			return true;
		}
	}

	return false;
}

void ASL_EnemyPatrolRoute::OnAggroRegionBeginOverlap(
	UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult)
{
	const APawn* Pawn = Cast<APawn>(OtherActor);

	if (!Pawn || !Pawn->IsPlayerControlled()) return;

	AlertPatrollingEnemies();
}

void ASL_EnemyPatrolRoute::AlertPatrollingEnemies()
{
	if (bRegionAlerted) return;

	bRegionAlerted = true;

	UWorld* World = GetWorld();
	if (!World) return;

	for (TActorIterator<ASL_EnemyCharacter> Iterator(World); Iterator; ++Iterator)
	{
		ASL_EnemyCharacter* Enemy = *Iterator;
		if (!Enemy || Enemy->GetPatrolRoute() != this) continue;

		if (ASL_AIController* AIController = Cast<ASL_AIController>(Enemy->GetController()))
		{
			AIController->EnterCombat();
		}
	}
}