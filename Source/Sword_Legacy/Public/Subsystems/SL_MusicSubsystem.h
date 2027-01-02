#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "SL_MusicSubsystem.generated.h"

class UAudioComponent;
class USoundBase;
class UWorld;

UCLASS()
class SWORD_LEGACY_API USL_MusicSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static TObjectPtr<USL_MusicSubsystem> Get(const TObjectPtr<UObject> WorldContextObject);

	// ~ Begin USubsystem Interface
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	// ~ End USubsystem Interface

	// Playback
	void FadeOutMusic();

private:
	// Map Load
	void HandleGameplayReady();
	void HandleMapPreLoad(const FString& MapName);
	void HandleWorldBeginTearDown(UWorld* World);

	// Playback
	void StartLevelMusic();
	void PlayMusic(TObjectPtr<USoundBase> Music);
	void FadeComponent(TObjectPtr<UAudioComponent> AudioComponent, float FadeSeconds);
	void StopMusicInWorld(TObjectPtr<UWorld> World);

	TObjectPtr<USoundBase> ResolveLevelMusic() const;
	TObjectPtr<USoundBase> LoadMusic(const FSoftObjectPath& Music) const;

	bool IsReadyToPlay() const;

	bool bMusicStopped = false;

	TWeakObjectPtr<UAudioComponent> CurrentMusic;
};