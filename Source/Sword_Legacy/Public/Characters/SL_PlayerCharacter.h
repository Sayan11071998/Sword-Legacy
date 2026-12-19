#pragma once

#include "CoreMinimal.h"
#include "Cameras/SL_CameraTypes.h"
#include "Characters/SL_BaseCharacter.h"
#include "GameplayTagContainer.h"
#include "Interfaces/SL_AnimNotifyTagReceiverInterface.h"
#include "SL_PlayerCharacter.generated.h"

class UGameplayCameraComponent;
class UInputAction;
class USL_PlayerUIComponent;
struct FInputActionValue;
class USL_DataAsset_InputConfig;
class UCameraComponent;
class USpringArmComponent;
class USL_PlayerCombatComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FSL_OnCameraActionStatesChanged);

UCLASS()
class SWORD_LEGACY_API ASL_PlayerCharacter : public ASL_BaseCharacter, public ISL_AnimNotifyTagReceiverInterface
{
	GENERATED_BODY()
	
public:
	ASL_PlayerCharacter();
	
	// ~ Begin ACharacter Interface
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	// ~ End ACharacter Interface
	
	// ~ Begin APawn Interface
	virtual void PossessedBy(AController* NewController) override;
	// ~ End APawn Interface

	// Camera
	void ApplyCameraDistanceMultiplier(float InMultiplier);

	void AddCameraActionState(const FGameplayTag& InActionState);
	void RemoveCameraActionState(const FGameplayTag& InActionState);

	void SetFixedCombatCamera(const FVector& CameraLocation, const FVector& LookAtLocation);
	void CaptureFixedCombatCamera();
	void SetFixedCombatCameraLookAt(const FVector& LookAtLocation);
	void ClearFixedCombatCamera();

	virtual void OnAnimNotifyAddGameplayTags_Implementation(const FGameplayTagContainer& GameplayTags) override;
	virtual void OnAnimNotifyRemoveGameplayTags_Implementation(const FGameplayTagContainer& GameplayTags) override;
	
	TObjectPtr<UInputAction> GetNativeInputActionByTag(const FGameplayTag& InInputTag) const;
	
	// ~ Begin ISL_PawnCombatInterface Interface
	virtual TObjectPtr<USL_PawnCombatComponent> GetPawnCombatComponent() const override;
	// ~ End ISL_PawnCombatInterface Interface
	
	// ~ Begin ISL_PawnUIInterface Interface
	virtual TObjectPtr<USL_PawnUIComponent> GetPawnUIComponent() const override;
	virtual TObjectPtr<USL_PlayerUIComponent> GetPlayerUIComponent() const override;
	// ~ End ISL_PawnUIInterface Interface

	// Lock → melee assist → cone soft-lock. Used by soft framing and live combat camera shots
	TObjectPtr<AActor> FindCombatCameraFocusTarget() const;

	UPROPERTY(BlueprintAssignable, Category = "Camera")
	FSL_OnCameraActionStatesChanged OnCameraActionStatesChanged;

	UFUNCTION(BlueprintPure, Category = "Camera")
	FSL_CameraChooserContext MakeCameraChooserContext() const;
	
private:
#pragma region Components
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USpringArmComponent> CameraBoom;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UCameraComponent> FollowCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UGameplayCameraComponent> GameplayCamera;

	UPROPERTY(BlueprintReadOnly, Category = "Camera", meta = (AllowPrivateAccess = "true"))
	FGameplayTagContainer ActionStates;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USL_PlayerCombatComponent> PlayerCombatComponent;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "UI", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USL_PlayerUIComponent> PlayerUIComponent;

	bool bHasFixedCombatCamera = false;
	bool bHasFixedCombatCameraLookAt = false;

	FTransform FixedCombatCameraTransform = FTransform::Identity;
	FVector FixedCombatCameraLookAt = FVector::ZeroVector;
	
#pragma endregion
	
#pragma region Input
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CharacterData", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USL_DataAsset_InputConfig> InputConfigDataAsset;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CharacterData", meta = (AllowPrivateAccess = "true"))
	float MaxWalkSpeed = 200.f;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CharacterData", meta = (AllowPrivateAccess = "true"))
	float MaxSprintSpeed = 500.f;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CharacterData", meta = (AllowPrivateAccess = "true"))
	int32 DefaultInputMappingPriority = 0;
	
	UPROPERTY()
	FVector2D SwitchDirection = FVector2D::ZeroVector;
	
	void Input_Move(const FInputActionValue& InputActionValue);
	void Input_Look(const FInputActionValue& InputActionValue);
	
	void Input_SprintStarted(const FInputActionValue& InputActionValue);
	void Input_SprintCompleted(const FInputActionValue& InputActionValue);
	
	void Input_SwitchTargetTriggered(const FInputActionValue& InputActionValue);
	void Input_SwitchTargetCompleted(const FInputActionValue& InputActionValue);
	
	void Input_PickupStonesStarted(const FInputActionValue& InputActionValue);
	void Input_Pause(const FInputActionValue& InputActionValue);
	
	void Input_AbilityInputPressed(FGameplayTag InInputTag);
	void Input_AbilityInputRelease(FGameplayTag InInputTag);

	void OnBlockingTagChanged(const FGameplayTag Tag, int32 NewCount);

	// Idle / Moving / Sprinting for the Action State camera director. Only one is active.
	void UpdateCameraLocomotionActionState();

	// Soft yaw/pitch bias toward a combat focus while attacking. Player look always wins after input.
	void UpdateSoftCombatCameraFraming(float DeltaSeconds);
	bool ShouldApplySoftCombatCameraFraming() const;
	AActor* FindSoftCombatCameraFocusTarget() const;

	UPROPERTY(EditDefaultsOnly, Category = "Camera|Locomotion", meta = (ClampMin = "0"))
	float CameraMovingSpeedThreshold = 10.f;

	UPROPERTY(EditDefaultsOnly, Category = "Camera|Soft Framing")
	bool bEnableSoftCombatCameraFraming = true;

	UPROPERTY(EditDefaultsOnly, Category = "Camera|Soft Framing", meta = (ClampMin = "0"))
	float SoftCombatFramingYawSpeed = 100.f;

	UPROPERTY(EditDefaultsOnly, Category = "Camera|Soft Framing", meta = (ClampMin = "0"))
	float SoftCombatFramingPitchSpeed = 45.f;

	UPROPERTY(EditDefaultsOnly, Category = "Camera|Soft Framing", meta = (ClampMin = "0"))
	float SoftCombatFramingInputCooldown = 0.55f;

	UPROPERTY(EditDefaultsOnly, Category = "Camera|Soft Framing", meta = (ClampMin = "50"))
	float SoftCombatFramingRange = 650.f;

	UPROPERTY(EditDefaultsOnly, Category = "Camera|Soft Framing", meta = (ClampMin = "0", ClampMax = "180"))
	float SoftCombatFramingHalfAngle = 80.f;

	UPROPERTY(EditDefaultsOnly, Category = "Camera|Soft Framing")
	float SoftCombatFramingLookAtHeight = 70.f;

	bool bWantsToSprint = false;
	FGameplayTag ActiveCameraLocomotionState;
	float LastSoftCombatFramingLookInputTime = -1000.f;

	int32 MeleeComboCount = 1;
	
#pragma endregion
	
public:
	FORCEINLINE TObjectPtr<USL_PlayerCombatComponent> GetPlayerCombatComponent() const { return PlayerCombatComponent; }
	FORCEINLINE bool HasFixedCombatCamera() const { return bHasFixedCombatCamera; }
	FORCEINLINE bool HasFixedCombatCameraLookAt() const { return bHasFixedCombatCameraLookAt; }
	FORCEINLINE const FTransform& GetFixedCombatCameraTransform() const { return FixedCombatCameraTransform; }
	FORCEINLINE const FVector& GetFixedCombatCameraLookAt() const { return FixedCombatCameraLookAt; }
	FORCEINLINE const FGameplayTagContainer& GetCameraActionStates() const { return ActionStates; }
	FORCEINLINE int32 GetMeleeComboCount() const { return MeleeComboCount; }
	FORCEINLINE void SetMeleeComboCount(int32 InComboCount) { MeleeComboCount = InComboCount; }
};