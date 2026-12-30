#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "SL_BossArena.generated.h"

class ALevelSequenceActor;
class ASL_EnemyCharacter;
class ASL_PlayerCharacter;
class UAnimMontage;
class UBoxComponent;
class ULevelSequence;
class ULevelSequencePlayer;
class UPrimitiveComponent;
class USceneComponent;
struct FHitResult;

// Seals the arena and plays the boss intro sequence when the player walks in.
UCLASS(meta = (DisplayName = "Boss Arena"))
class SWORD_LEGACY_API ASL_BossArena : public AActor
{
	GENERATED_BODY()

public:
	ASL_BossArena();

	static TObjectPtr<ASL_BossArena> FindArenaForBoss(TObjectPtr<const AActor> Actor);

	// Attack, evade, or roll ends the intro sequence and starts the fight.
	bool TrySkipIntro(TObjectPtr<AActor> InstigatorActor, FGameplayTag InputTag);

protected:
	// ~ Begin AActor Interface
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	// ~ End AActor Interface

private:
	// Encounter
	void StartEncounter();
	void StartFight();
	void SetBarriersClosed(bool bClosed);
	void HandleEnemyDeath(ASL_EnemyCharacter* Enemy);

	// Intro
	void BeginIntro();
	void FinishIntro();
	void EndIntroPresentation();
	void StopIntroSequence();
	void ShowBossBar();
	void LockIntroParticipants();
	void UnlockIntroParticipants();
	ASL_PlayerCharacter* FindPlayerCharacter() const;
	bool IsIntroSkipInput(FGameplayTag InputTag) const;

	bool bEncounterStarted = false;
	bool bIntroPlaying = false;
	TWeakObjectPtr<ASL_PlayerCharacter> IntroPlayer;

	UFUNCTION()
	void OnEntryTriggerOverlap(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult
	);

	UFUNCTION()
	void HandleIntroSequenceFinished();

	UPROPERTY(VisibleAnywhere, Category = "Boss Arena")
	TObjectPtr<USceneComponent> ArenaRoot;

	UPROPERTY(VisibleAnywhere, Category = "Boss Arena")
	TObjectPtr<UBoxComponent> EntryTrigger;

	UPROPERTY(EditInstanceOnly, Category = "Boss Arena")
	TObjectPtr<ASL_EnemyCharacter> Boss;

	UPROPERTY(EditInstanceOnly, Category = "Boss Arena")
	TArray<TObjectPtr<AActor>> Barriers;

	// Level sequence that owns the intro camera path. Assign it on the placed arena.
	UPROPERTY(EditInstanceOnly, Category = "Boss Arena|Intro")
	TObjectPtr<ULevelSequence> IntroSequence;

	// Optional roar or weapon raise. Leave empty to hold the idle pose.
	UPROPERTY(EditInstanceOnly, Category = "Boss Arena|Intro")
	TObjectPtr<UAnimMontage> IntroMontage;

	UPROPERTY(Transient)
	TObjectPtr<ULevelSequencePlayer> IntroSequencePlayer;

	UPROPERTY(Transient)
	TObjectPtr<ALevelSequenceActor> IntroSequenceActor;

public:
	FORCEINLINE bool IsEncounterStarted() const { return bEncounterStarted; }
	FORCEINLINE bool IsIntroPlaying() const { return bIntroPlaying; }
};