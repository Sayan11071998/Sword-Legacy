#include "Level/SL_Thunderstorm.h"
#include "Components/AudioComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Sound/SoundBase.h"
#include "Subsystems/SL_LoadingScreenSubsystem.h"
#include "TimerManager.h"

ASL_Thunderstorm::ASL_Thunderstorm()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	StormRoot = CreateDefaultSubobject<USceneComponent>(TEXT("StormRoot"));
	SetRootComponent(StormRoot);

	ThunderAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("ThunderAudio"));
	ThunderAudio->SetupAttachment(StormRoot);
	ThunderAudio->SetAutoActivate(false);
	ThunderAudio->bAllowSpatialization = false;
}

void ASL_Thunderstorm::BeginPlay()
{
	Super::BeginPlay();

	for (AActor* Bolt : LightningBolts)
	{
		if (IsValid(Bolt))
		{
			Bolt->SetActorHiddenInGame(true);
		}
	}

	if (IsValid(Sky) && Sky->GetStaticMeshComponent()->GetMaterial(0))
	{
		SkyMaterial = Sky->GetStaticMeshComponent()->CreateDynamicMaterialInstance(0);
	}

	UDirectionalLightComponent* Light = IsValid(FlashLight) ? Cast<UDirectionalLightComponent>(FlashLight->GetLightComponent()) : nullptr;

	if (Light)
	{
		BaseLightIntensity = Light->Intensity;
		BaseLightColor = Light->GetLightColor();
	}

	UGameInstance* GameInstance = GetGameInstance();
	USL_LoadingScreenSubsystem* LoadingScreen = GameInstance ? GameInstance->GetSubsystem<USL_LoadingScreenSubsystem>() : nullptr;

	if (LoadingScreen && !LoadingScreen->IsGameplayReady())
	{
		LoadingScreen->OnGameplayReady.AddUObject(this, &ASL_Thunderstorm::StartStorm);
		return;
	}

	StartStorm();
}

void ASL_Thunderstorm::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	FlashTime += DeltaSeconds;

	if (FlashTime >= FlashDuration)
	{
		EndFlash();
		return;
	}

	UpdateFlash();
}

void ASL_Thunderstorm::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(StrikeTimer);
	GetWorldTimerManager().ClearTimer(ThunderTimer);

	UGameInstance* GameInstance = GetGameInstance();
	USL_LoadingScreenSubsystem* LoadingScreen = GameInstance ? GameInstance->GetSubsystem<USL_LoadingScreenSubsystem>() : nullptr;

	if (LoadingScreen)
	{
		LoadingScreen->OnGameplayReady.RemoveAll(this);
	}

	Super::EndPlay(EndPlayReason);
}

void ASL_Thunderstorm::StartStorm()
{
	ScheduleStrike(FirstStrikeDelay);
}

void ASL_Thunderstorm::ScheduleStrike(float Delay)
{
	GetWorldTimerManager().SetTimer(StrikeTimer, this, &ASL_Thunderstorm::Strike, FMath::Max(Delay, 0.1f), false);
}

void ASL_Thunderstorm::Strike()
{
	if (LightningBolts.Num() > 0)
	{
		int32 NextIndex = FMath::RandRange(0, LightningBolts.Num() - 1);

		if (LightningBolts.Num() > 1 && NextIndex == CurrentBoltIndex)
		{
			NextIndex = (NextIndex + 1) % LightningBolts.Num();
		}

		CurrentBoltIndex = NextIndex;
		MoveBoltIntoView();
	}

	FlashTime = 0.f;
	SetActorTickEnabled(true);
	UpdateFlash();

	if (ThunderSounds.Num() > 0)
	{
		const float Delay = FMath::FRandRange(MinThunderDelay, FMath::Max(MinThunderDelay, MaxThunderDelay));
		GetWorldTimerManager().SetTimer(ThunderTimer, this, &ASL_Thunderstorm::PlayThunder, FMath::Max(Delay, 0.01f), false);
	}
}

void ASL_Thunderstorm::UpdateFlash()
{
	const float Progress = FlashTime / FMath::Max(FlashDuration, 0.1f);

	// Two quick flashes followed by a short fade.
	const float FirstFlash = FMath::Clamp(1.f - Progress / 0.3f, 0.f, 1.f);
	const float SecondFlash = Progress >= 0.35f ? FMath::Clamp(1.f - (Progress - 0.35f) / 0.65f, 0.f, 1.f) * 0.75f : 0.f;
	const float Strength = FMath::Max(FirstFlash, SecondFlash);

	if (SkyMaterial)
	{
		SkyMaterial->SetScalarParameterValue(SkyFlashParameter, Strength);
	}

	UDirectionalLightComponent* Light = IsValid(FlashLight) ? Cast<UDirectionalLightComponent>(FlashLight->GetLightComponent()) : nullptr;

	if (Light)
	{
		Light->SetIntensity(BaseLightIntensity + FlashIntensity * Strength);
		Light->SetLightColor(FMath::Lerp(BaseLightColor, FlashColor, Strength));
	}

	if (LightningBolts.IsValidIndex(CurrentBoltIndex) && IsValid(LightningBolts[CurrentBoltIndex]))
	{
		LightningBolts[CurrentBoltIndex]->SetActorHiddenInGame(Strength < 0.2f);
	}
}

void ASL_Thunderstorm::EndFlash()
{
	if (SkyMaterial)
	{
		SkyMaterial->SetScalarParameterValue(SkyFlashParameter, 0.f);
	}

	UDirectionalLightComponent* Light = IsValid(FlashLight) ? Cast<UDirectionalLightComponent>(FlashLight->GetLightComponent()) : nullptr;

	if (Light)
	{
		Light->SetIntensity(BaseLightIntensity);
		Light->SetLightColor(BaseLightColor);
	}

	for (AActor* Bolt : LightningBolts)
	{
		if (IsValid(Bolt))
		{
			Bolt->SetActorHiddenInGame(true);
		}
	}

	SetActorTickEnabled(false);
	ScheduleStrike(FMath::FRandRange(MinStrikeInterval, FMath::Max(MinStrikeInterval, MaxStrikeInterval)));
}

void ASL_Thunderstorm::MoveBoltIntoView()
{
	if (!LightningBolts.IsValidIndex(CurrentBoltIndex) || !IsValid(LightningBolts[CurrentBoltIndex])) return;

	FVector StrikeLocation;

	if (!FindStrikeLocation(StrikeLocation)) return;

	const FRotator StrikeRotation(0.f, FMath::FRandRange(0.f, 360.f), 0.f);
	LightningBolts[CurrentBoltIndex]->SetActorLocationAndRotation(StrikeLocation, StrikeRotation);
}

bool ASL_Thunderstorm::FindStrikeLocation(FVector& OutLocation) const
{
	const APlayerController* PlayerController = UGameplayStatics::GetPlayerController(this, 0);

	if (!PlayerController) return false;

	int32 ViewportWidth = 0;
	int32 ViewportHeight = 0;
	PlayerController->GetViewportSize(ViewportWidth, ViewportHeight);

	const float ScreenX = ViewportWidth * FMath::FRandRange(StrikeScreenMin.X, FMath::Max(StrikeScreenMin.X, StrikeScreenMax.X));
	const float ScreenY = ViewportHeight * FMath::FRandRange(StrikeScreenMin.Y, FMath::Max(StrikeScreenMin.Y, StrikeScreenMax.Y));

	FVector ViewLocation;
	FVector ViewDirection;

	if (!PlayerController->DeprojectScreenPositionToWorld(ScreenX, ScreenY, ViewLocation, ViewDirection)) return false;

	// Follow the view down to the ground the storm sits on. A view above the horizon strikes at the edge.
	const FVector StormLocation = GetActorLocation();
	FVector ViewPoint = ViewLocation + ViewDirection.GetSafeNormal2D() * StrikeRadius * 2.f;

	if (ViewDirection.Z < 0.f)
	{
		ViewPoint = ViewLocation + ViewDirection * ((ViewLocation.Z - StormLocation.Z) / -ViewDirection.Z);
	}

	OutLocation = StormLocation + (ViewPoint - StormLocation).GetClampedToMaxSize2D(StrikeRadius);
	OutLocation.Z = StormLocation.Z;

	// Keep the strike off the characters.
	for (TActorIterator<APawn> It(GetWorld()); It; ++It)
	{
		FVector PawnLocation = It->GetActorLocation();
		PawnLocation.Z = OutLocation.Z;

		if (FVector::Dist(OutLocation, PawnLocation) < SafeStrikeDistance)
		{
			const FVector Away = (OutLocation - PawnLocation).GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);
			OutLocation = PawnLocation + Away * SafeStrikeDistance;
		}
	}

	return true;
}

void ASL_Thunderstorm::PlayThunder()
{
	if (ThunderSounds.Num() == 0) return;

	int32 SoundIndex = FMath::RandRange(0, ThunderSounds.Num() - 1);

	if (ThunderSounds.Num() > 1 && SoundIndex == LastSoundIndex)
	{
		SoundIndex = (SoundIndex + 1) % ThunderSounds.Num();
	}

	LastSoundIndex = SoundIndex;

	if (USoundBase* Sound = ThunderSounds[SoundIndex])
	{
		ThunderAudio->SetSound(Sound);
		ThunderAudio->SetVolumeMultiplier(ThunderVolume);
		ThunderAudio->Play();
	}
}