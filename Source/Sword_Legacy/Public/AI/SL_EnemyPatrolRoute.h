#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SL_EnemyPatrolRoute.generated.h"

class UBoxComponent;
class USplineComponent;

// Patrol path for one enemy, plus the region that starts that enemy's combat.
UCLASS(meta = (DisplayName = "Enemy Patrol Route"))
class SWORD_LEGACY_API ASL_EnemyPatrolRoute : public AActor
{
	GENERATED_BODY()

public:
	ASL_EnemyPatrolRoute();

	// Path
	bool HasPatrolPath() const;
	TArray<FVector> GetPatrolPoints() const;

	// Aggro
	bool IsPlayerInsideRegion() const;

protected:
	// ~ Begin AActor Interface
	virtual void BeginPlay() override;
	// ~ End AActor Interface

private:
	// Aggro
	void AlertPatrollingEnemies();

	bool bRegionAlerted = false;

	UFUNCTION()
	void OnAggroRegionBeginOverlap(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult
	);

	// Path
	UPROPERTY(EditAnywhere, Category = "Patrol")
	bool bLoopPath = false;

	UPROPERTY(EditAnywhere, Category = "Patrol", meta = (ClampMin = "0.0", Units = "s"))
	float WaitAtPointSeconds = 1.f;

	UPROPERTY(VisibleAnywhere, Category = "Patrol")
	TObjectPtr<USplineComponent> PatrolSpline;

	// Aggro
	UPROPERTY(VisibleAnywhere, Category = "Patrol")
	TObjectPtr<UBoxComponent> AggroRegion;

public:
	FORCEINLINE bool ShouldLoopPath() const { return bLoopPath; }
	FORCEINLINE float GetWaitAtPointSeconds() const { return WaitAtPointSeconds; }
};