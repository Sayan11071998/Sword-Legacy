#include "Characters/SL_PlayerCharacter.h"
#include "EnhancedInputSubsystems.h"
#include "UserSettings/EnhancedInputUserSettings.h"
#include "AbilitySystem/SL_AbilitySystemComponent.h"
#include "Components/CapsuleComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/GameplayCameraComponent.h"
#include "Components/Combat/SL_PlayerCombatComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Input/SL_EnhancedInputComponent.h"
#include "Input/SL_DataAsset_InputConfig.h"
#include "GameplayTags/SL_GameplayTags.h"
#include "DataAssets/StartupData/SL_DataAsset_StartupData_Player.h"
#include "Components/UI/SL_PlayerUIComponent.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "Utilities/SL_FunctionLibrary.h"
#include "Controllers/SL_PlayerController.h"
#include "Settings/SL_GameUserSettings.h"

namespace
{
	constexpr float DefaultCameraArmLength = 200.f;
}

ASL_PlayerCharacter::ASL_PlayerCharacter()
{
	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.f);
	
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;
	
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(GetRootComponent());
	CameraBoom->TargetArmLength = DefaultCameraArmLength;
	CameraBoom->SocketOffset = FVector(0.f, 55.f, 65.f);
	CameraBoom->bUsePawnControlRotation = true;
	
	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	GameplayCamera = CreateDefaultSubobject<UGameplayCameraComponent>(TEXT("GameplayCamera"));
	GameplayCamera->SetupAttachment(GetRootComponent());
	GameplayCamera->SetAutoActivate(false);
	
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.f, 500.f, 0.f);
	GetCharacterMovement()->MaxWalkSpeed = MaxWalkSpeed;
	GetCharacterMovement()->BrakingDecelerationWalking = 2000.f;
	
	PlayerCombatComponent = CreateDefaultSubobject<USL_PlayerCombatComponent>(TEXT("PlayerCombatComponent"));
	PlayerUIComponent = CreateDefaultSubobject<USL_PlayerUIComponent>(TEXT("PlayerUIComponent"));
}

void ASL_PlayerCharacter::BeginPlay()
{
	Super::BeginPlay();

	UpdateCameraLocomotionActionState();
}

void ASL_PlayerCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	UpdateCameraLocomotionActionState();
}

void ASL_PlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	checkf(InputConfigDataAsset, TEXT("Forgot to Assign a Valid Data Asset as Input Config"));
	
	ULocalPlayer* LocalPlayer = GetController<APlayerController>()->GetLocalPlayer();
	
	UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LocalPlayer);
	check(Subsystem);

	if (InputConfigDataAsset->DefaultMappingContext)
	{
		if (UEnhancedInputUserSettings* UserSettings = Subsystem->GetUserSettings())
		{
			UserSettings->RegisterInputMappingContext(InputConfigDataAsset->DefaultMappingContext);
		}
	}
	
	Subsystem->AddMappingContext(InputConfigDataAsset->DefaultMappingContext, DefaultInputMappingPriority);
	USL_EnhancedInputComponent* EnhancedInputComponent = CastChecked<USL_EnhancedInputComponent>(PlayerInputComponent);
	
	EnhancedInputComponent->BindNativeInputAction(InputConfigDataAsset, SL_GameplayTags::InputTag_Move, ETriggerEvent::Triggered, this, &ASL_PlayerCharacter::Input_Move);
	EnhancedInputComponent->BindNativeInputAction(InputConfigDataAsset, SL_GameplayTags::InputTag_Look, ETriggerEvent::Triggered, this, &ASL_PlayerCharacter::Input_Look);

	EnhancedInputComponent->BindNativeInputAction(InputConfigDataAsset, SL_GameplayTags::InputTag_Sprint, ETriggerEvent::Triggered, this, &ASL_PlayerCharacter::Input_SprintStarted);
	EnhancedInputComponent->BindNativeInputAction(InputConfigDataAsset, SL_GameplayTags::InputTag_Sprint, ETriggerEvent::Completed, this, &ASL_PlayerCharacter::Input_SprintCompleted);
	
	EnhancedInputComponent->BindNativeInputAction(InputConfigDataAsset, SL_GameplayTags::InputTag_SwitchTarget, ETriggerEvent::Triggered, this, &ASL_PlayerCharacter::Input_SwitchTargetTriggered);
	EnhancedInputComponent->BindNativeInputAction(InputConfigDataAsset, SL_GameplayTags::InputTag_SwitchTarget, ETriggerEvent::Completed, this, &ASL_PlayerCharacter::Input_SwitchTargetCompleted);
	
	EnhancedInputComponent->BindNativeInputAction(InputConfigDataAsset, SL_GameplayTags::InputTag_Pickup_Stones, ETriggerEvent::Started, this, &ASL_PlayerCharacter::Input_PickupStonesStarted);
	EnhancedInputComponent->BindNativeInputAction(InputConfigDataAsset, SL_GameplayTags::InputTag_Pause, ETriggerEvent::Started, this, &ASL_PlayerCharacter::Input_Pause);

	EnhancedInputComponent->BindAbilityInputAction(InputConfigDataAsset, this, &ASL_PlayerCharacter::Input_AbilityInputPressed, &ASL_PlayerCharacter::Input_AbilityInputRelease);
}

void ASL_PlayerCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);
	
	if (!CharacterStartupData.IsNull())
	{
		if (USL_DataAsset_StartupData_Base* LoadedData = CharacterStartupData.LoadSynchronous())
		{
			LoadedData->GiveToAbilitySystemComponent(
				CharacterAbilitySystemComponent,
				USL_FunctionLibrary::GetCurrentGameDifficultyAbilityLevel()
			);
		}
	}

	if (const USL_GameUserSettings* GameUserSettings = USL_GameUserSettings::Get())
	{
		ApplyCameraDistanceMultiplier(GameUserSettings->GetCameraDistance());
	}

	if (USL_AbilitySystemComponent* AbilitySystemComponent = GetCharacterAbilitySystemComponent())
	{
		AbilitySystemComponent->RegisterGameplayTagEvent(
			SL_GameplayTags::Player_Status_Blocking,
			EGameplayTagEventType::NewOrRemoved
		).AddUObject(this, &ASL_PlayerCharacter::OnBlockingTagChanged);
	}
}

void ASL_PlayerCharacter::OnBlockingTagChanged(const FGameplayTag Tag, int32 NewCount)
{
	const bool bIsBlocking = NewCount > 0;
	const bool bIsTargetLocked = USL_FunctionLibrary::NativeDoesActorHaveTag(this, SL_GameplayTags::Player_Status_TargetLock);
	
	if (bIsTargetLocked) return;

	bUseControllerRotationYaw = bIsBlocking;

	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->bOrientRotationToMovement = !bIsBlocking;
	}
}

TObjectPtr<UInputAction> ASL_PlayerCharacter::GetNativeInputActionByTag(const FGameplayTag& InInputTag) const
{
	if (!InputConfigDataAsset) return nullptr;

	return InputConfigDataAsset->FindNativeInputActionByTag(InInputTag);
}

void ASL_PlayerCharacter::ApplyCameraDistanceMultiplier(float InMultiplier)
{
	if (!CameraBoom) return;

	CameraBoom->TargetArmLength = DefaultCameraArmLength * FMath::Clamp(InMultiplier, 0.7f, 1.4f);
}

FSL_CameraChooserContext ASL_PlayerCharacter::MakeCameraChooserContext() const
{
	FSL_CameraChooserContext Context;
	Context.ActionStates = ActionStates;

	return Context;
}

void ASL_PlayerCharacter::SetFixedCombatCamera(const FVector& CameraLocation, const FVector& LookAtLocation)
{
	const FRotator CameraRotation = (LookAtLocation - CameraLocation).Rotation();

	FixedCombatCameraTransform = FTransform(CameraRotation, CameraLocation);
	bHasFixedCombatCamera = true;
}

void ASL_PlayerCharacter::CaptureFixedCombatCamera()
{
	APlayerController* PlayerController = Cast<APlayerController>(GetController());
	APlayerCameraManager* CameraManager = PlayerController ? PlayerController->PlayerCameraManager : nullptr;

	if (!CameraManager) return;

	FixedCombatCameraTransform = FTransform(CameraManager->GetCameraRotation(), CameraManager->GetCameraLocation());
	bHasFixedCombatCamera = true;
}

void ASL_PlayerCharacter::SetFixedCombatCameraLookAt(const FVector& LookAtLocation)
{
	FixedCombatCameraLookAt = LookAtLocation;
	bHasFixedCombatCameraLookAt = true;
}

void ASL_PlayerCharacter::ClearFixedCombatCamera()
{
	bHasFixedCombatCamera = false;
	bHasFixedCombatCameraLookAt = false;
	FixedCombatCameraTransform = FTransform::Identity;
	FixedCombatCameraLookAt = FVector::ZeroVector;
}

void ASL_PlayerCharacter::AddCameraActionState(const FGameplayTag& InActionState)
{
	if (!InActionState.IsValid()) return;

	FGameplayTagContainer ActionStateTags;
	ActionStateTags.AddTag(InActionState);

	OnAnimNotifyAddGameplayTags_Implementation(ActionStateTags);
}

void ASL_PlayerCharacter::RemoveCameraActionState(const FGameplayTag& InActionState)
{
	if (!InActionState.IsValid()) return;

	FGameplayTagContainer ActionStateTags;
	ActionStateTags.AddTag(InActionState);

	OnAnimNotifyRemoveGameplayTags_Implementation(ActionStateTags);
}

void ASL_PlayerCharacter::OnAnimNotifyAddGameplayTags_Implementation(const FGameplayTagContainer& GameplayTags)
{
	const int32 PreviousCount = ActionStates.Num();
	ActionStates.AppendTags(GameplayTags);

	if (ActionStates.Num() != PreviousCount)
	{
		OnCameraActionStatesChanged.Broadcast();
	}
}

void ASL_PlayerCharacter::OnAnimNotifyRemoveGameplayTags_Implementation(const FGameplayTagContainer& GameplayTags)
{
	const int32 PreviousCount = ActionStates.Num();
	ActionStates.RemoveTags(GameplayTags);

	if (ActionStates.Num() != PreviousCount)
	{
		OnCameraActionStatesChanged.Broadcast();
	}
}

TObjectPtr<USL_PawnCombatComponent> ASL_PlayerCharacter::GetPawnCombatComponent() const
{
	return PlayerCombatComponent;
}

TObjectPtr<USL_PawnUIComponent> ASL_PlayerCharacter::GetPawnUIComponent() const
{
	return PlayerUIComponent;
}

TObjectPtr<USL_PlayerUIComponent> ASL_PlayerCharacter::GetPlayerUIComponent() const
{
	return PlayerUIComponent;
}

void ASL_PlayerCharacter::Input_Move(const FInputActionValue& InputActionValue)
{
	const FVector2D MovementVector = InputActionValue.Get<FVector2D>();
	const FRotator MovementRotation(0.f, Controller->GetControlRotation().Yaw, 0.f);
	
	if (MovementVector.Y != 0.f)
	{
		const FVector ForwardDirection = MovementRotation.RotateVector(FVector::ForwardVector);
		AddMovementInput(ForwardDirection, MovementVector.Y);
	}
	
	if (MovementVector.X != 0.f)
	{
		const FVector RightDirection = MovementRotation.RotateVector(FVector::RightVector);
		AddMovementInput(RightDirection, MovementVector.X);
	}
}

void ASL_PlayerCharacter::Input_Look(const FInputActionValue& InputActionValue)
{
	const FVector2D LookAxisVectorVector = InputActionValue.Get<FVector2D>();
	
	if (LookAxisVectorVector.X != 0.f)
	{
		AddControllerYawInput(LookAxisVectorVector.X);
	}
	
	if (LookAxisVectorVector.Y != 0.f)
	{
		AddControllerPitchInput(LookAxisVectorVector.Y);
	}
}

void ASL_PlayerCharacter::Input_SprintStarted(const FInputActionValue& InputActionValue)
{
	bWantsToSprint = true;

	if (GetCharacterMovement()->GetCurrentAcceleration().SizeSquared2D() > 0.f)
	{
		GetCharacterMovement()->MaxWalkSpeed = MaxSprintSpeed;
	}

	UpdateCameraLocomotionActionState();
}

void ASL_PlayerCharacter::Input_SprintCompleted(const FInputActionValue& InputActionValue)
{
	bWantsToSprint = false;
	GetCharacterMovement()->MaxWalkSpeed = MaxWalkSpeed;
	UpdateCameraLocomotionActionState();
}

void ASL_PlayerCharacter::UpdateCameraLocomotionActionState()
{
	const UCharacterMovementComponent* Movement = GetCharacterMovement();
	if (!Movement) return;

	const float Speed2D = Movement->Velocity.Size2D();
	const bool bHasMoveInput = Movement->GetCurrentAcceleration().SizeSquared2D() > 0.f;
	const bool bIsMoving = Speed2D > CameraMovingSpeedThreshold || bHasMoveInput;

	FGameplayTag DesiredState = SL_GameplayTags::Player_ActionState_Idle;

	if (bIsMoving && bWantsToSprint && bHasMoveInput)
	{
		DesiredState = SL_GameplayTags::Player_ActionState_Sprinting;
	}
	else if (bIsMoving)
	{
		DesiredState = SL_GameplayTags::Player_ActionState_Moving;
	}

	if (ActiveCameraLocomotionState == DesiredState) return;

	if (ActiveCameraLocomotionState.IsValid())
	{
		RemoveCameraActionState(ActiveCameraLocomotionState);
	}

	AddCameraActionState(DesiredState);
	ActiveCameraLocomotionState = DesiredState;
}

void ASL_PlayerCharacter::Input_SwitchTargetTriggered(const FInputActionValue& InputActionValue)
{
	SwitchDirection = InputActionValue.Get<FVector2D>();
}

void ASL_PlayerCharacter::Input_SwitchTargetCompleted(const FInputActionValue& InputActionValue)
{
	FGameplayEventData Data;
	
	UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(
		this,
		SwitchDirection.X > 0.f ? SL_GameplayTags::Player_Event_SwitchTarget_Right : SL_GameplayTags::Player_Event_SwitchTarget_Left,
		Data
	);
}

void ASL_PlayerCharacter::Input_Pause(const FInputActionValue& InputActionValue)
{
	if (ASL_PlayerController* PlayerController = GetController<ASL_PlayerController>())
	{
		PlayerController->ToggleGamePause();
	}
}

void ASL_PlayerCharacter::Input_PickupStonesStarted(const FInputActionValue& InputActionValue)
{
	FGameplayEventData Data;
	
	UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(
		this,
		SL_GameplayTags::Player_Event_ConsumeStones,
		Data
	);
}

void ASL_PlayerCharacter::Input_AbilityInputPressed(FGameplayTag InInputTag)
{
	CharacterAbilitySystemComponent->OnAbilityInputPressed(InInputTag);
}

void ASL_PlayerCharacter::Input_AbilityInputRelease(FGameplayTag InInputTag)
{
	CharacterAbilitySystemComponent->OnAbilityInputReleased(InInputTag);
}