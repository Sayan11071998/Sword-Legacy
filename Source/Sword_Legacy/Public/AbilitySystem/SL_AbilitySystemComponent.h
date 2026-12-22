#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemComponent.h"
#include "PawnTypes/SL_PawnStructTypes.h"
#include "SL_AbilitySystemComponent.generated.h"

class USL_PlayerGameplayAbility;

UCLASS()
class SWORD_LEGACY_API USL_AbilitySystemComponent : public UAbilitySystemComponent
{
	GENERATED_BODY()
	
public:
	// Input
	void OnAbilityInputPressed(const FGameplayTag& InInputTag);
	void OnAbilityInputReleased(const FGameplayTag& InInputTag);
	
	// Granted Abilities
	void SetGrantedAbilityLevels(int32 NewLevel);
	
	UFUNCTION(BlueprintCallable, Category = "Pawn|Ability", meta = (ApplyLevel = "1"))
	void GrantPlayerWeaponAbilities(
		const TArray<FSL_PlayerAbilitySet>& InDefaultWeaponAbilities,
		const TArray<FSL_PlayerSpecialAbilitySet>& InSpecialWeaponAbilities,
		const TArray<TSubclassOf<USL_PlayerGameplayAbility>>& InReactiveWeaponAbilities,
		int32 ApplyLevel,
		TArray<FGameplayAbilitySpecHandle>& OutGrantedAbilitySpecHandles	
	);
	
	UFUNCTION(BlueprintCallable, Category = "Pawn|Ability")
	void RemoveGrantedPlayerWeaponAbilities(UPARAM(ref) TArray<FGameplayAbilitySpecHandle>& InSpecHandlesToRemove);
	
	UFUNCTION(BlueprintCallable, Category = "Pawn|Ability")
	bool TryActivateAbilityByTag(FGameplayTag AbilityTagToActivate, bool bPickRandomMatchingAbility = false);
};