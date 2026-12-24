#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SL_LevelPortal.generated.h"

class UBoxComponent;
class UPointLightComponent;
class UPrimitiveComponent;
class USceneComponent;
class UStaticMeshComponent;
struct FHitResult;

// Sealed doorway at the end of a progression map. It opens after the level is cleared, and walking in loads the next level.
UCLASS(meta = (DisplayName = "Level Portal"))
class SWORD_LEGACY_API ASL_LevelPortal : public AActor
{
	GENERATED_BODY()

public:
	ASL_LevelPortal();

	void OpenPortal();

protected:
	// ~ Begin AActor Interface
	virtual void BeginPlay() override;
	// ~ End AActor Interface

private:
	// Seal
	void ApplySealedState();
	void ApplyOpenState();

	// Travel
	void TravelToNextLevel();

	UFUNCTION()
	void OnPortalOverlap(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult
	);

	bool bPortalOpen = false;
	bool bTravelStarted = false;

	UPROPERTY(VisibleAnywhere, Category = "Portal")
	TObjectPtr<USceneComponent> PortalRoot;

	UPROPERTY(VisibleAnywhere, Category = "Portal")
	TObjectPtr<UBoxComponent> PortalTrigger;

	UPROPERTY(VisibleAnywhere, Category = "Portal")
	TObjectPtr<UStaticMeshComponent> PortalSeal;

	UPROPERTY(VisibleAnywhere, Category = "Portal")
	TObjectPtr<UPointLightComponent> PortalLight;

	UPROPERTY(EditAnywhere, Category = "Portal", meta = (ClampMin = "0.0"))
	float SealedLightIntensity = 400.f;

	UPROPERTY(EditAnywhere, Category = "Portal", meta = (ClampMin = "0.0"))
	float OpenLightIntensity = 1800.f;

public:
	FORCEINLINE bool IsPortalOpen() const { return bPortalOpen; }
};