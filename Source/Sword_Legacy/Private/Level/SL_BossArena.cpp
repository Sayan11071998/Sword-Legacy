#include "Level/SL_BossArena.h"
#include "Characters/SL_EnemyCharacter.h"
#include "Components/BoxComponent.h"
#include "Components/UI/SL_EnemyUIComponent.h"
#include "Components/SceneComponent.h"
#include "Controllers/SL_AIController.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameModes/SL_GameModeBase.h"

ASL_BossArena::ASL_BossArena()
{
	PrimaryActorTick.bCanEverTick = false;

	ArenaRoot = CreateDefaultSubobject<USceneComponent>(TEXT("ArenaRoot"));
	SetRootComponent(ArenaRoot);

	EntryTrigger = CreateDefaultSubobject<UBoxComponent>(TEXT("EntryTrigger"));
	EntryTrigger->SetupAttachment(ArenaRoot);
	EntryTrigger->SetBoxExtent(FVector(200.f, 300.f, 300.f));
	EntryTrigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	EntryTrigger->SetCollisionObjectType(ECC_WorldDynamic);
	EntryTrigger->SetCollisionResponseToAllChannels(ECR_Ignore);
	EntryTrigger->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	EntryTrigger->SetGenerateOverlapEvents(true);
	EntryTrigger->SetHiddenInGame(true);
	EntryTrigger->SetCanEverAffectNavigation(false);
	EntryTrigger->ShapeColor = FColor(80, 180, 255);
}

TObjectPtr<ASL_BossArena> ASL_BossArena::FindArenaForBoss(TObjectPtr<const AActor> Actor)
{
	if (!Actor || !Actor->GetWorld()) return nullptr;

	for (TActorIterator<ASL_BossArena> Iterator(Actor->GetWorld()); Iterator; ++Iterator)
	{
		if (Iterator->Boss == Actor)
		{
			return *Iterator;
		}
	}

	return nullptr;
}

void ASL_BossArena::BeginPlay()
{
	Super::BeginPlay();

	SetBarriersClosed(false);
	EntryTrigger->OnComponentBeginOverlap.AddDynamic(this, &ASL_BossArena::OnEntryTriggerOverlap);

	if (ASL_GameModeBase* GameMode = GetWorld()->GetAuthGameMode<ASL_GameModeBase>())
	{
		GameMode->OnEnemyRosterDeath.AddUObject(this, &ASL_BossArena::HandleEnemyDeath);
	}

	TArray<AActor*> OverlappingActors;
	EntryTrigger->GetOverlappingActors(OverlappingActors, APawn::StaticClass());

	for (AActor* OverlappingActor : OverlappingActors)
	{
		const APawn* Pawn = Cast<APawn>(OverlappingActor);

		if (Pawn && Pawn->IsPlayerControlled())
		{
			StartEncounter();
			break;
		}
	}
}

void ASL_BossArena::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		if (ASL_GameModeBase* GameMode = World->GetAuthGameMode<ASL_GameModeBase>())
		{
			GameMode->OnEnemyRosterDeath.RemoveAll(this);
		}
	}

	Super::EndPlay(EndPlayReason);
}

void ASL_BossArena::OnEntryTriggerOverlap(
	UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult)
{
	const APawn* Pawn = Cast<APawn>(OtherActor);

	if (!Pawn || !Pawn->IsPlayerControlled()) return;

	StartEncounter();
}

void ASL_BossArena::StartEncounter()
{
	if (bEncounterStarted) return;

	bEncounterStarted = true;
	EntryTrigger->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetBarriersClosed(true);

	if (IsValid(Boss))
	{
		if (USL_EnemyUIComponent* EnemyUI = Boss->GetEnemyUIComponent())
		{
			EnemyUI->ShowDeferredBossBar();
		}

		if (ASL_AIController* AIController = Cast<ASL_AIController>(Boss->GetController()))
		{
			AIController->EnterCombat();
		}
	}
}

void ASL_BossArena::SetBarriersClosed(bool bClosed)
{
	for (AActor* Barrier : Barriers)
	{
		if (!IsValid(Barrier)) continue;

		Barrier->SetActorHiddenInGame(!bClosed);
		Barrier->SetActorEnableCollision(bClosed);
	}
}

void ASL_BossArena::HandleEnemyDeath(ASL_EnemyCharacter* Enemy)
{
	if (Enemy && Enemy == Boss)
	{
		bEncounterStarted = true;
		EntryTrigger->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		SetBarriersClosed(false);
	}
}