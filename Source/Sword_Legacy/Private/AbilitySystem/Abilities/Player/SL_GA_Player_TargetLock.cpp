#include "AbilitySystem/Abilities/Player/SL_GA_Player_TargetLock.h"
#include "EnhancedInputSubsystems.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Characters/SL_PlayerCharacter.h"
#include "Kismet/GameplayStatics.h"
#include "UI/Widgets/SL_WidgetBase.h"
#include "Controllers/SL_PlayerController.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Components/SizeBox.h"
#include "Utilities/SL_FunctionLibrary.h"
#include "GameplayTags/SL_GameplayTags.h"
#include "Kismet/KismetMathLibrary.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "AbilitySystem/AbilityTasks/SL_AbilityTask_ExecuteTaskOnTick.h"
#include "Abilities/Tasks/AbilityTask_WaitGameplayEvent.h"

USL_GA_Player_TargetLock::USL_GA_Player_TargetLock()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerExecution;
}

void USL_GA_Player_TargetLock::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	TryLockOnTarget();

	if (ASL_PlayerCharacter* Player = GetPlayerCharacterFromActorInfo())
	{
		Player->AddCameraActionState(SL_GameplayTags::Player_ActionState_LockOn);
	}

	InitTargetLockMovement();
	InitTargetLockMappingContext();
	
	USL_AbilityTask_ExecuteTaskOnTick* TickTask = USL_AbilityTask_ExecuteTaskOnTick::ExecuteTaskOnTick(this);
	if (TickTask)
	{
		TickTask->OnAbilityTaskTick.AddDynamic(this, &USL_GA_Player_TargetLock::OnTargetLockTick);
		TickTask->ReadyForActivation();
	}
	
	UAbilityTask_WaitGameplayEvent* WaitLeftEventTask = UAbilityTask_WaitGameplayEvent::WaitGameplayEvent(
		this,
		SL_GameplayTags::Player_Event_SwitchTarget_Left,
		nullptr,
		false,
		true
	);
	if (WaitLeftEventTask)
	{
		WaitLeftEventTask->EventReceived.AddDynamic(this, &USL_GA_Player_TargetLock::OnSwitchTargetLeftEventReceived);
		WaitLeftEventTask->ReadyForActivation();
	}
	
	UAbilityTask_WaitGameplayEvent* WaitRightEventTask = UAbilityTask_WaitGameplayEvent::WaitGameplayEvent(
		this,
		SL_GameplayTags::Player_Event_SwitchTarget_Right,
		nullptr,
		false,
		true
	);
	if (WaitRightEventTask)
	{
		WaitRightEventTask->EventReceived.AddDynamic(this, &USL_GA_Player_TargetLock::OnSwitchTargetRightEventReceived);
		WaitRightEventTask->ReadyForActivation();
	}
	
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
}

void USL_GA_Player_TargetLock::EndAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	bool bReplicateEndAbility, bool bWasCancelled)
{
	if (ASL_PlayerCharacter* Player = GetPlayerCharacterFromActorInfo())
	{
		Player->RemoveCameraActionState(SL_GameplayTags::Player_ActionState_LockOn);
	}

	ResetTargetLockMovement();
	ResetTargetLockMappingContext();
	Cleanup();
	
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void USL_GA_Player_TargetLock::SwitchTarget(const FGameplayTag& InSwitchDirectionTag)
{
	GetAvailableActorsToLock();
	
	TArray<TObjectPtr<AActor>> ActorsOnLeft;
	TArray<TObjectPtr<AActor>> ActorsOnRight;
	AActor* NewTargetToLock = nullptr;
	
	GetAvailableActorsAroundTarget(ActorsOnLeft, ActorsOnRight);
	
	if (InSwitchDirectionTag == SL_GameplayTags::Player_Event_SwitchTarget_Left)
	{
		NewTargetToLock = GetNearestTargetFromAvailableActors(ActorsOnLeft);
	}
	else
	{
		NewTargetToLock = GetNearestTargetFromAvailableActors(ActorsOnRight);
	}
	
	if (NewTargetToLock)
	{
		CurrentLockedActor = NewTargetToLock;
	}
}

void USL_GA_Player_TargetLock::TryLockOnTarget()
{
	GetAvailableActorsToLock();
	
	if (AvailableActorsToLock.IsEmpty())
	{
		CancelTargetLockAbility();
		return;
	}
	
	CurrentLockedActor = GetNearestTargetFromAvailableActors(AvailableActorsToLock);
	
	if (CurrentLockedActor)
	{
		DrawTargetLockWidget();
		SetTargetLockWidgetPosition();
	}
	else
	{
		CancelTargetLockAbility();
	}
}

void USL_GA_Player_TargetLock::RetargetFromVanishedActor()
{
	AActor* VanishedActor = CurrentLockedActor;
	GetAvailableActorsToLock();
	AvailableActorsToLock.Remove(VanishedActor);

	CurrentLockedActor = GetNearestTargetFromAvailableActors(AvailableActorsToLock);

	if (!CurrentLockedActor)
	{
		CancelTargetLockAbility();
		return;
	}

	DrawTargetLockWidget();
	SetTargetLockWidgetPosition();
}

void USL_GA_Player_TargetLock::GetAvailableActorsToLock()
{
	AvailableActorsToLock.Empty();
	
	TArray<FHitResult> BoxTraceHits;
	
	UKismetSystemLibrary::BoxTraceMultiForObjects(
		GetPlayerCharacterFromActorInfo(),
		GetPlayerCharacterFromActorInfo()->GetActorLocation(),
		GetPlayerCharacterFromActorInfo()->GetActorLocation() + GetPlayerCharacterFromActorInfo()->GetActorForwardVector() * BoxTraceDistance,
		TraceBoxSize / 2.f,
		GetPlayerCharacterFromActorInfo()->GetActorForwardVector().ToOrientationRotator(),
		BoxTraceChannel,
		false,
		TArray<AActor*>(),
		bShowPersistentDebugShape ? EDrawDebugTrace::Persistent : EDrawDebugTrace::None,
		BoxTraceHits,
		true
	);
	
	for (const FHitResult& TraceHit : BoxTraceHits)
	{
		if (AActor* HitActor = TraceHit.GetActor())
		{
			if (HitActor == GetPlayerCharacterFromActorInfo()) continue;

			if (USL_FunctionLibrary::NativeDoesActorHaveTag(HitActor, SL_GameplayTags::Shared_Status_Death)) continue;
			if (USL_FunctionLibrary::NativeDoesActorHaveTag(HitActor, SL_GameplayTags::Enemy_Status_Vanished)) continue;

			AvailableActorsToLock.AddUnique(HitActor);
		}
	}
}

TObjectPtr<AActor> USL_GA_Player_TargetLock::GetNearestTargetFromAvailableActors(
	const TArray<TObjectPtr<AActor>>& InAvailableActors)
{
	float ClosestDistance = 0.f;
	
	return UGameplayStatics::FindNearestActor(
		GetPlayerCharacterFromActorInfo()->GetActorLocation(),
		InAvailableActors,
		ClosestDistance
	);
}

void USL_GA_Player_TargetLock::GetAvailableActorsAroundTarget(TArray<TObjectPtr<AActor>>& OutActorsOnLeft,
	TArray<TObjectPtr<AActor>>& OutActorsOnRight)
{
	if (!CurrentLockedActor || AvailableActorsToLock.IsEmpty())
	{
		CancelTargetLockAbility();
		return;
	}
	
	const FVector PlayerLocation = GetPlayerCharacterFromActorInfo()->GetActorLocation();
	const FVector PlayerToCurrentNormalized = (CurrentLockedActor->GetActorLocation() - PlayerLocation).GetSafeNormal();
	
	for (AActor* AvailableActor : AvailableActorsToLock)
	{
		if (!AvailableActor || AvailableActor == CurrentLockedActor) continue;
		
		const FVector PlayerToAvailableNormalized = (AvailableActor->GetActorLocation() - PlayerLocation).GetSafeNormal();
		
		const FVector CrossResult = FVector::CrossProduct(PlayerToCurrentNormalized, PlayerToAvailableNormalized);
		
		if (CrossResult.Z > 0.f)
		{
			OutActorsOnRight.AddUnique(AvailableActor);
		}
		else
		{
			OutActorsOnLeft.AddUnique(AvailableActor);
		}
	}
}

void USL_GA_Player_TargetLock::DrawTargetLockWidget()
{
	if (!DrawnTargetLockWidget)
	{
		checkf(TargetLockWidgetClass, TEXT("Forgot to assign a valid widget class in blueprint"));
	
		DrawnTargetLockWidget = CreateWidget<USL_WidgetBase>(GetPlayerControllerFromActorInfo(), TargetLockWidgetClass);
	
		check(DrawnTargetLockWidget);
	
		DrawnTargetLockWidget->AddToViewport();
	}
}

void USL_GA_Player_TargetLock::SetTargetLockWidgetPosition()
{
	if (!DrawnTargetLockWidget || !CurrentLockedActor)
	{
		CancelTargetLockAbility();
		return;
	}
	
	FVector2D ScreenPosition;
	
	UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(
		GetPlayerControllerFromActorInfo(),
		CurrentLockedActor->GetActorLocation(),
		ScreenPosition,
		true
	);
	
	if (TargetLockWidgetSize == FVector2D::ZeroVector)
	{
		DrawnTargetLockWidget->WidgetTree->ForEachWidget(
		[this](UWidget* FoundWidget)
			{
				if (USizeBox* FoundSizeBox = Cast<USizeBox>(FoundWidget))
				{
					TargetLockWidgetSize.X = FoundSizeBox->GetWidthOverride();
					TargetLockWidgetSize.Y = FoundSizeBox->GetHeightOverride();
				}
			}	
		);
	}
	
	ScreenPosition -= TargetLockWidgetSize / 2.f;
	
	DrawnTargetLockWidget->SetPositionInViewport(ScreenPosition, false);
}

void USL_GA_Player_TargetLock::InitTargetLockMovement()
{
	CachedDefaultMaxWalkSpeed = GetPlayerCharacterFromActorInfo()->GetCharacterMovement()->MaxWalkSpeed;
	
	GetPlayerCharacterFromActorInfo()->GetCharacterMovement()->MaxWalkSpeed = TargetLockMaxWalkSpeed;
}

void USL_GA_Player_TargetLock::InitTargetLockMappingContext()
{
	const ULocalPlayer* LocalPlayer = GetPlayerControllerFromActorInfo()->GetLocalPlayer();
	
	UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LocalPlayer);

	check(Subsystem);
	
	Subsystem->AddMappingContext(TargetLockMappingContext, 3);
}

void USL_GA_Player_TargetLock::CancelTargetLockAbility()
{
	CancelAbility(GetCurrentAbilitySpecHandle(), GetCurrentActorInfo(), GetCurrentActivationInfo(), true);
}

void USL_GA_Player_TargetLock::OnTargetLockTick(float DeltaTime)
{
	if (!CurrentLockedActor ||
		USL_FunctionLibrary::NativeDoesActorHaveTag(CurrentLockedActor, SL_GameplayTags::Shared_Status_Death) || 
		USL_FunctionLibrary::NativeDoesActorHaveTag(GetPlayerCharacterFromActorInfo(), SL_GameplayTags::Shared_Status_Death))
	{
		CancelTargetLockAbility();
		return;
	}

	if (USL_FunctionLibrary::NativeDoesActorHaveTag(CurrentLockedActor, SL_GameplayTags::Enemy_Status_Vanished))
	{
		RetargetFromVanishedActor();
		return;
	}
	
	SetTargetLockWidgetPosition();
	
	const bool bShouldOverrideRotation =
		!USL_FunctionLibrary::NativeDoesActorHaveTag(GetPlayerCharacterFromActorInfo(), SL_GameplayTags::Player_Status_Rolling)
		&& !USL_FunctionLibrary::NativeDoesActorHaveTag(GetPlayerCharacterFromActorInfo(), SL_GameplayTags::Player_Status_Evading);
	
	if (bShouldOverrideRotation)
	{
		FRotator LookAtRot = UKismetMathLibrary::FindLookAtRotation(
			GetPlayerCharacterFromActorInfo()->GetActorLocation(),
			CurrentLockedActor->GetActorLocation()
		);
		
		LookAtRot -= FRotator(TargetLockCameraOffsetDistance, 0.f, 0.f);
		
		const FRotator CurrentControlRot = GetPlayerControllerFromActorInfo()->GetControlRotation();
		const FRotator TargetRot = FMath::RInterpTo(CurrentControlRot, LookAtRot, DeltaTime, TargetLockRotationInterpSpeed);
		
		GetPlayerControllerFromActorInfo()->SetControlRotation(FRotator(TargetRot.Pitch, TargetRot.Yaw, 0.f));
		GetPlayerCharacterFromActorInfo()->SetActorRotation(FRotator(0.f, TargetRot.Yaw, 0.f));
	}
}

void USL_GA_Player_TargetLock::Cleanup()
{
	AvailableActorsToLock.Empty();
	CurrentLockedActor = nullptr;
	
	if (DrawnTargetLockWidget)
	{
		DrawnTargetLockWidget->RemoveFromParent();
	}
	
	DrawnTargetLockWidget = nullptr;
	TargetLockWidgetSize = FVector2D::ZeroVector;
	CachedDefaultMaxWalkSpeed = 0.f;
}

void USL_GA_Player_TargetLock::ResetTargetLockMovement()
{
	if (CachedDefaultMaxWalkSpeed > 0.f)
	{
		GetPlayerCharacterFromActorInfo()->GetCharacterMovement()->MaxWalkSpeed = CachedDefaultMaxWalkSpeed;
	}
}

void USL_GA_Player_TargetLock::ResetTargetLockMappingContext()
{
	if (!GetPlayerControllerFromActorInfo()) return;
	
	const ULocalPlayer* LocalPlayer = GetPlayerControllerFromActorInfo()->GetLocalPlayer();
	
	UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LocalPlayer);

	check(Subsystem);
	
	Subsystem->RemoveMappingContext(TargetLockMappingContext);
}

void USL_GA_Player_TargetLock::OnSwitchTargetLeftEventReceived(FGameplayEventData Payload)
{
	SwitchTarget(SL_GameplayTags::Player_Event_SwitchTarget_Left);
}

void USL_GA_Player_TargetLock::OnSwitchTargetRightEventReceived(FGameplayEventData Payload)
{
	SwitchTarget(SL_GameplayTags::Player_Event_SwitchTarget_Right);
}