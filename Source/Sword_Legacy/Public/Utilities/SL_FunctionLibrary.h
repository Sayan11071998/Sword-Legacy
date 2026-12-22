#pragma once

#include "CoreMinimal.h"
#include "GameplayEffectTypes.h"
#include "GameplayTagContainer.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "PawnTypes/SL_PawnEnumTypes.h"
#include "SL_FunctionLibrary.generated.h"

class USL_Widget_Activatable_Base;
struct FScalableFloat;
class USL_PawnCombatComponent;
class USL_AbilitySystemComponent;
class UWorld;

UCLASS()
class SWORD_LEGACY_API USL_FunctionLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
	
public:
	// Ability System
	static TObjectPtr<USL_AbilitySystemComponent> NativeGetASCFromActor(TObjectPtr<AActor> InActor);
	static bool NativeDoesActorHaveTag(TObjectPtr<AActor> InActor, FGameplayTag TagToCheck);
	static TObjectPtr<USL_PawnCombatComponent> NativeGetPawnCombatComponentFromActor(TObjectPtr<AActor> InActor);
	static bool NotifyEnemyBlockedAttack(AActor* InAttacker, AActor* InDefender);
	static bool NotifyPlayerOfPerfectEvade(AActor* InDefender, AActor* InAttacker);
	
	// Maps Options difficulty (Easy/Normal/Hard/Very Hard) to GAS ability level 1-4.
	static int32 GetCurrentGameDifficultyAbilityLevel();
	
	// Gameplay Tags
	UFUNCTION(BlueprintCallable, Category = "Pawn|Function Library")
	static void AddGameplayTagToActorIfNone(AActor* InActor, FGameplayTag TagToAdd);
	
	UFUNCTION(BlueprintCallable, Category = "Pawn|Function Library")
	static void RemoveGameplayTagFromActorIfFound(AActor* InActor, FGameplayTag TagToRemove);
	
	UFUNCTION(BlueprintCallable, Category = "Pawn|Function Library", meta = (DisplayName = "Does Actor Have Tag", ExpandEnumAsExecs = "OutConfirmType"))
	static void BP_DoesActorHaveTag(AActor* InActor, FGameplayTag TagToCheck, ESL_ConfirmType& OutConfirmType);
	
	UFUNCTION(BlueprintCallable, Category = "Pawn|Function Library", meta = (DisplayName = "Get Pawn Combat Component From Actor", ExpandEnumAsExecs = "OutValidType"))
	static  USL_PawnCombatComponent* BP_GetPawnCombatComponentFromActor(AActor* InActor, ESL_ValidType& OutValidType);
	
	// Combat Queries
	UFUNCTION(BlueprintPure, Category = "Pawn|Function Library")
	static bool IsTargetPawnHostile(APawn* QueryPawn, APawn* TargetPawn);
	
	UFUNCTION(BlueprintPure, Category = "Pawn|Function Library", meta = (CompactNodeTitle = "Get Value At Level"))
	static float GetScalableFloatValueAtLevel(const FScalableFloat& InScalableFloat, float InLevel = 1.f);
	
	UFUNCTION(BlueprintPure, Category = "Pawn|Function Library")
	static FGameplayTag ComputeHitReactDirectionTag(
		AActor* InAttacker,
		AActor* InVictim,
		float& OutAngleDifference,
		float FrontArcHalfAngle = 45.f,
		float SideArcBoundaryAngle = 135.f
	);
	
	UFUNCTION(BlueprintPure, Category = "Pawn|Function Library")
	static bool IsValidBlock(AActor* InAttacker, AActor* InDefender, float BlockFacingDotThreshold = -0.1f);

	UFUNCTION(BlueprintPure, Category = "Pawn|Function Library")
	static bool IsEnemyBlockingAttack(AActor* InAttacker, AActor* InDefender);
	
	UFUNCTION(BlueprintCallable, Category = "Pawn|Function Library")
	static bool ApplyGameplayEffectSpecHandleToTargetActor(AActor* InInstigator, AActor* InTargetActor, const FGameplayEffectSpecHandle& InSpecHandle);
	
	UFUNCTION(BlueprintCallable, Category = "Pawn|Function Library", meta = (Latent, WorldContext = "WorldContextObject", LatentInfo = "LatentInfo", ExpandEnumAsExecs = "CountdownInput|CountdownOutput", TotalTime = "1.0", UpdateInterval = "0.1"))
	static void CountDown(const UObject* WorldContextObject, float TotalTime, float UpdateInterval, float& OutRemainingTime, ESL_CountDownActionInput CountdownInput, UPARAM(DisplayName = "Output") ESL_CountDownActionOutput& CountdownOutput, FLatentActionInfo LatentInfo);

	// UI
	UFUNCTION(BlueprintPure, Category = "Pawn|Function Library")
	static TSoftClassPtr<USL_Widget_Activatable_Base> GetGameSoftWidgetClassByTag(UPARAM(meta = (Categories = "UI.Widget")) FGameplayTag InWidgetTag);
	
	UFUNCTION(BlueprintPure, Category = "Pawn|Function Library")
	static TSoftObjectPtr<UTexture2D> GetOptionsSoftImageByTag(UPARAM(meta = (Categories = "UI.Image")) FGameplayTag InImageTag);
	
	UFUNCTION(BlueprintPure, Category = "UI|Credits")
	static FString GetCreditsDisplayString();

	// Loading Screen
	UFUNCTION(BlueprintCallable, Category = "Loading Screen", meta = (WorldContext = "WorldContextObject"))
	static void OpenLevelWithLoadingScreen(const UObject* WorldContextObject, const TSoftObjectPtr<UWorld> Level, bool bAbsolute = true, FString Options = TEXT(""));

	UFUNCTION(BlueprintCallable, Category = "Loading Screen", meta = (WorldContext = "WorldContextObject"))
	static void OpenLevelByNameWithLoadingScreen(const UObject* WorldContextObject, FName LevelName, bool bAbsolute = true, FString Options = TEXT(""));

	UFUNCTION(BlueprintPure, Category = "Loading Screen")
	static TSoftObjectPtr<UWorld> GetGameLevelByTag(UPARAM(meta = (Categories = "Game.Level")) FGameplayTag InLevelTag);

	UFUNCTION(BlueprintPure, Category = "Pawn|Function Library", meta = (WorldContext = "WorldContextObject"))
	static bool IsCurrentLevelByTag(const UObject* WorldContextObject, UPARAM(meta = (Categories = "Game.Level")) FGameplayTag InLevelTag);

	UFUNCTION(BlueprintPure, Category = "Loading Screen", meta = (WorldContext = "WorldContextObject"))
	static bool GetNextProgressionLevelTag(const UObject* WorldContextObject, FGameplayTag& OutNextLevelTag);

	UFUNCTION(BlueprintCallable, Category = "Pawn|Function Library", meta = (WorldContext = "WorldContextObject"))
	static void OpenLevelByTagWithLoadingScreen(const UObject* WorldContextObject, UPARAM(meta = (Categories = "Game.Level")) FGameplayTag InLevelTag, bool bAbsolute = true, FString Options = TEXT(""));
};