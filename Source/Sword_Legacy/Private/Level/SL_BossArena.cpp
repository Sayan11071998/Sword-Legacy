#include "Level/SL_BossArena.h"
#include "AbilitySystemComponent.h"
#include "Animation/AnimInstance.h"
#include "Characters/SL_EnemyCharacter.h"
#include "Characters/SL_PlayerCharacter.h"
#include "Components/BoxComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/UI/SL_EnemyUIComponent.h"
#include "Components/SceneComponent.h"
#include "Controllers/SL_AIController.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameModes/SL_GameModeBase.h"
#include "GameplayTags/SL_GameplayTags.h"
#include "Kismet/GameplayStatics.h"
#include "LevelSequenceActor.h"
#include "LevelSequencePlayer.h"
#include "MovieSceneSequencePlaybackSettings.h"
#include "Utilities/SL_FunctionLibrary.h"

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

bool ASL_BossArena::TrySkipIntro(TObjectPtr<AActor> InstigatorActor, FGameplayTag InputTag)
{
	if (!bIntroPlaying || !InstigatorActor || InstigatorActor != IntroPlayer.Get()) return false;

	if (!IsIntroSkipInput(InputTag)) return false;

	FinishIntro();
	return true;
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
	if (bIntroPlaying)
	{
		EndIntroPresentation();
	}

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
	if (bEncounterStarted || bIntroPlaying) return;

	EntryTrigger->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetBarriersClosed(true);
	BeginIntro();
}

void ASL_BossArena::StartFight()
{
	if (bEncounterStarted) return;

	bEncounterStarted = true;
	ShowBossBar();

	if (IsValid(Boss))
	{
		if (ASL_AIController* AIController = Cast<ASL_AIController>(Boss->GetController()))
		{
			AIController->EnterCombat();
		}
	}
}

void ASL_BossArena::BeginIntro()
{
	ASL_PlayerCharacter* Player = FindPlayerCharacter();

	if (!Player || !IsValid(Boss) || !IntroSequence)
	{
		StartFight();
		return;
	}

	bIntroPlaying = true;
	IntroPlayer = Player;

	LockIntroParticipants();

	const FVector PlayerLocation = Player->GetActorLocation();
	const FVector BossLocation = Boss->GetActorLocation();
	FVector ToBoss = BossLocation - PlayerLocation;
	ToBoss.Z = 0.f;

	if (!ToBoss.IsNearlyZero())
	{
		const FRotator FaceBoss = ToBoss.Rotation();
		Player->SetActorRotation(FRotator(0.f, FaceBoss.Yaw, 0.f));
		Boss->SetActorRotation(FRotator(0.f, FaceBoss.Yaw + 180.f, 0.f));
	}

	if (IntroMontage)
	{
		Boss->PlayAnimMontage(IntroMontage);
	}

	Player->SetGameplayCameraActive(false);
	ShowBossBar();

	FMovieSceneSequencePlaybackSettings PlaybackSettings;
	PlaybackSettings.bDisableMovementInput = true;
	PlaybackSettings.bDisableLookAtInput = true;
	PlaybackSettings.FinishCompletionStateOverride = EMovieSceneCompletionModeOverride::ForceRestoreState;

	ALevelSequenceActor* SequenceActor = nullptr;
	IntroSequencePlayer = ULevelSequencePlayer::CreateLevelSequencePlayer(this, IntroSequence, PlaybackSettings, SequenceActor);
	IntroSequenceActor = SequenceActor;

	if (!IntroSequencePlayer)
	{
		EndIntroPresentation();
		StartFight();
		return;
	}

	IntroSequencePlayer->OnFinished.AddDynamic(this, &ASL_BossArena::HandleIntroSequenceFinished);
	IntroSequencePlayer->Play();
}

void ASL_BossArena::FinishIntro()
{
	if (!bIntroPlaying) return;

	EndIntroPresentation();
	StartFight();
}

void ASL_BossArena::EndIntroPresentation()
{
	if (!bIntroPlaying) return;

	bIntroPlaying = false;
	StopIntroSequence();

	if (IsValid(Boss) && IntroMontage)
	{
		Boss->StopAnimMontage(IntroMontage);
	}

	UnlockIntroParticipants();
	IntroPlayer = nullptr;
}

void ASL_BossArena::StopIntroSequence()
{
	if (IntroSequencePlayer)
	{
		IntroSequencePlayer->OnFinished.RemoveDynamic(this, &ASL_BossArena::HandleIntroSequenceFinished);

		if (IntroSequencePlayer->IsPlaying())
		{
			IntroSequencePlayer->Stop();
		}
	}

	if (IntroSequenceActor)
	{
		// Destroy after this frame. The finish callback can still be unwinding.
		IntroSequenceActor->SetLifeSpan(0.01f);
	}

	IntroSequencePlayer = nullptr;
	IntroSequenceActor = nullptr;
}

void ASL_BossArena::HandleIntroSequenceFinished()
{
	FinishIntro();
}

void ASL_BossArena::ShowBossBar()
{
	if (!IsValid(Boss)) return;

	if (USL_EnemyUIComponent* EnemyUI = Boss->GetEnemyUIComponent())
	{
		EnemyUI->ShowDeferredBossBar();
	}
}

void ASL_BossArena::LockIntroParticipants()
{
	ASL_PlayerCharacter* Player = IntroPlayer.Get();

	if (Player)
	{
		if (APlayerController* PlayerController = Cast<APlayerController>(Player->GetController()))
		{
			PlayerController->SetIgnoreMoveInput(true);
			PlayerController->SetIgnoreLookInput(true);
		}

		if (UCharacterMovementComponent* Movement = Player->GetCharacterMovement())
		{
			Movement->StopMovementImmediately();
		}

		if (UAbilitySystemComponent* AbilitySystem = Player->GetAbilitySystemComponent())
		{
			FGameplayTagContainer CombatTags;
			CombatTags.AddTag(SL_GameplayTags::Player_Ability_Attack_Light_Katana);
			CombatTags.AddTag(SL_GameplayTags::Player_Ability_Attack_Heavy_Katana);
			CombatTags.AddTag(SL_GameplayTags::Player_Ability_Roll);
			CombatTags.AddTag(SL_GameplayTags::Player_Ability_Evade);
			CombatTags.AddTag(SL_GameplayTags::Player_Ability_Block);
			CombatTags.AddTag(SL_GameplayTags::Player_Ability_Parry);
			CombatTags.AddTag(SL_GameplayTags::Player_Ability_RageHeavyBlink);
			CombatTags.AddTag(SL_GameplayTags::Player_Ability_RageHeavenlyStrike);
			CombatTags.AddTag(SL_GameplayTags::Player_Ability_SpecialWeaponAbility_Light);
			CombatTags.AddTag(SL_GameplayTags::Player_Ability_SpecialWeaponAbility_Heavy);
			AbilitySystem->CancelAbilities(&CombatTags);
		}

		if (USkeletalMeshComponent* CharacterMesh = Player->GetMesh())
		{
			if (UAnimInstance* AnimInstance = CharacterMesh->GetAnimInstance())
			{
				AnimInstance->StopAllMontages(0.1f);
			}
		}

		USL_FunctionLibrary::AddGameplayTagToActorIfNone(Player, SL_GameplayTags::Player_Status_PresentationLock);
		USL_FunctionLibrary::AddGameplayTagToActorIfNone(Player, SL_GameplayTags::Shared_Status_Invincible);
	}

	if (IsValid(Boss))
	{
		if (UCharacterMovementComponent* Movement = Boss->GetCharacterMovement())
		{
			Movement->StopMovementImmediately();
		}

		USL_FunctionLibrary::AddGameplayTagToActorIfNone(Boss, SL_GameplayTags::Shared_Status_Invincible);
	}
}

void ASL_BossArena::UnlockIntroParticipants()
{
	if (ASL_PlayerCharacter* Player = IntroPlayer.Get())
	{
		Player->SetGameplayCameraActive(true);

		if (APlayerController* PlayerController = Cast<APlayerController>(Player->GetController()))
		{
			PlayerController->SetViewTarget(Player);
			PlayerController->SetIgnoreMoveInput(false);
			PlayerController->SetIgnoreLookInput(false);
		}

		USL_FunctionLibrary::RemoveGameplayTagFromActorIfFound(Player, SL_GameplayTags::Player_Status_PresentationLock);
		USL_FunctionLibrary::RemoveGameplayTagFromActorIfFound(Player, SL_GameplayTags::Shared_Status_Invincible);
	}

	if (IsValid(Boss))
	{
		USL_FunctionLibrary::RemoveGameplayTagFromActorIfFound(Boss, SL_GameplayTags::Shared_Status_Invincible);
	}
}

ASL_PlayerCharacter* ASL_BossArena::FindPlayerCharacter() const
{
	if (APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(GetWorld(), 0))
	{
		return Cast<ASL_PlayerCharacter>(PlayerPawn);
	}

	return nullptr;
}

bool ASL_BossArena::IsIntroSkipInput(FGameplayTag InputTag) const
{
	return InputTag.MatchesTagExact(SL_GameplayTags::InputTag_LightAttack_Katana)
		|| InputTag.MatchesTagExact(SL_GameplayTags::InputTag_HeavyAttack_Katana)
		|| InputTag.MatchesTagExact(SL_GameplayTags::InputTag_Evade)
		|| InputTag.MatchesTagExact(SL_GameplayTags::InputTag_Roll);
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
		if (bIntroPlaying)
		{
			EndIntroPresentation();
		}

		bEncounterStarted = true;
		EntryTrigger->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		SetBarriersClosed(false);
	}
}