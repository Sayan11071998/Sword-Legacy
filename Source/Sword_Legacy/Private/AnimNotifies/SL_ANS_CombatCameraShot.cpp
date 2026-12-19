#include "AnimNotifies/SL_ANS_CombatCameraShot.h"
#include "Characters/SL_PlayerCharacter.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"

void USL_ANS_CombatCameraShot::NotifyBegin(
	USkeletalMeshComponent* MeshComp,
	UAnimSequenceBase* Animation,
	float TotalDuration,
	const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);

	if (!ActionStateTag.IsValid()) return;

	const UWorld* World = MeshComp ? MeshComp->GetWorld() : nullptr;
	if (!World || !World->IsGameWorld()) return;

	ASL_PlayerCharacter* Player = MeshComp ? Cast<ASL_PlayerCharacter>(MeshComp->GetOwner()) : nullptr;

	if (!Player) return;

	ApplyLiveCombatCameraShot(Player);
	Player->AddCameraActionState(ActionStateTag);
}

void USL_ANS_CombatCameraShot::NotifyTick(
	USkeletalMeshComponent* MeshComp,
	UAnimSequenceBase* Animation,
	float FrameDeltaTime,
	const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyTick(MeshComp, Animation, FrameDeltaTime, EventReference);

	if (!bUpdateEveryFrame || !ActionStateTag.IsValid()) return;

	const UWorld* World = MeshComp ? MeshComp->GetWorld() : nullptr;
	if (!World || !World->IsGameWorld()) return;

	ASL_PlayerCharacter* Player = MeshComp ? Cast<ASL_PlayerCharacter>(MeshComp->GetOwner()) : nullptr;

	if (!Player) return;

	ApplyLiveCombatCameraShot(Player);
}

void USL_ANS_CombatCameraShot::NotifyEnd(
	USkeletalMeshComponent* MeshComp,
	UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyEnd(MeshComp, Animation, EventReference);

	if (!ActionStateTag.IsValid()) return;

	const UWorld* World = MeshComp ? MeshComp->GetWorld() : nullptr;
	if (!World || !World->IsGameWorld()) return;

	ASL_PlayerCharacter* Player = MeshComp ? Cast<ASL_PlayerCharacter>(MeshComp->GetOwner()) : nullptr;

	if (!Player) return;

	Player->RemoveCameraActionState(ActionStateTag);
	Player->ClearFixedCombatCamera();
}

void USL_ANS_CombatCameraShot::ApplyLiveCombatCameraShot(ASL_PlayerCharacter* Player) const
{
	if (!Player) return;

	const FVector PlayerLocation = Player->GetActorLocation();
	const FVector PlayerForward = Player->GetActorForwardVector().GetSafeNormal2D();

	AActor* FocusTarget = Player->FindCombatCameraFocusTarget();

	FVector FightAnchor = PlayerLocation;
	FVector LookAtLocation = PlayerLocation + PlayerForward * ForwardLookDistance;
	LookAtLocation.Z = PlayerLocation.Z + LookAtHeightOffset;

	if (FocusTarget)
	{
		const FVector TargetLocation = FocusTarget->GetActorLocation();
		FightAnchor = (PlayerLocation + TargetLocation) * 0.5f;

		LookAtLocation = FMath::Lerp(PlayerLocation, TargetLocation, FMath::Clamp(LookAtEnemyBias, 0.f, 1.f));
		LookAtLocation.Z = FightAnchor.Z + LookAtHeightOffset;
	}

	FVector FightDirection = (LookAtLocation - PlayerLocation).GetSafeNormal2D();

	if (FightDirection.IsNearlyZero())
	{
		FightDirection = PlayerForward;
	}

	const FVector SideDirection = bPreferRightSide
		? FVector::CrossProduct(FVector::UpVector, FightDirection).GetSafeNormal()
		: FVector::CrossProduct(FightDirection, FVector::UpVector).GetSafeNormal();

	FVector CameraLocation = FightAnchor + SideDirection * SideDistance;
	CameraLocation.Z = FightAnchor.Z + CameraHeightOffset;

	Player->SetFixedCombatCamera(CameraLocation, LookAtLocation);
}

FString USL_ANS_CombatCameraShot::GetNotifyName_Implementation() const
{
	if (ActionStateTag.IsValid())
	{
		return FString::Printf(TEXT("Combat Camera: %s"), *ActionStateTag.ToString());
	}

	return TEXT("Combat Camera Shot");
}