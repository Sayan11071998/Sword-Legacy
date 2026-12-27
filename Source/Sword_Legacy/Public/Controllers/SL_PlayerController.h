#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "GenericTeamAgentInterface.h"
#include "Interfaces/SL_LoadingScreenInterface.h"
#include "SL_PlayerController.generated.h"

class UInputComponent;
class USL_Widget_Activatable_Base;
class USL_Widget_PrimaryLayout;

UCLASS()
class SWORD_LEGACY_API ASL_PlayerController : public APlayerController, public IGenericTeamAgentInterface, public ISL_LoadingScreenInterface
{
	GENERATED_BODY()
	
public:
	ASL_PlayerController();
	
	// ~ Begin IGenericTeamAgentInterface Interface
	virtual FGenericTeamId GetGenericTeamId() const override;
	// ~ End IGenericTeamAgentInterface Interface

	// Lose And Ending
	void ShowGameLoseScreen();
	void ShowGameEnding();
	void ShowEndingCredits(TObjectPtr<USL_Widget_Activatable_Base> ThankYouScreen);
	void ShowEndingPressAnyKey(TObjectPtr<USL_Widget_Activatable_Base> CreditScreen);
	
	// Pause
	void ToggleGamePause();
	
	void EndGamePause();
	
	// Input
	void ApplyGameplayInputConfig();
	
protected:
	// ~ Begin APlayerController Interface
	virtual void SpawnPlayerCameraManager() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void OnPossess(APawn* aPawn) override;
	virtual void BuildInputStack(TArray<UInputComponent*>& InputStack) override;
	// ~ End APlayerController Interface

	// ~ Begin ISL_LoadingScreenInterface
	virtual void OnLoadingScreenActivated_Implementation() override;
	virtual void OnLoadingScreenDeactivated_Implementation() override;
	// ~ End ISL_LoadingScreenInterface

	void SetViewTargetToDefaultCamera();

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<USL_Widget_PrimaryLayout> PrimaryLayoutWidgetClass;

	UPROPERTY(EditDefaultsOnly, Category = "Camera")
	FName DefaultCameraActorTag = FName(TEXT("Default"));
	
private:
	// UI Setup
	void SetupFrontendUI();
	void SetupGameplayUI();
	void EnsurePrimaryLayoutCreated();

	FGenericTeamId PlayerTeamID;
	
	bool bHasHandledLoadingScreenDeactivation = false;
	bool bIsGamePaused = false;
};