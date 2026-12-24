#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameplayTagContainer.h"
#include "UObject/WeakObjectPtr.h"
#include "SL_GameModeBase.generated.h"

class ASL_EnemyCharacter;
class ASL_LevelPortal;

/** Gameplay game mode: player gets game-only input with the cursor hidden. */
UCLASS()
class SWORD_LEGACY_API ASL_GameModeBase : public AGameModeBase
{
	GENERATED_BODY()

public:
	// Defeat
	UFUNCTION(BlueprintCallable, Category = "Game")
	void HandlePlayerLost();

	void StopAllEnemyCombat();

	// Enemy Roster
	void RegisterSummonedEnemy(ASL_EnemyCharacter* Enemy);
	void NotifyEnemyRosterDeath(ASL_EnemyCharacter* Enemy);

protected:
	// ~ Begin AActor Interface
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	// ~ End AActor Interface

	// ~ Begin AGameModeBase Interface
	virtual void HandleStartingNewPlayer_Implementation(APlayerController* NewPlayer) override;
	// ~ End AGameModeBase Interface

private:
	// Startup
	void BeginGameplay();
	
	void UnbindLoadingScreen();
	
	// Enemy Roster
	void BuildEnemyRoster();
	
	int32 CountPlacedEnemies() const;
	int32 GetEnemyRosterSize() const;
	
	bool IsAnyPlayerDead() const;
	
	// Level Clear
	void TryCompleteLevel();
	
	void HandleLevelCleared();

	ASL_LevelPortal* FindLevelPortal() const;

	void LockClearedLevel();

	void StartLevelTransitionFade();

	void FinishLevelClearPresentation();

	void LoadNextLevelAfterClear();

	void FadeLevelCamera(float FromAlpha, float ToAlpha, bool bHoldWhenFinished) const;

	void FadeGameHUD(float TargetOpacity);

	TSet<TWeakObjectPtr<AActor>> SummonedEnemies;
	TSet<TWeakObjectPtr<AActor>> DefeatedEnemies;

	int32 PlacedEnemyCount = 0;
	int32 SummonedEnemyCount = 0;
	int32 DefeatedEnemyCount = 0;

	bool bEnemyRosterReady = false;
	bool bHasHandledPlayerLost = false;
	bool bHasHandledLevelCleared = false;
	bool bLevelPortalOpened = false;
	bool bHasBegunGameplay = false;
	bool bAwaitingGameEnding = false;

	FGameplayTag PendingNextLevelTag;
	FTimerHandle LevelClearHoldTimer;

public:
	FORCEINLINE bool HasPlayerLost() const { return bHasHandledPlayerLost; }
	FORCEINLINE bool HasLevelCleared() const { return bHasHandledLevelCleared; }
};