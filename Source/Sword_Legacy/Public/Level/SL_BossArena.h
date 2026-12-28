#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SL_BossArena.generated.h"

class ASL_EnemyCharacter;
class UBoxComponent;
class UPrimitiveComponent;
class USceneComponent;
struct FHitResult;

// Seals the arena and starts the boss fight when the player walks in.
UCLASS(meta = (DisplayName = "Boss Arena"))
class SWORD_LEGACY_API ASL_BossArena : public AActor
{
	GENERATED_BODY()

public:
	ASL_BossArena();

	static TObjectPtr<ASL_BossArena> FindArenaForBoss(TObjectPtr<const AActor> Actor);

protected:
	// ~ Begin AActor Interface
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	// ~ End AActor Interface

private:
	// Encounter
	void StartEncounter();
	void SetBarriersClosed(bool bClosed);
	void HandleEnemyDeath(ASL_EnemyCharacter* Enemy);

	bool bEncounterStarted = false;

	UFUNCTION()
	void OnEntryTriggerOverlap(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult
	);

	UPROPERTY(VisibleAnywhere, Category = "Boss Arena")
	TObjectPtr<USceneComponent> ArenaRoot;

	UPROPERTY(VisibleAnywhere, Category = "Boss Arena")
	TObjectPtr<UBoxComponent> EntryTrigger;

	UPROPERTY(EditInstanceOnly, Category = "Boss Arena")
	TObjectPtr<ASL_EnemyCharacter> Boss;

	UPROPERTY(EditInstanceOnly, Category = "Boss Arena")
	TArray<TObjectPtr<AActor>> Barriers;

public:
	FORCEINLINE bool IsEncounterStarted() const { return bEncounterStarted; }
};