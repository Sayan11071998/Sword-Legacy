#include "Components/Combat/SL_EnemyCombatComponent.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "Characters/SL_EnemyCharacter.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameplayTags/SL_GameplayTags.h"
#include "Items/Weapons/SL_WeaponBase.h"
#include "Utilities/SL_FunctionLibrary.h"

USL_EnemyCombatComponent::USL_EnemyCombatComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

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

void USL_EnemyCombatComponent::RefreshMeleeTraceTickState()
{
	const bool bAnyActive = bLeftHandCollisionActive || bRightHandCollisionActive || bWeaponCollisionActive;
	SetComponentTickEnabled(bAnyActive);

	if (!bAnyActive)
	{
		bHasLastLeftHandTraceTransform = false;
		bHasLastRightHandTraceTransform = false;
		bHasLastWeaponTraceTransform = false;
	}
}

void USL_EnemyCombatComponent::CollectAlreadyOverlappingHits(UBoxComponent* CollisionBox)
{
	APawn* OwnerPawn = GetOwningPawn();

	if (!CollisionBox || !OwnerPawn) return;

	CollisionBox->UpdateOverlaps();

	TArray<AActor*> AlreadyOverlapping;
	CollisionBox->GetOverlappingActors(AlreadyOverlapping);

	for (AActor* Actor : AlreadyOverlapping)
	{
		APawn* HitPawn = Cast<APawn>(Actor);

		if (!HitPawn || HitPawn == OwnerPawn) continue;

		if (!USL_FunctionLibrary::IsTargetPawnHostile(OwnerPawn, HitPawn)) continue;

		OnHitTargetActor(HitPawn);
	}
}

void USL_EnemyCombatComponent::ToggleCurrentEquippedWeaponCollision(bool bShouldEnable)
{
	Super::ToggleCurrentEquippedWeaponCollision(bShouldEnable);

	bWeaponCollisionActive = bShouldEnable;
	bHasLastWeaponTraceTransform = false;

	if (bShouldEnable)
	{
		if (ASL_WeaponBase* Weapon = GetCharacterCurrentEquippedWeapon())
		{
			if (UBoxComponent* CollisionBox = Weapon->GetWeaponCollisionBox())
			{
				LastWeaponTraceTransform = CollisionBox->GetComponentTransform();
				bHasLastWeaponTraceTransform = true;
			}
		}

		RefreshMeleeTraceTickState();
		UpdateActiveMeleeTraces();
		TrySpeculativeAssistHit();
	}
	else
	{
		RefreshMeleeTraceTickState();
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

void USL_EnemyCombatComponent::SweepCollisionBox(UBoxComponent* CollisionBox, bool& bHasLastTransform, FTransform& LastTransform)
{
	UWorld* World = GetWorld();
	APawn* OwnerPawn = GetOwningPawn();

	if (!CollisionBox || !World || !OwnerPawn) return;

	const FTransform CurrentTransform = CollisionBox->GetComponentTransform();
	const FVector End = CurrentTransform.GetLocation();
	const FVector Start = bHasLastTransform ? LastTransform.GetLocation() : End;
	const FQuat Rotation = CurrentTransform.GetRotation();
	const FVector BoxExtent = CollisionBox->GetScaledBoxExtent();

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(EnemyMeleeSweep), false, OwnerPawn);

	if (AActor* BoxOwner = CollisionBox->GetOwner())
	{
		QueryParams.AddIgnoredActor(BoxOwner);
	}

	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_Pawn);

	TArray<FHitResult> Hits;
	World->SweepMultiByObjectType(
		Hits,
		Start,
		End,
		Rotation,
		ObjectParams,
		FCollisionShape::MakeBox(BoxExtent),
		QueryParams
	);

	for (const FHitResult& Hit : Hits)
	{
		APawn* HitPawn = Cast<APawn>(Hit.GetActor());

		if (!HitPawn || HitPawn == OwnerPawn) continue;

		if (!USL_FunctionLibrary::IsTargetPawnHostile(OwnerPawn, HitPawn)) continue;

		OnHitTargetActor(HitPawn);
	}

	LastTransform = CurrentTransform;
	bHasLastTransform = true;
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

	if (bWeaponCollisionActive)
	{
		if (ASL_WeaponBase* Weapon = GetCharacterCurrentEquippedWeapon())
		{
			SweepCollisionBox(Weapon->GetWeaponCollisionBox(), bHasLastWeaponTraceTransform, LastWeaponTraceTransform);
		}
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