#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Components/SL_PawnExtensionComponentBase.h"
#include "PawnTypes/SL_PawnEnumTypes.h"
#include "SL_PawnCombatComponent.generated.h"

struct FGameplayTag;
class ASL_WeaponBase;
class UBoxComponent;

UCLASS()
class SWORD_LEGACY_API USL_PawnCombatComponent : public USL_PawnExtensionComponentBase
{
	GENERATED_BODY()
	
public:
	USL_PawnCombatComponent();

	// ~ Begin UActorComponent Interface
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	// ~ End UActorComponent Interface

	// Hit
	virtual void OnHitTargetActor(AActor* HitActor);
	virtual void OnWeaponPulledFromTargetActor(AActor* InteractedActor);
	
	UFUNCTION(BlueprintCallable, Category = "Pawn|Combat")
	void RegisterSpawnedWeapon(FGameplayTag InWeaponTagToRegister, ASL_WeaponBase* InWeaponToRegister, bool bRegisterAsEquippedWeapon = false);
	
	UFUNCTION(BlueprintCallable, Category = "Pawn|Combat")
	ASL_WeaponBase* GetCharacterCarriedWeaponByTag(FGameplayTag InWeaponTagToGet) const;
	
	UFUNCTION(BlueprintCallable, Category = "Pawn|Combat")
	ASL_WeaponBase* GetCharacterCurrentEquippedWeapon() const;
	
	UFUNCTION(BlueprintCallable, Category = "Pawn|Combat")
	void ToggleWeaponCollision(bool bShouldEnable, ESL_ToggleDamageType ToggleDamageType = ESL_ToggleDamageType::CurrentEquippedWeapon);

	UFUNCTION(BlueprintPure, Category = "Pawn|Combat")
	virtual bool IsMeleeHitWindowActive() const;
	
	UPROPERTY(BlueprintReadWrite, Category = "Pawn|Combat")
	FGameplayTag CurrentEquippedWeaponTag;
	
protected:
	// Collision
	virtual void ToggleCurrentEquippedWeaponCollision(bool bShouldEnable);
	virtual void ToggleBodyCollisionBoxCollision(bool bShouldEnable, ESL_ToggleDamageType ToggleDamageType);

	// Melee Trace
	void SweepCollisionBox(UBoxComponent* CollisionBox, bool& bHasLastTransform, FTransform& LastTransform);
	void CollectAlreadyOverlappingHits(UBoxComponent* CollisionBox);

	bool bWeaponCollisionActive = false;
	bool bHasLastWeaponTraceTransform = false;
	FTransform LastWeaponTraceTransform = FTransform::Identity;
	
	UPROPERTY()
	TArray<TObjectPtr<AActor>> OverlappedActors;
	
private:
	UPROPERTY()
	TMap<FGameplayTag, ASL_WeaponBase*> CharacterCarriedWeaponMap;
};