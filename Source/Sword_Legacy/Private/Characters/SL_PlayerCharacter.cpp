#include "Characters/SL_PlayerCharacter.h"
#include "AbilitySystem/Abilities/Player/SL_GA_Player_TargetLock.h"
#include "AbilitySystem/SL_AbilitySystemComponent.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Characters/SL_EnemyCharacter.h"
#include "Components/CapsuleComponent.h"
#include "Components/Combat/SL_PlayerCombatComponent.h"
#include "Components/UI/SL_PlayerUIComponent.h"
#include "Controllers/SL_PlayerController.h"
#include "DataAssets/StartupData/SL_DataAsset_StartupData_Player.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameplayCameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameplayTags/SL_GameplayTags.h"
#include "Input/SL_DataAsset_InputConfig.h"
#include "Input/SL_EnhancedInputComponent.h"
#include "Kismet/KismetMathLibrary.h"
#include "Level/SL_BossArena.h"
#include "Settings/SL_GameUserSettings.h"
#include "UserSettings/EnhancedInputUserSettings.h"
#include "Utilities/SL_FunctionLibrary.h"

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
	UpdateSoftCombatCameraFraming(DeltaSeconds);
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

void ASL_PlayerCharacter::SetGameplayCameraActive(bool bActive)
{
	if (!GameplayCamera) return;

	if (bActive)
	{
		GameplayCamera->Activate();
	}
	else
	{
		GameplayCamera->Deactivate();
	}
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

	if (!LookAxisVectorVector.IsNearlyZero() && GetWorld())
	{
		LastSoftCombatFramingLookInputTime = GetWorld()->GetTimeSeconds();
	}
	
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

bool ASL_PlayerCharacter::ShouldApplySoftCombatCameraFraming() const
{
	if (!bEnableSoftCombatCameraFraming || !Controller) return false;

	if (bHasFixedCombatCamera) return false;

	if (!ActionStates.HasTagExact(SL_GameplayTags::Player_ActionState_Attacking)) return false;

	// Hard lock and cinematic shots own the framing themselves.
	if (ActionStates.HasTagExact(SL_GameplayTags::Player_ActionState_LockOn)
		|| ActionStates.HasTagExact(SL_GameplayTags::Player_ActionState_SpecialDash)
		|| ActionStates.HasTagExact(SL_GameplayTags::Player_ActionState_SpecialJump)
		|| ActionStates.HasTagExact(SL_GameplayTags::Player_ActionState_RageHeavyBlink)
		|| ActionStates.HasTagExact(SL_GameplayTags::Player_ActionState_RageHeavenlyStrike)
		|| ActionStates.HasTagExact(SL_GameplayTags::Player_ActionState_BossPhaseIntro))
	{
		return false;
	}

	if (!GetWorld()) return false;

	return (GetWorld()->GetTimeSeconds() - LastSoftCombatFramingLookInputTime) >= SoftCombatFramingInputCooldown;
}

TObjectPtr<AActor> ASL_PlayerCharacter::FindCombatCameraFocusTarget() const
{
	if (const UAbilitySystemComponent* AbilitySystem = GetAbilitySystemComponent())
	{
		for (const FGameplayAbilitySpec& AbilitySpec : AbilitySystem->GetActivatableAbilities())
		{
			if (!AbilitySpec.IsActive()) continue;

			for (UGameplayAbility* Instance : AbilitySpec.GetAbilityInstances())
			{
				const USL_GA_Player_TargetLock* TargetLock = Cast<USL_GA_Player_TargetLock>(Instance);

				if (!TargetLock || !TargetLock->IsActive()) continue;

				if (AActor* LockedActor = TargetLock->GetCurrentLockedActor())
				{
					return LockedActor;
				}
			}
		}
	}

	if (const USL_PlayerCombatComponent* CombatComp = GetPlayerCombatComponent())
	{
		if (AActor* AssistTarget = CombatComp->GetMeleeHitAssistTarget())
		{
			if (!USL_FunctionLibrary::NativeDoesActorHaveTag(AssistTarget, SL_GameplayTags::Shared_Status_Death))
			{
				return AssistTarget;
			}
		}
	}

	UWorld* World = GetWorld();
	if (!World) return nullptr;

	const AController* PlayerController = GetController();
	FVector AimDirection = PlayerController
		? PlayerController->GetControlRotation().Vector().GetSafeNormal2D()
		: GetActorForwardVector().GetSafeNormal2D();

	if (AimDirection.IsNearlyZero())
	{
		AimDirection = GetActorForwardVector().GetSafeNormal2D();
	}

	if (AimDirection.IsNearlyZero()) return nullptr;

	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(SL_SoftCombatCameraFocus), false, this);
	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_Pawn);

	World->OverlapMultiByObjectType(
		Overlaps,
		GetActorLocation(),
		FQuat::Identity,
		ObjectParams,
		FCollisionShape::MakeSphere(SoftCombatFramingRange),
		QueryParams
	);

	AActor* BestEnemy = nullptr;
	float BestScore = TNumericLimits<float>::Max();

	for (const FOverlapResult& Overlap : Overlaps)
	{
		ASL_EnemyCharacter* Enemy = Cast<ASL_EnemyCharacter>(Overlap.GetActor());

		if (!Enemy) continue;

		if (USL_FunctionLibrary::NativeDoesActorHaveTag(Enemy, SL_GameplayTags::Shared_Status_Death)) continue;

		const FVector ToEnemy = Enemy->GetActorLocation() - GetActorLocation();
		const float Distance = ToEnemy.Size2D();

		if (Distance > SoftCombatFramingRange) continue;

		const FVector Direction = ToEnemy.GetSafeNormal2D();

		if (Direction.IsNearlyZero()) continue;

		const float Dot = FVector::DotProduct(AimDirection, Direction);
		const float AngleDegrees = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(Dot, -1.f, 1.f)));

		if (AngleDegrees > SoftCombatFramingHalfAngle) continue;

		const float DistanceBias = SoftCombatFramingRange > 0.f ? (Distance / SoftCombatFramingRange) * 12.f : 0.f;
		const float Score = AngleDegrees + DistanceBias;

		if (Score < BestScore)
		{
			BestScore = Score;
			BestEnemy = Enemy;
		}
	}

	return BestEnemy;
}

void ASL_PlayerCharacter::UpdateSoftCombatCameraFraming(float DeltaSeconds)
{
	if (!ShouldApplySoftCombatCameraFraming()) return;

	AActor* FocusTarget = FindCombatCameraFocusTarget();

	if (!FocusTarget) return;

	AController* PlayerController = GetController();

	if (!PlayerController) return;

	const FVector LookAtLocation = FocusTarget->GetActorLocation() + FVector(0.f, 0.f, SoftCombatFramingLookAtHeight);
	const FRotator DesiredRotation = UKismetMathLibrary::FindLookAtRotation(GetActorLocation(), LookAtLocation);
	const FRotator CurrentRotation = PlayerController->GetControlRotation();

	const float PitchAlpha = FMath::Clamp(SoftCombatFramingPitchSpeed * DeltaSeconds / 90.f, 0.f, 1.f);
	const float NewYaw = FMath::FixedTurn(CurrentRotation.Yaw, DesiredRotation.Yaw, SoftCombatFramingYawSpeed * DeltaSeconds);
	const float NewPitch = FMath::Lerp(CurrentRotation.Pitch, DesiredRotation.Pitch, PitchAlpha);

	PlayerController->SetControlRotation(FRotator(NewPitch, NewYaw, 0.f));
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
	if (USL_FunctionLibrary::NativeDoesActorHaveTag(this, SL_GameplayTags::Player_Status_PresentationLock))
	{
		if (UWorld* World = GetWorld())
		{
			for (TActorIterator<ASL_BossArena> Iterator(World); Iterator; ++Iterator)
			{
				if (Iterator->TrySkipIntro(this, InInputTag)) return;
			}
		}
	}

	CharacterAbilitySystemComponent->OnAbilityInputPressed(InInputTag);
}

void ASL_PlayerCharacter::Input_AbilityInputRelease(FGameplayTag InInputTag)
{
	CharacterAbilitySystemComponent->OnAbilityInputReleased(InInputTag);
}