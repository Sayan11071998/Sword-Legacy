#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SL_Thunderstorm.generated.h"

class ADirectionalLight;
class AStaticMeshActor;
class UAudioComponent;
class UMaterialInstanceDynamic;
class USceneComponent;
class USoundBase;

// Flashes lightning across the sky and plays thunder after each strike.
UCLASS(meta = (DisplayName = "Thunderstorm"))
class SWORD_LEGACY_API ASL_Thunderstorm : public AActor
{
	GENERATED_BODY()

public:
	ASL_Thunderstorm();

protected:
	// ~ Begin AActor Interface
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	// ~ End AActor Interface

private:
	// Storm
	void StartStorm();
	void ScheduleStrike(float Delay);
	void Strike();
	void UpdateFlash();
	void EndFlash();
	void PlayThunder();

	// Strike Placement
	void MoveBoltIntoView();
	bool FindStrikeLocation(FVector& OutLocation) const;

	float FlashTime = 0.f;
	float BaseLightIntensity = 0.f;
	FLinearColor BaseLightColor = FLinearColor::White;

	int32 CurrentBoltIndex = INDEX_NONE;
	int32 LastSoundIndex = INDEX_NONE;

	FTimerHandle StrikeTimer;
	FTimerHandle ThunderTimer;

	UPROPERTY(VisibleAnywhere, Category = "Thunderstorm")
	TObjectPtr<USceneComponent> StormRoot;

	UPROPERTY(VisibleAnywhere, Category = "Thunderstorm")
	TObjectPtr<UAudioComponent> ThunderAudio;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> SkyMaterial;

	UPROPERTY(EditInstanceOnly, Category = "Thunderstorm")
	TObjectPtr<AStaticMeshActor> Sky;

	UPROPERTY(EditInstanceOnly, Category = "Thunderstorm")
	TArray<TObjectPtr<AActor>> LightningBolts;

	UPROPERTY(EditInstanceOnly, Category = "Thunderstorm")
	TObjectPtr<ADirectionalLight> FlashLight;

	UPROPERTY(EditAnywhere, Category = "Thunderstorm|Timing", meta = (ClampMin = "0.1", Units = "s"))
	float FirstStrikeDelay = 2.5f;

	UPROPERTY(EditAnywhere, Category = "Thunderstorm|Timing", meta = (ClampMin = "0.5", Units = "s"))
	float MinStrikeInterval = 5.f;

	UPROPERTY(EditAnywhere, Category = "Thunderstorm|Timing", meta = (ClampMin = "0.5", Units = "s"))
	float MaxStrikeInterval = 9.f;

	UPROPERTY(EditAnywhere, Category = "Thunderstorm|Timing", meta = (ClampMin = "0.1", Units = "s"))
	float FlashDuration = 0.6f;

	UPROPERTY(EditAnywhere, Category = "Thunderstorm|Flash", meta = (ClampMin = "0.0"))
	float FlashIntensity = 5.f;

	UPROPERTY(EditAnywhere, Category = "Thunderstorm|Flash")
	FLinearColor FlashColor = FLinearColor(1.f, 0.55f, 0.48f);

	UPROPERTY(EditAnywhere, Category = "Thunderstorm|Flash")
	FName SkyFlashParameter = TEXT("LightningFlash");

	// Part of the screen a bolt lands in, from the top left (0, 0) to the bottom right (1, 1)
	UPROPERTY(EditAnywhere, Category = "Thunderstorm|Strike", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	FVector2D StrikeScreenMin = FVector2D(0.2f, 0.25f);

	UPROPERTY(EditAnywhere, Category = "Thunderstorm|Strike", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	FVector2D StrikeScreenMax = FVector2D(0.8f, 0.5f);

	// Bolts land on the ground within this distance of the storm actor
	UPROPERTY(EditAnywhere, Category = "Thunderstorm|Strike", meta = (ClampMin = "0.0", Units = "cm"))
	float StrikeRadius = 1350.f;

	// Bolts keep this far away from characters
	UPROPERTY(EditAnywhere, Category = "Thunderstorm|Strike", meta = (ClampMin = "0.0", Units = "cm"))
	float SafeStrikeDistance = 250.f;

	UPROPERTY(EditAnywhere, Category = "Thunderstorm|Sound")
	TArray<TObjectPtr<USoundBase>> ThunderSounds;

	UPROPERTY(EditAnywhere, Category = "Thunderstorm|Sound", meta = (ClampMin = "0.0"))
	float ThunderVolume = 0.8f;

	UPROPERTY(EditAnywhere, Category = "Thunderstorm|Sound", meta = (ClampMin = "0.0", Units = "s"))
	float MinThunderDelay = 0.3f;

	UPROPERTY(EditAnywhere, Category = "Thunderstorm|Sound", meta = (ClampMin = "0.0", Units = "s"))
	float MaxThunderDelay = 1.1f;
};