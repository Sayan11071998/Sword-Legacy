#include "AnimNotifies/SL_ANS_SpecialDashCamera.h"
#include "AbilitySystem/Abilities/Player/SL_GA_Player_TargetLock.h"
#include "AbilitySystemComponent.h"
#include "Characters/SL_PlayerCharacter.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameplayTags/SL_GameplayTags.h"

void USL_ANS_SpecialDashCamera::NotifyBegin(
	USkeletalMeshComponent* MeshComp,
	UAnimSequenceBase* Animation,
	float TotalDuration,
	const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);

	ASL_PlayerCharacter* Player = MeshComp ? Cast<ASL_PlayerCharacter>(MeshComp->GetOwner()) : nullptr;

	if (!Player) return;

	const FGameplayTag StateTag = ActionStateTag.IsValid()
		? ActionStateTag
		: SL_GameplayTags::Player_ActionState_SpecialDash;

	const FVector PlayerLocation = Player->GetActorLocation();
	const FVector PlayerForward = Player->GetActorForwardVector().GetSafeNormal2D();

	FVector LookAtLocation = PlayerLocation + PlayerForward * ForwardLookDistance;
	LookAtLocation.Z = PlayerLocation.Z + LookAtHeightOffset;

	AActor* LockTarget = nullptr;
	if (const UAbilitySystemComponent* AbilitySystem = Player->GetAbilitySystemComponent())
	{
		for (const FGameplayAbilitySpec& AbilitySpec : AbilitySystem->GetActivatableAbilities())
		{
			if (!AbilitySpec.IsActive()) continue;

			for (UGameplayAbility* Instance : AbilitySpec.GetAbilityInstances())
			{
				const USL_GA_Player_TargetLock* TargetLock = Cast<USL_GA_Player_TargetLock>(Instance);

				if (!TargetLock || !TargetLock->IsActive()) continue;

				LockTarget = TargetLock->GetCurrentLockedActor();

				break;
			}

			if (LockTarget) break;
		}
	}

	if (LockTarget)
	{
		LookAtLocation = (PlayerLocation + LockTarget->GetActorLocation()) * 0.5f;
		LookAtLocation.Z = PlayerLocation.Z + LookAtHeightOffset;
	}

	FVector FightDirection = (LookAtLocation - PlayerLocation).GetSafeNormal2D();

	if (FightDirection.IsNearlyZero())
	{
		FightDirection = PlayerForward;
	}

	const FVector SideDirection = bPreferRightSide
		? FVector::CrossProduct(FVector::UpVector, FightDirection).GetSafeNormal()
		: FVector::CrossProduct(FightDirection, FVector::UpVector).GetSafeNormal();

	const FVector MidPoint = (PlayerLocation + LookAtLocation) * 0.5f;
	FVector CameraLocation = MidPoint + SideDirection * SideDistance;
	CameraLocation.Z = MidPoint.Z + CameraHeightOffset;

	Player->SetFixedCombatCamera(CameraLocation, LookAtLocation);
	Player->AddCameraActionState(StateTag);
}

void USL_ANS_SpecialDashCamera::NotifyEnd(
	USkeletalMeshComponent* MeshComp,
	UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyEnd(MeshComp, Animation, EventReference);

	ASL_PlayerCharacter* Player = MeshComp ? Cast<ASL_PlayerCharacter>(MeshComp->GetOwner()) : nullptr;

	if (!Player) return;

	const FGameplayTag StateTag = ActionStateTag.IsValid()
		? ActionStateTag
		: SL_GameplayTags::Player_ActionState_SpecialDash;

	Player->RemoveCameraActionState(StateTag);
	Player->ClearFixedCombatCamera();
}

FString USL_ANS_SpecialDashCamera::GetNotifyName_Implementation() const
{
	return TEXT("Special Dash Camera");
}