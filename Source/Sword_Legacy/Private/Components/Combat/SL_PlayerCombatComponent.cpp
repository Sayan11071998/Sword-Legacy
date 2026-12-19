#include "Components/Combat/SL_PlayerCombatComponent.h"
#include "Items/Weapons/SL_PlayerWeapon.h"
#include "Items/Weapons/SL_WeaponBase.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameplayTags/SL_GameplayTags.h"
#include "Utilities/SL_FunctionLibrary.h"

USL_PlayerCombatComponent::USL_PlayerCombatComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

void USL_PlayerCombatComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!bWeaponCollisionActive) return;

	UpdateWeaponMeleeTraces();
	TrySpeculativeAssistHit();
}

void USL_PlayerCombatComponent::SetMeleeHitAssistTarget(AActor* Target)
{
	MeleeHitAssistTarget = Target;
}

TObjectPtr<AActor> USL_PlayerCombatComponent::GetMeleeHitAssistTarget() const
{
	return MeleeHitAssistTarget.Get();
}

void USL_PlayerCombatComponent::ToggleCurrentEquippedWeaponCollision(bool bShouldEnable)
{
	Super::ToggleCurrentEquippedWeaponCollision(bShouldEnable);

	bWeaponCollisionActive = bShouldEnable;

	if (bShouldEnable)
	{
		bHasLastWeaponTraceTransform = false;

		if (ASL_WeaponBase* Weapon = GetCharacterCurrentEquippedWeapon())
		{
			if (UBoxComponent* CollisionBox = Weapon->GetWeaponCollisionBox())
			{
				LastWeaponTraceTransform = CollisionBox->GetComponentTransform();
				bHasLastWeaponTraceTransform = true;
			}
		}

		SetComponentTickEnabled(true);
		UpdateWeaponMeleeTraces();
		TrySpeculativeAssistHit();
	}
	else
	{
		SetComponentTickEnabled(false);
		bHasLastWeaponTraceTransform = false;
	}
}

void USL_PlayerCombatComponent::UpdateWeaponMeleeTraces()
{
	ASL_WeaponBase* Weapon = GetCharacterCurrentEquippedWeapon();

	if (!Weapon) return;

	UBoxComponent* CollisionBox = Weapon->GetWeaponCollisionBox();
	UWorld* World = GetWorld();
	APawn* OwnerPawn = GetOwningPawn();

	if (!CollisionBox || !World || !OwnerPawn) return;

	const FTransform CurrentTransform = CollisionBox->GetComponentTransform();
	const FVector End = CurrentTransform.GetLocation();
	const FVector Start = bHasLastWeaponTraceTransform ? LastWeaponTraceTransform.GetLocation() : End;
	const FQuat Rotation = CurrentTransform.GetRotation();
	const FVector BoxExtent = CollisionBox->GetScaledBoxExtent();

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(WeaponMeleeSweep), false, OwnerPawn);
	QueryParams.AddIgnoredActor(Weapon);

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

	LastWeaponTraceTransform = CurrentTransform;
	bHasLastWeaponTraceTransform = true;
}

void USL_PlayerCombatComponent::TrySpeculativeAssistHit()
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
	const float Distance2D = FVector::Dist2D(OwnerLocation, TargetLocation);

	if (Distance2D > AssistRange) return;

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

void USL_PlayerCombatComponent::OnHitTargetActor(AActor* HitActor)
{
	if (OverlappedActors.Contains(HitActor)) return;

	OverlappedActors.AddUnique(HitActor);

	FGameplayEventData Data;
	Data.Instigator = GetOwningPawn();
	Data.Target = HitActor;

	UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(
		GetOwningPawn(),
		SL_GameplayTags::Shared_Event_MeleeHit,
		Data
	);

	UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(
		GetOwningPawn(),
		SL_GameplayTags::Player_Event_HitPause,
		FGameplayEventData()
	);
}

void USL_PlayerCombatComponent::OnWeaponPulledFromTargetActor(AActor* InteractedActor)
{
	UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(
		GetOwningPawn(),
		SL_GameplayTags::Player_Event_HitPause,
		FGameplayEventData()
	);
}

ASL_PlayerWeapon* USL_PlayerCombatComponent::GetPlayerCarriedWeaponByTag(FGameplayTag InWeaponTag) const
{
	return Cast<ASL_PlayerWeapon>(GetCharacterCarriedWeaponByTag(InWeaponTag));
}

ASL_PlayerWeapon* USL_PlayerCombatComponent::GetPlayerCurrentEquippedWeapon() const
{
	return Cast<ASL_PlayerWeapon>(GetCharacterCurrentEquippedWeapon());
}

float USL_PlayerCombatComponent::GetPlayerCurrentEquippedWeaponDamageAtLevel(float InLevel) const
{
	return GetPlayerCurrentEquippedWeapon()->PlayerWeaponData.WeaponBaseDamage.GetValueAtLevel(InLevel);
}