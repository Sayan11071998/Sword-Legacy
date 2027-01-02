#include "Components/Combat/SL_PlayerCombatComponent.h"
#include "Items/Weapons/SL_PlayerWeapon.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/Character.h"
#include "GameplayTags/SL_GameplayTags.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Settings/SL_GameUserSettings.h"
#include "Utilities/SL_FunctionLibrary.h"

void USL_PlayerCombatComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!bWeaponCollisionActive) return;

	TrySpeculativeAssistHit();
}

void USL_PlayerCombatComponent::SetMeleeHitAssistTarget(AActor* Target)
{
	MeleeHitAssistTarget = Target;
}

void USL_PlayerCombatComponent::SpawnHitBloodEffect(TObjectPtr<AActor> TargetActor)
{
	SpawnBloodEffect(BloodHitFX, TargetActor, GetOwningPawn());
}

void USL_PlayerCombatComponent::SpawnReceivedHitBloodEffect(TObjectPtr<AActor> Attacker)
{
	SpawnBloodEffect(BloodReceivedFX, GetOwningPawn(), Attacker);
}

void USL_PlayerCombatComponent::SpawnBloodEffect(TObjectPtr<UNiagaraSystem> BloodFX, TObjectPtr<AActor> Victim, TObjectPtr<AActor> Attacker)
{
	AActor* VictimActor = Victim.Get();
	AActor* AttackerActor = Attacker.Get();
	UNiagaraSystem* BloodSystem = BloodFX.Get();

	if (!BloodSystem || !VictimActor || !AttackerActor) return;

	const USL_GameUserSettings* GameUserSettings = USL_GameUserSettings::Get();

	if (GameUserSettings && !GameUserSettings->GetShowBloodEffects()) return;

	FVector Direction = (AttackerActor->GetActorLocation() - VictimActor->GetActorLocation()).GetSafeNormal();

	if (Direction.IsNearlyZero())
	{
		Direction = -VictimActor->GetActorForwardVector();
	}

	FVector ImpactPoint = VictimActor->GetActorLocation();

	if (const ACharacter* VictimCharacter = Cast<ACharacter>(VictimActor))
	{
		if (const UCapsuleComponent* Capsule = VictimCharacter->GetCapsuleComponent())
		{
			ImpactPoint += Direction * Capsule->GetScaledCapsuleRadius();
		}
		else
		{
			ImpactPoint += Direction * 40.f;
		}
	}
	else
	{
		ImpactPoint += Direction * 40.f;
	}

	ImpactPoint.Z += 50.f;

	UNiagaraFunctionLibrary::SpawnSystemAtLocation(
		GetWorld(),
		BloodSystem,
		ImpactPoint,
		(-Direction).Rotation()
	);
}

void USL_PlayerCombatComponent::TrySpeculativeAssistHit()
{
	AActor* AssistTarget = MeleeHitAssistTarget.Get();
	APawn* OwnerPawn = GetOwningPawn();

	if (!AssistTarget || !OwnerPawn || OverlappedActors.Contains(AssistTarget)) return;

	APawn* TargetPawn = Cast<APawn>(AssistTarget);

	if (!TargetPawn || !USL_FunctionLibrary::IsTargetPawnHostile(OwnerPawn, TargetPawn)) return;

	if (USL_FunctionLibrary::NativeDoesActorHaveTag(AssistTarget, SL_GameplayTags::Shared_Status_Death)) return;

	if (USL_FunctionLibrary::NativeDoesActorHaveTag(AssistTarget, SL_GameplayTags::Enemy_Status_Vanished)) return;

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
	if (!HitActor || USL_FunctionLibrary::NativeDoesActorHaveTag(HitActor, SL_GameplayTags::Shared_Status_Death)) return;

	if (USL_FunctionLibrary::NativeDoesActorHaveTag(HitActor, SL_GameplayTags::Enemy_Status_Vanished)) return;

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
	if (!InteractedActor || USL_FunctionLibrary::NativeDoesActorHaveTag(InteractedActor, SL_GameplayTags::Shared_Status_Death)) return;

	if (USL_FunctionLibrary::NativeDoesActorHaveTag(InteractedActor, SL_GameplayTags::Enemy_Status_Vanished)) return;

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