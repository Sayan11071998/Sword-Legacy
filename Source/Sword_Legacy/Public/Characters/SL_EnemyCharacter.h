#pragma once

#include "CoreMinimal.h"
#include "Characters/SL_BaseCharacter.h"
#include "Engine/EngineTypes.h"
#include "Components/TimelineComponent.h"
#include "Interfaces/SL_EnemyDeathInterface.h"
#include "SL_EnemyCharacter.generated.h"

class UBoxComponent;
class UWidgetComponent;
class USL_EnemyUIComponent;
class USL_EnemyCombatComponent;
class UAnimMontage;
class ASL_EnemyPatrolRoute;

UCLASS()
class SWORD_LEGACY_API ASL_EnemyCharacter : public ASL_BaseCharacter, public ISL_EnemyDeathInterface
{
	GENERATED_BODY()
	
public:
	ASL_EnemyCharacter();
	
	// ~ Begin ACharacter Interface
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaTime) override;
	// ~ End ACharacter Interface
	
	// ~ Begin ISL_PawnCombatInterface Interface
	virtual TObjectPtr<USL_PawnCombatComponent> GetPawnCombatComponent() const override;
	// ~ End ISL_PawnCombatInterface Interface
	
	// ~ Begin ISL_EnemyDeathInterface Interface
	virtual void OnEnemyDied_Implementation(const TSoftObjectPtr<UNiagaraSystem>& InSoftNiagaraSystem) override;
	// ~ End ISL_EnemyDeathInterface Interface
	
	// ~ Begin ISL_PawnUIInterface Interface
	virtual TObjectPtr<USL_PawnUIComponent> GetPawnUIComponent() const override;
	virtual TObjectPtr<USL_EnemyUIComponent> GetEnemyUIComponent() const override;
	// ~ End ISL_PawnUIInterface Interface

	// Dissolve
	float GetSpawnedWeaponDissolveAmount() const;
	void ApplyDissolveAmount(float Amount);

	// Vanish
	void SetVanished(bool bInVanished);
	void BeginVisibleWindow(float Duration = 4.5f);

	// Defense
	bool WantsToBlockIncomingAttack(TObjectPtr<const AActor> Attacker) const;
	bool RespondToIncomingAttack(TObjectPtr<const AActor> Attacker);
	void MarkTookDamage();
	void ForceParryRebound(TObjectPtr<AActor> InstigatorActor);
	
protected:
	// ~ Begin APawn Interface
	virtual void PossessedBy(AController* NewController) override;
	// ~ End APawn Interface
	
	// ~ Begin UObject Interface
#if WITH_EDITOR
	virtual void PostEditChangeProperty( struct FPropertyChangedEvent& PropertyChangedEvent) override;
#endif
	// ~ End UObject Interface
	
	UFUNCTION()
	virtual void OnBodyCollisionBoxBeginOverlap(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult		
	);
	
#pragma region Components
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat")
	TObjectPtr<USL_EnemyCombatComponent> EnemyCombatComponent;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat")
	TObjectPtr<UBoxComponent> LeftHandCollisionBox;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat")
	FName LeftHandCollisionBoxAttachBoneName;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat")
	TObjectPtr<UBoxComponent> RightHandCollisionBox;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat")
	FName RightHandCollisionBoxAttachBoneName;

	// Defense
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Defense", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float BlockChance = 0.5f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Defense", meta = (ClampMin = "0.0"))
	float DefenseDistance = 250.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Defense", meta = (ClampMin = "0.0", Units = "s"))
	float DamageMarkWindowSeconds = 2.5f;
	
	// Patrol
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Patrol")
	TObjectPtr<ASL_EnemyPatrolRoute> PatrolRoute;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "UI")
	TObjectPtr<USL_EnemyUIComponent> EnemyUIComponent;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "UI")
	TObjectPtr<UWidgetComponent> EnemyHealthWidgetComponent;
	
#pragma endregion
	
#pragma region DissolveEffect
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CharacterData")
	TObjectPtr<UCurveFloat> DissolveCurve;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CharacterData")
	TObjectPtr<UCurveFloat> EntryRestoreCurve;
    
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CharacterData")
	float TotalDissolveTime = 6.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CharacterData")
	float TotalEntryRestoreTime = 2.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CharacterData")
	TArray<TObjectPtr<UAnimMontage>> EntryMontagesToPlay;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CharacterData")
	FName LeftWeaponBoneName = FName(TEXT("weapon_l"));

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CharacterData")
	FName DissolveParameterName = FName(TEXT("DissolveAmount"));

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CharacterData")
	FName DissolveEdgeColorName = FName(TEXT("DissolveEdgeColor"));

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CharacterData")
	FName DissolveNiagaraParticleColorName = FName(TEXT("DissolveParticleColor"));
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CharacterData", meta = (AllowPrivateAccess = "true"))
	float DestroyDelayWhenNoStoneSpawn = 0.5f;
	
#pragma endregion
	
private:
	// Startup
	void InitEnemyStartupData();

	// Parry Rebound
	void ReleaseParryReboundLock();

	// Vanish
	void EndVisibleWindow();
	
	// Startup
	TSharedPtr<struct FStreamableHandle> StartupDataStreamableHandle;

	// Dissolve
	FTimeline DissolveTimeline;
	FTimeline EntryRestoreTimeline;
	float CurrentEntryDissolveAmount = 1.f;
	bool bEntryRestoreFinished = false;

	// Parry Rebound
	FTimerHandle ParryReboundLockTimer;
	float NextDamageMarkTime = 0.f;

	// Vanish
	bool bIsVanished = false;
	bool bHasSavedCapsuleCollision = false;
	ECollisionEnabled::Type SavedCapsuleCollision = ECollisionEnabled::QueryAndPhysics;
	FTimerHandle VisibleWindowTimer;

	// Dissolve
	UFUNCTION()
	void HandleDissolveUpdate(float Value);
    
	UFUNCTION()
	void HandleDissolveFinished();

	UFUNCTION()
	void HandleEntryRestoreUpdate(float Value);

	UFUNCTION()
	void HandleEntryRestoreFinished();
	
public:
	FORCEINLINE TObjectPtr<ASL_EnemyPatrolRoute> GetPatrolRoute() const { return PatrolRoute; }
	FORCEINLINE bool IsVanished() const { return bIsVanished; }
	FORCEINLINE TObjectPtr<USL_EnemyCombatComponent> GetEnemyCombatComponent() const { return EnemyCombatComponent; }
	FORCEINLINE TObjectPtr<UBoxComponent> GetLeftHandCollisionBox() const { return LeftHandCollisionBox; }
	FORCEINLINE TObjectPtr<UBoxComponent> GetRightHandCollisionBox() const { return RightHandCollisionBox; }
};