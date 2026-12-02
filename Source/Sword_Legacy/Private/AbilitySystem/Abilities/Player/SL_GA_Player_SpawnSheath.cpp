#include "AbilitySystem/Abilities/Player/SL_GA_Player_SpawnSheath.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

USL_GA_Player_SpawnSheath::USL_GA_Player_SpawnSheath()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	AbilityActivationPolicy = ESL_AbilityActivationPolicy::OnGiven;
}

void USL_GA_Player_SpawnSheath::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	USkeletalMeshComponent* CharacterMesh = ActorInfo ? ActorInfo->SkeletalMeshComponent.Get() : nullptr;

	AActor* Avatar = GetAvatarActorFromActorInfo();

	if (!SheathMesh || !CharacterMesh || !Avatar) return;

	UStaticMeshComponent* Sheath = NewObject<UStaticMeshComponent>(Avatar);
	Sheath->SetStaticMesh(SheathMesh);
	Sheath->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Sheath->SetMobility(EComponentMobility::Movable);
	Sheath->RegisterComponent();

	const FAttachmentTransformRules AttachRules(
		EAttachmentRule::SnapToTarget,
		EAttachmentRule::SnapToTarget,
		EAttachmentRule::KeepWorld,
		true
	);

	Sheath->AttachToComponent(CharacterMesh, AttachRules, SocketName);
	Sheath->SetRelativeScale3D(SheathScale);
}