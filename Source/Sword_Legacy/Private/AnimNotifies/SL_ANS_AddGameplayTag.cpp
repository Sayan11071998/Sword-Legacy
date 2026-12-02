#include "AnimNotifies/SL_ANS_AddGameplayTag.h"
#include "Components/SkeletalMeshComponent.h"
#include "Interfaces/SL_AnimNotifyTagReceiverInterface.h"

void USL_ANS_AddGameplayTag::NotifyBegin(
	USkeletalMeshComponent* MeshComp,
	UAnimSequenceBase* Animation,
	float TotalDuration,
	const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);

	if (!MeshComp || GameplayTags.IsEmpty()) return;

	AActor* Owner = MeshComp->GetOwner();

	if (!Owner || !Owner->GetClass()->ImplementsInterface(USL_AnimNotifyTagReceiverInterface::StaticClass())) return;

	ISL_AnimNotifyTagReceiverInterface::Execute_OnAnimNotifyAddGameplayTags(Owner, GameplayTags);
}

void USL_ANS_AddGameplayTag::NotifyEnd(
	USkeletalMeshComponent* MeshComp,
	UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyEnd(MeshComp, Animation, EventReference);

	if (!bRemoveOnEnd || !MeshComp || GameplayTags.IsEmpty()) return;

	AActor* Owner = MeshComp->GetOwner();

	if (!Owner || !Owner->GetClass()->ImplementsInterface(USL_AnimNotifyTagReceiverInterface::StaticClass())) return;

	ISL_AnimNotifyTagReceiverInterface::Execute_OnAnimNotifyRemoveGameplayTags(Owner, GameplayTags);
}

FString USL_ANS_AddGameplayTag::GetNotifyName_Implementation() const
{
	if (GameplayTags.Num() == 1)
	{
		return FString::Printf(TEXT("Add Tag: %s"), *GameplayTags.First().ToString());
	}

	if (GameplayTags.Num() > 1)
	{
		return FString::Printf(TEXT("Add Tags: %d"), GameplayTags.Num());
	}

	return Super::GetNotifyName_Implementation();
}