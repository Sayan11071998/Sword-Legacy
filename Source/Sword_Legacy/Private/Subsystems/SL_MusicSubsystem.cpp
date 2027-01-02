#include "Subsystems/SL_MusicSubsystem.h"
#include "Audio/SL_SoundDeveloperSettings.h"
#include "Components/AudioComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameModes/SL_MainMenuGameMode.h"
#include "GameplayTags/SL_GameplayTags.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundClass.h"
#include "Sound/SoundWave.h"
#include "Subsystems/SL_LoadingScreenSubsystem.h"
#include "UObject/UObjectGlobals.h"
#include "Utilities/SL_FunctionLibrary.h"

TObjectPtr<USL_MusicSubsystem> USL_MusicSubsystem::Get(const TObjectPtr<UObject> WorldContextObject)
{
	if (GEngine)
	{
		UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::Assert);

		return UGameInstance::GetSubsystem<USL_MusicSubsystem>(World->GetGameInstance());
	}

	return nullptr;
}

bool USL_MusicSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	if (!CastChecked<UGameInstance>(Outer)->IsDedicatedServerInstance())
	{
		TArray<UClass*> FoundClasses;

		GetDerivedClasses(GetClass(), FoundClasses);

		return FoundClasses.IsEmpty();
	}

	return false;
}

void USL_MusicSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	Collection.InitializeDependency<USL_LoadingScreenSubsystem>();

	if (USL_LoadingScreenSubsystem* LoadingScreen = GetGameInstance()->GetSubsystem<USL_LoadingScreenSubsystem>())
	{
		LoadingScreen->OnGameplayReady.AddUObject(this, &USL_MusicSubsystem::HandleGameplayReady);
	}

	FCoreUObjectDelegates::PreLoadMap.AddUObject(this, &USL_MusicSubsystem::HandleMapPreLoad);
	FWorldDelegates::OnWorldBeginTearDown.AddUObject(this, &USL_MusicSubsystem::HandleWorldBeginTearDown);
}

void USL_MusicSubsystem::Deinitialize()
{
	if (USL_LoadingScreenSubsystem* LoadingScreen = GetGameInstance() ? GetGameInstance()->GetSubsystem<USL_LoadingScreenSubsystem>() : nullptr)
	{
		LoadingScreen->OnGameplayReady.RemoveAll(this);
	}

	FCoreUObjectDelegates::PreLoadMap.RemoveAll(this);
	FWorldDelegates::OnWorldBeginTearDown.RemoveAll(this);

	Super::Deinitialize();
}

// Map Load
void USL_MusicSubsystem::HandleGameplayReady()
{
	if (bMusicStopped) return;

	StartLevelMusic();
}

void USL_MusicSubsystem::HandleMapPreLoad(const FString& MapName)
{
	FadeOutMusic();

	bMusicStopped = false;
}

void USL_MusicSubsystem::HandleWorldBeginTearDown(UWorld* World)
{
	StopMusicInWorld(World);
}

// Playback
void USL_MusicSubsystem::FadeOutMusic()
{
	bMusicStopped = true;

	FadeComponent(CurrentMusic.Get(), 2.f);
	CurrentMusic.Reset();
}

void USL_MusicSubsystem::StartLevelMusic()
{
	if (!IsReadyToPlay()) return;

	PlayMusic(ResolveLevelMusic());
}

void USL_MusicSubsystem::PlayMusic(TObjectPtr<USoundBase> Music)
{
	if (!Music) return;

	UWorld* World = GetWorld();

	if (!World || World->bIsTearingDown || !World->IsGameWorld()) return;

	if (CurrentMusic.IsValid() && CurrentMusic->IsPlaying() && CurrentMusic->Sound == Music) return;

	if (USoundWave* MusicWave = Cast<USoundWave>(Music))
	{
		MusicWave->bLooping = true;
	}

	FadeComponent(CurrentMusic.Get(), 2.f);

	UAudioComponent* NewMusic = UGameplayStatics::CreateSound2D(World, Music, 1.f, 1.f, 0.f, nullptr, false, true);

	if (!NewMusic) return;

	NewMusic->bAllowSpatialization = false;
	NewMusic->bIsUISound = false;

	if (const USL_SoundDeveloperSettings* SoundSettings = GetDefault<USL_SoundDeveloperSettings>())
	{
		NewMusic->SoundClassOverride = Cast<USoundClass>(SoundSettings->MusicSoundClass.TryLoad());
	}

	NewMusic->FadeIn(2.f, 1.f);
	CurrentMusic = NewMusic;
}

void USL_MusicSubsystem::FadeComponent(TObjectPtr<UAudioComponent> AudioComponent, float FadeSeconds)
{
	if (!AudioComponent || !AudioComponent->IsPlaying()) return;

	if (FadeSeconds <= 0.f)
	{
		AudioComponent->Stop();
		return;
	}

	AudioComponent->FadeOut(FadeSeconds, 0.f);
}

void USL_MusicSubsystem::StopMusicInWorld(TObjectPtr<UWorld> World)
{
	if (!World) return;

	if (CurrentMusic.IsValid() && CurrentMusic->GetWorld() == World)
	{
		CurrentMusic->Stop();
		CurrentMusic.Reset();
	}
}

TObjectPtr<USoundBase> USL_MusicSubsystem::ResolveLevelMusic() const
{
	const UWorld* World = GetWorld();

	if (!World) return nullptr;

	const USL_SoundDeveloperSettings* SoundSettings = GetDefault<USL_SoundDeveloperSettings>();

	if (!SoundSettings) return nullptr;

	if (World->GetAuthGameMode<ASL_MainMenuGameMode>() || USL_FunctionLibrary::IsCurrentLevelByTag(World, SL_GameplayTags::Game_Level_MainMenu))
	{
		return LoadMusic(SoundSettings->MainMenuMusic);
	}

	if (USL_FunctionLibrary::IsCurrentLevelByTag(World, SL_GameplayTags::Game_Level_NewStory))
	{
		return LoadMusic(SoundSettings->AshenPassageMusic);
	}

	const FGameplayTag ThroneOfAshTag = FGameplayTag::RequestGameplayTag(FName(TEXT("Game.Level.ThroneOfAsh")), false);

	if (ThroneOfAshTag.IsValid() && USL_FunctionLibrary::IsCurrentLevelByTag(World, ThroneOfAshTag))
	{
		return LoadMusic(SoundSettings->ThroneOfAshMusic);
	}

	if (USL_FunctionLibrary::IsCurrentLevelByTag(World, SL_GameplayTags::Game_Level_Final))
	{
		return LoadMusic(SoundSettings->RuinedCourtyardMusic);
	}

	return nullptr;
}

TObjectPtr<USoundBase> USL_MusicSubsystem::LoadMusic(const FSoftObjectPath& Music) const
{
	if (!Music.IsValid()) return nullptr;

	return Cast<USoundBase>(Music.TryLoad());
}

bool USL_MusicSubsystem::IsReadyToPlay() const
{
	const UWorld* World = GetWorld();

	if (!World || World->bIsTearingDown || !World->IsGameWorld()) return false;

	const UGameInstance* GameInstance = GetGameInstance();
	const USL_LoadingScreenSubsystem* LoadingScreen = GameInstance ? GameInstance->GetSubsystem<USL_LoadingScreenSubsystem>() : nullptr;

	return !LoadingScreen || LoadingScreen->IsGameplayReady();
}