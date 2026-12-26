#include "Effects/SL_EvadeSilhouette.h"
#include "Components/Combat/SL_PawnCombatComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Character.h"
#include "Interfaces/SL_PawnCombatInterface.h"
#include "Items/Weapons/SL_WeaponBase.h"
#include "Materials/MaterialInterface.h"

ASL_EvadeSilhouette::ASL_EvadeSilhouette()
{
	PrimaryActorTick.bCanEverTick = false;

	SilhouetteRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SilhouetteRoot"));
	SetRootComponent(SilhouetteRoot);

	SetActorEnableCollision(false);
	SetCanBeDamaged(false);
}

void ASL_EvadeSilhouette::InitializeFromCharacter(
	TObjectPtr<ACharacter> InSourceCharacter,
	TObjectPtr<UMaterialInterface> InSilhouetteMaterial,
	float InLifeDuration)
{
	if (!InSourceCharacter)
	{
		Destroy();
		return;
	}

	SilhouetteMaterial = InSilhouetteMaterial;
	HoldTransform = InSourceCharacter->GetActorTransform();
	SetActorTransform(HoldTransform);

	CaptureCharacterMeshes(InSourceCharacter);
	CaptureWeaponMesh(InSourceCharacter);

	// The shadow stays at the evade start, then vanishes.
	SetLifeSpan(FMath::Max(InLifeDuration, 0.01f));
}

void ASL_EvadeSilhouette::CaptureCharacterMeshes(TObjectPtr<ACharacter> InSourceCharacter)
{
	TArray<USkeletalMeshComponent*> SkeletalMeshes;
	InSourceCharacter->GetComponents<USkeletalMeshComponent>(SkeletalMeshes);

	for (USkeletalMeshComponent* SourceMesh : SkeletalMeshes)
	{
		CaptureSkeletalMesh(SourceMesh);
	}

	TArray<UStaticMeshComponent*> StaticMeshes;
	InSourceCharacter->GetComponents<UStaticMeshComponent>(StaticMeshes);

	for (UStaticMeshComponent* SourceMesh : StaticMeshes)
	{
		CaptureStaticMesh(SourceMesh);
	}
}

void ASL_EvadeSilhouette::CaptureWeaponMesh(TObjectPtr<ACharacter> InSourceCharacter)
{
	ISL_PawnCombatInterface* CombatInterface = Cast<ISL_PawnCombatInterface>(InSourceCharacter);

	if (!CombatInterface) return;

	USL_PawnCombatComponent* CombatComponent = CombatInterface->GetPawnCombatComponent();

	if (!CombatComponent) return;

	ASL_WeaponBase* EquippedWeapon = CombatComponent->GetCharacterCurrentEquippedWeapon();

	if (!EquippedWeapon) return;

	if (USkeletalMeshComponent* WeaponSkeletalMesh = Cast<USkeletalMeshComponent>(EquippedWeapon->GetWeaponMesh()))
	{
		CaptureSkeletalMesh(WeaponSkeletalMesh);
		return;
	}

	CaptureStaticMesh(Cast<UStaticMeshComponent>(EquippedWeapon->GetWeaponMesh()));
}

void ASL_EvadeSilhouette::CaptureSkeletalMesh(TObjectPtr<USkeletalMeshComponent> SourceMesh)
{
	if (!SourceMesh || !SourceMesh->GetSkeletalMeshAsset() || !SourceMesh->IsVisible()) return;

	UPoseableMeshComponent* PoseableMesh = NewObject<UPoseableMeshComponent>(this);
	PoseableMesh->SetupAttachment(SilhouetteRoot);
	PoseableMesh->RegisterComponent();
	PoseableMesh->SetSkinnedAssetAndUpdate(SourceMesh->GetSkeletalMeshAsset());
	PoseableMesh->SetRelativeTransform(GetRelativeToSource(SourceMesh));

	// Modular parts follow the body mesh, and their own bone arrays stay empty.
	if (USkeletalMeshComponent* PoseSourceMesh = GetPoseSourceMesh(SourceMesh))
	{
		PoseableMesh->CopyPoseFromSkeletalComponent(PoseSourceMesh);
	}

	ConfigureCapturedMesh(PoseableMesh);
	ApplySilhouetteMaterial(PoseableMesh);
}

TObjectPtr<USkeletalMeshComponent> ASL_EvadeSilhouette::GetPoseSourceMesh(TObjectPtr<USkeletalMeshComponent> SourceMesh) const
{
	if (!SourceMesh) return nullptr;

	if (USkeletalMeshComponent* LeaderMesh = Cast<USkeletalMeshComponent>(SourceMesh->LeaderPoseComponent.Get()))
	{
		return LeaderMesh;
	}

	return SourceMesh;
}

void ASL_EvadeSilhouette::CaptureStaticMesh(TObjectPtr<UStaticMeshComponent> SourceMesh)
{
	if (!SourceMesh || !SourceMesh->GetStaticMesh() || !SourceMesh->IsVisible()) return;

	UStaticMeshComponent* StaticMesh = NewObject<UStaticMeshComponent>(this);
	StaticMesh->SetupAttachment(SilhouetteRoot);
	StaticMesh->RegisterComponent();
	StaticMesh->SetStaticMesh(SourceMesh->GetStaticMesh());
	StaticMesh->SetRelativeTransform(GetRelativeToSource(SourceMesh));
	ConfigureCapturedMesh(StaticMesh);
	ApplySilhouetteMaterial(StaticMesh);
}

void ASL_EvadeSilhouette::ApplySilhouetteMaterial(TObjectPtr<UMeshComponent> MeshComponent) const
{
	if (!MeshComponent || !SilhouetteMaterial) return;

	const int32 MaterialCount = MeshComponent->GetNumMaterials();

	for (int32 MaterialIndex = 0; MaterialIndex < MaterialCount; ++MaterialIndex)
	{
		MeshComponent->SetMaterial(MaterialIndex, SilhouetteMaterial);
	}
}

void ASL_EvadeSilhouette::ConfigureCapturedMesh(TObjectPtr<UMeshComponent> MeshComponent) const
{
	if (!MeshComponent) return;

	MeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	MeshComponent->SetCastShadow(false);
	MeshComponent->SetReceivesDecals(false);
	MeshComponent->SetCanEverAffectNavigation(false);
}

FTransform ASL_EvadeSilhouette::GetRelativeToSource(TObjectPtr<const USceneComponent> SourceComponent) const
{
	if (!SourceComponent) return FTransform::Identity;

	return SourceComponent->GetComponentTransform().GetRelativeTransform(HoldTransform);
}