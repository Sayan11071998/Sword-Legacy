#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "SL_SoundDeveloperSettings.generated.h"

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Game Sound Settings"))
class SWORD_LEGACY_API USL_SoundDeveloperSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UPROPERTY(Config, EditAnywhere, Category = "Sound Classes", meta = (AllowedClasses = "/Script/Engine.SoundClass"))
	FSoftObjectPath MasterSoundClass;

	UPROPERTY(Config, EditAnywhere, Category = "Sound Classes", meta = (AllowedClasses = "/Script/Engine.SoundClass"))
	FSoftObjectPath MusicSoundClass;

	UPROPERTY(Config, EditAnywhere, Category = "Sound Classes", meta = (AllowedClasses = "/Script/Engine.SoundClass"))
	FSoftObjectPath SoundFXSoundClass;

	UPROPERTY(Config, EditAnywhere, Category = "Sound Classes", meta = (AllowedClasses = "/Script/Engine.SoundClass"))
	FSoftObjectPath DialogueSoundClass;

	UPROPERTY(Config, EditAnywhere, Category = "Sound Classes", meta = (AllowedClasses = "/Script/Engine.SoundClass"))
	FSoftObjectPath UISoundClass;

	UPROPERTY(Config, EditAnywhere, Category = "Sound Mix", meta = (AllowedClasses = "/Script/Engine.SoundMix"))
	FSoftObjectPath DefaultSoundMix;

	// Music
	UPROPERTY(Config, EditAnywhere, Category = "Music", meta = (AllowedClasses = "/Script/Engine.SoundBase"))
	FSoftObjectPath MainMenuMusic;

	UPROPERTY(Config, EditAnywhere, Category = "Music", meta = (AllowedClasses = "/Script/Engine.SoundBase"))
	FSoftObjectPath AshenPassageMusic;

	UPROPERTY(Config, EditAnywhere, Category = "Music", meta = (AllowedClasses = "/Script/Engine.SoundBase"))
	FSoftObjectPath ThroneOfAshMusic;

	UPROPERTY(Config, EditAnywhere, Category = "Music", meta = (AllowedClasses = "/Script/Engine.SoundBase"))
	FSoftObjectPath RuinedCourtyardMusic;
};