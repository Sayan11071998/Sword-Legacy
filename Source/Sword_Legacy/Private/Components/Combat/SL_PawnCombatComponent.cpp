#include "Components/Combat/SL_PawnCombatComponent.h"
#include "Items/Weapons/SL_WeaponBase.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameplayTags/SL_GameplayTags.h"
#include "Utilities/SL_FunctionLibrary.h"

USL_PawnCombatComponent::USL_PawnCombatComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

void USL_PawnCombatComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!bWeaponCollisionActive) return;

	// Sweep the blade each tick so fast swings still connect.
	if (ASL_WeaponBase* Weapon = GetCharacterCurrentEquippedWeapon())
	{
		SweepCollisionBox(Weapon->GetWeaponCollisionBox(), bHasLastWeaponTraceTransform, LastWeaponTraceTransform);
	}
}

void USL_PawnCombatComponent::RegisterSpawnedWeapon(FGameplayTag InWeaponTagToRegister,
	ASL_WeaponBase* InWeaponToRegister, bool bRegisterAsEquippedWeapon)
{
	checkf(!CharacterCarriedWeaponMap.Contains(InWeaponTagToRegister), TEXT("A tag named %s has already been added as carried weapon"), *InWeaponTagToRegister.ToString());
	check(InWeaponToRegister);
	
	CharacterCarriedWeaponMap.Emplace(InWeaponTagToRegister, InWeaponToRegister);
	
	InWeaponToRegister->OnWeaponHitTarget.BindUObject(this, &USL_PawnCombatComponent::OnHitTargetActor);
	InWeaponToRegister->OnWeaponPulledFromTarget.BindUObject(this, &USL_PawnCombatComponent::OnWeaponPulledFromTargetActor);
	
	if (bRegisterAsEquippedWeapon)
	{
		CurrentEquippedWeaponTag = InWeaponTagToRegister;
	}
}

ASL_WeaponBase* USL_PawnCombatComponent::GetCharacterCarriedWeaponByTag(FGameplayTag InWeaponTagToGet) const
{
	if (CharacterCarriedWeaponMap.Contains(InWeaponTagToGet))
	{
		if (ASL_WeaponBase* const* FoundWeapon = CharacterCarriedWeaponMap.Find(InWeaponTagToGet))
		{
			return *FoundWeapon;
		}
	}
	
	return nullptr;
}

ASL_WeaponBase* USL_PawnCombatComponent::GetCharacterCurrentEquippedWeapon() const
{
	if (!CurrentEquippedWeaponTag.IsValid()) return nullptr;
	
	return GetCharacterCarriedWeaponByTag(CurrentEquippedWeaponTag);
}

bool USL_PawnCombatComponent::IsMeleeHitWindowActive() const
{
	return bWeaponCollisionActive;
}

void USL_PawnCombatComponent::ToggleWeaponCollision(bool bShouldEnable, ESL_ToggleDamageType ToggleDamageType)
{
	if (ToggleDamageType == ESL_ToggleDamageType::CurrentEquippedWeapon)
	{
		ToggleCurrentEquippedWeaponCollision(bShouldEnable);
	}
	else
	{
		ToggleBodyCollisionBoxCollision(bShouldEnable, ToggleDamageType);
	}
}

void USL_PawnCombatComponent::ToggleCurrentEquippedWeaponCollision(bool bShouldEnable)
{
	ASL_WeaponBase* WeaponToToggle = GetCharacterCurrentEquippedWeapon();
	check(WeaponToToggle);
		
	UBoxComponent* CollisionBox = WeaponToToggle->GetWeaponCollisionBox();
	if (!CollisionBox) return;

	if (bShouldEnable)
	{
		CollisionBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		CollectAlreadyOverlappingHits(CollisionBox);

		bWeaponCollisionActive = true;
		LastWeaponTraceTransform = CollisionBox->GetComponentTransform();
		bHasLastWeaponTraceTransform = true;
		SetComponentTickEnabled(true);
	}
	else
	{
		CollisionBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		OverlappedActors.Empty();

		bWeaponCollisionActive = false;
		bHasLastWeaponTraceTransform = false;
		SetComponentTickEnabled(false);
	}
}

void USL_PawnCombatComponent::SweepCollisionBox(UBoxComponent* CollisionBox, bool& bHasLastTransform, FTransform& LastTransform)
{
	UWorld* World = GetWorld();
	APawn* OwnerPawn = GetOwningPawn();

	if (!CollisionBox || !World || !OwnerPawn) return;

	const FTransform CurrentTransform = CollisionBox->GetComponentTransform();
	const FVector End = CurrentTransform.GetLocation();
	const FVector Start = bHasLastTransform ? LastTransform.GetLocation() : End;
	const FQuat Rotation = CurrentTransform.GetRotation();
	const FVector BoxExtent = CollisionBox->GetScaledBoxExtent();

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(PawnMeleeSweep), false, OwnerPawn);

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

		// The death montage still has pawn collision on the mesh and capsule.
		if (USL_FunctionLibrary::NativeDoesActorHaveTag(HitPawn, SL_GameplayTags::Shared_Status_Death)) continue;

		if (USL_FunctionLibrary::NativeDoesActorHaveTag(HitPawn, SL_GameplayTags::Enemy_Status_Vanished)) continue;

		OnHitTargetActor(HitPawn);
	}

	LastTransform = CurrentTransform;
	bHasLastTransform = true;
}

void USL_PawnCombatComponent::CollectAlreadyOverlappingHits(UBoxComponent* CollisionBox)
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

		if (USL_FunctionLibrary::NativeDoesActorHaveTag(HitPawn, SL_GameplayTags::Shared_Status_Death)) continue;

		if (USL_FunctionLibrary::NativeDoesActorHaveTag(HitPawn, SL_GameplayTags::Enemy_Status_Vanished)) continue;

		OnHitTargetActor(HitPawn);
	}
}

void USL_PawnCombatComponent::ToggleBodyCollisionBoxCollision(bool bShouldEnable, ESL_ToggleDamageType ToggleDamageType) { }
void USL_PawnCombatComponent::OnHitTargetActor(AActor* HitActor) { }
void USL_PawnCombatComponent::OnWeaponPulledFromTargetActor(AActor* InteractedActor) { }