#include "Components/Combat/SL_EnemyCombatComponent.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "Characters/SL_EnemyCharacter.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/Character.h"
#include "GameplayTags/SL_GameplayTags.h"
#include "Utilities/SL_FunctionLibrary.h"

void USL_EnemyCombatComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!bLeftHandCollisionActive && !bRightHandCollisionActive && !bWeaponCollisionActive) return;

	UpdateActiveMeleeTraces();
	TrySpeculativeAssistHit();
}

void USL_EnemyCombatComponent::SetMeleeHitAssistTarget(AActor* Target)
{
	MeleeHitAssistTarget = Target;
}

bool USL_EnemyCombatComponent::IsMeleeHitWindowActive() const
{
	return bWeaponCollisionActive || bLeftHandCollisionActive || bRightHandCollisionActive;
}

void USL_EnemyCombatComponent::RefreshMeleeTraceTickState()
{
	const bool bAnyActive = bLeftHandCollisionActive || bRightHandCollisionActive || bWeaponCollisionActive;
	SetComponentTickEnabled(bAnyActive);

	if (!bAnyActive)
	{
		bHasLastLeftHandTraceTransform = false;
		bHasLastRightHandTraceTransform = false;
	}
}

void USL_EnemyCombatComponent::ToggleCurrentEquippedWeaponCollision(bool bShouldEnable)
{
	Super::ToggleCurrentEquippedWeaponCollision(bShouldEnable);

	RefreshMeleeTraceTickState();

	if (bShouldEnable)
	{
		TrySpeculativeAssistHit();
	}
}

void USL_EnemyCombatComponent::ToggleBodyCollisionBoxCollision(bool bShouldEnable, ESL_ToggleDamageType ToggleDamageType)
{
	ASL_EnemyCharacter* OwningEnemyCharacter = GetOwningPawn<ASL_EnemyCharacter>();
	check(OwningEnemyCharacter);
	
	UBoxComponent* LeftHandCollisionBox = OwningEnemyCharacter->GetLeftHandCollisionBox();
	UBoxComponent* RightHandCollisionBox = OwningEnemyCharacter->GetRightHandCollisionBox();
	
	check(LeftHandCollisionBox && RightHandCollisionBox);

	switch (ToggleDamageType)
	{
	case ESL_ToggleDamageType::LeftHand:
		LeftHandCollisionBox->SetCollisionEnabled(bShouldEnable ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
		bLeftHandCollisionActive = bShouldEnable;
		bHasLastLeftHandTraceTransform = false;

		if (bShouldEnable)
		{
			LastLeftHandTraceTransform = LeftHandCollisionBox->GetComponentTransform();
			bHasLastLeftHandTraceTransform = true;
			CollectAlreadyOverlappingHits(LeftHandCollisionBox);
		}
		break;
		
	case ESL_ToggleDamageType::RightHand:
		RightHandCollisionBox->SetCollisionEnabled(bShouldEnable ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
		bRightHandCollisionActive = bShouldEnable;
		bHasLastRightHandTraceTransform = false;

		if (bShouldEnable)
		{
			LastRightHandTraceTransform = RightHandCollisionBox->GetComponentTransform();
			bHasLastRightHandTraceTransform = true;
			CollectAlreadyOverlappingHits(RightHandCollisionBox);
		}
		break;
		
	default:
		break;
	}

	if (!bShouldEnable && !bLeftHandCollisionActive && !bRightHandCollisionActive && !bWeaponCollisionActive)
	{
		OverlappedActors.Empty();
	}

	RefreshMeleeTraceTickState();

	if (bShouldEnable)
	{
		UpdateActiveMeleeTraces();
		TrySpeculativeAssistHit();
	}
}

void USL_EnemyCombatComponent::UpdateActiveMeleeTraces()
{
	ASL_EnemyCharacter* OwningEnemyCharacter = GetOwningPawn<ASL_EnemyCharacter>();

	if (!OwningEnemyCharacter) return;

	if (bLeftHandCollisionActive)
	{
		SweepCollisionBox(OwningEnemyCharacter->GetLeftHandCollisionBox(), bHasLastLeftHandTraceTransform, LastLeftHandTraceTransform);
	}

	if (bRightHandCollisionActive)
	{
		SweepCollisionBox(OwningEnemyCharacter->GetRightHandCollisionBox(), bHasLastRightHandTraceTransform, LastRightHandTraceTransform);
	}
}

void USL_EnemyCombatComponent::TrySpeculativeAssistHit()
{
	AActor* AssistTarget = MeleeHitAssistTarget.Get();
	APawn* OwnerPawn = GetOwningPawn();

	if (!AssistTarget || !OwnerPawn || OverlappedActors.Contains(AssistTarget)) return;

	APawn* TargetPawn = Cast<APawn>(AssistTarget);

	if (!TargetPawn || !USL_FunctionLibrary::IsTargetPawnHostile(OwnerPawn, TargetPawn)) return;

	if (USL_FunctionLibrary::NativeDoesActorHaveTag(AssistTarget, SL_GameplayTags::Shared_Status_Death)) return;

	float OwnerRadius = 42.f;
	float TargetRadius = 42.f;

	if (const ACharacter* OwnerCharacter = Cast<ACharacter>(OwnerPawn))
	{
		if (const UCapsuleComponent* Capsule = OwnerCharacter->GetCapsuleComponent())
		{
			OwnerRadius = Capsule->GetScaledCapsuleRadius();
		}
	}

	if (const ACharacter* TargetCharacter = Cast<ACharacter>(TargetPawn))
	{
		if (const UCapsuleComponent* Capsule = TargetCharacter->GetCapsuleComponent())
		{
			TargetRadius = Capsule->GetScaledCapsuleRadius();
		}
	}

	const float AssistRange = OwnerRadius + TargetRadius + MeleeHitAssistExtraRange;
	const FVector OwnerLocation = OwnerPawn->GetActorLocation();
	const FVector TargetLocation = AssistTarget->GetActorLocation();

	if (FVector::Dist2D(OwnerLocation, TargetLocation) > AssistRange) return;

	FVector ToTarget = TargetLocation - OwnerLocation;
	ToTarget.Z = 0.f;

	const FVector Direction = ToTarget.GetSafeNormal();

	if (Direction.IsNearlyZero())
	{
		OnHitTargetActor(AssistTarget);
		return;
	}

	const FVector Forward = OwnerPawn->GetActorForwardVector().GetSafeNormal2D();
	const float MinDot = FMath::Cos(FMath::DegreesToRadians(MeleeHitAssistHalfAngle));

	if (FVector::DotProduct(Forward, Direction) < MinDot) return;

	OnHitTargetActor(AssistTarget);
}

void USL_EnemyCombatComponent::OnHitTargetActor(AActor* HitActor)
{
	if (!HitActor || USL_FunctionLibrary::NativeDoesActorHaveTag(HitActor, SL_GameplayTags::Shared_Status_Death)) return;

	if (OverlappedActors.Contains(HitActor)) return;
	
	OverlappedActors.AddUnique(HitActor);
	
	bool bIsValidBlock = false;
	
	const bool bIsPlayerBlocking = USL_FunctionLibrary::NativeDoesActorHaveTag(HitActor, SL_GameplayTags::Player_Status_Blocking);
	const bool bIsMyAttackUnblockable = USL_FunctionLibrary::NativeDoesActorHaveTag(GetOwningPawn(), SL_GameplayTags::Enemy_Status_Unblockable);
	
	if (bIsPlayerBlocking && !bIsMyAttackUnblockable)
	{
		bIsValidBlock = USL_FunctionLibrary::IsValidBlock(GetOwningPawn(), HitActor);
	}
	
	FGameplayEventData EventData;
	EventData.Instigator = GetOwningPawn();
	EventData.Target = HitActor;

	USL_FunctionLibrary::NotifyPlayerOfPerfectEvade(HitActor, GetOwningPawn());
	
	if (bIsValidBlock)
	{
		UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(
			HitActor,
			SL_GameplayTags::Player_Event_SuccessfulBlock,
			EventData
		);
	}
	else
	{
		UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(
			GetOwningPawn(),
			SL_GameplayTags::Shared_Event_MeleeHit,
			EventData
		);
	}
}