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
	PrimaryActorTick.bCanEverTick = true;

	SilhouetteRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SilhouetteRoot"));
	SetRootComponent(SilhouetteRoot);

	SetActorEnableCollision(false);
	SetCanBeDamaged(false);
}

void ASL_EvadeSilhouette::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	ACharacter* Source = SourceCharacter.Get();

	if (!Source)
	{
		Destroy();
		return;
	}

	ElapsedTime += DeltaSeconds;

	if (ElapsedTime <= HoldDuration)
	{
		SetActorTransform(HoldTransform);
		return;
	}

	const float CatchUpAlpha = CatchUpDuration > 0.f
		? FMath::Clamp((ElapsedTime - HoldDuration) / CatchUpDuration, 0.f, 1.f)
		: 1.f;
	const float EasedAlpha = FMath::InterpEaseIn(0.f, 1.f, CatchUpAlpha, 2.f);

	const FVector NewLocation = FMath::Lerp(HoldTransform.GetLocation(), Source->GetActorLocation(), EasedAlpha);
	const FRotator NewRotation = FMath::Lerp(HoldTransform.Rotator(), Source->GetActorRotation(), EasedAlpha);
	SetActorLocationAndRotation(NewLocation, NewRotation);

	if (CatchUpAlpha >= 1.f)
	{
		Destroy();
	}
}

void ASL_EvadeSilhouette::InitializeFromCharacter(
	ACharacter* InSourceCharacter,
	UMaterialInterface* InSilhouetteMaterial,
	float InHoldDuration,
	float InCatchUpDuration)
{
	if (!InSourceCharacter)
	{
		Destroy();
		return;
	}

	SourceCharacter = InSourceCharacter;
	SilhouetteMaterial = InSilhouetteMaterial;
	HoldDuration = FMath::Max(InHoldDuration, 0.f);
	CatchUpDuration = FMath::Max(InCatchUpDuration, 0.f);
	HoldTransform = InSourceCharacter->GetActorTransform();
	SetActorTransform(HoldTransform);

	CaptureCharacterMeshes(InSourceCharacter);
	CaptureWeaponMesh(InSourceCharacter);
}

void ASL_EvadeSilhouette::CaptureCharacterMeshes(ACharacter* InSourceCharacter)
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

void ASL_EvadeSilhouette::CaptureWeaponMesh(ACharacter* InSourceCharacter)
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

void ASL_EvadeSilhouette::CaptureSkeletalMesh(USkeletalMeshComponent* SourceMesh)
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

USkeletalMeshComponent* ASL_EvadeSilhouette::GetPoseSourceMesh(USkeletalMeshComponent* SourceMesh) const
{
	if (!SourceMesh) return nullptr;

	if (USkeletalMeshComponent* LeaderMesh = Cast<USkeletalMeshComponent>(SourceMesh->LeaderPoseComponent.Get()))
	{
		return LeaderMesh;
	}

	return SourceMesh;
}

void ASL_EvadeSilhouette::CaptureStaticMesh(UStaticMeshComponent* SourceMesh)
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

void ASL_EvadeSilhouette::ApplySilhouetteMaterial(UMeshComponent* MeshComponent) const
{
	if (!MeshComponent || !SilhouetteMaterial) return;

	const int32 MaterialCount = MeshComponent->GetNumMaterials();

	for (int32 MaterialIndex = 0; MaterialIndex < MaterialCount; ++MaterialIndex)
	{
		MeshComponent->SetMaterial(MaterialIndex, SilhouetteMaterial);
	}
}

void ASL_EvadeSilhouette::ConfigureCapturedMesh(UMeshComponent* MeshComponent) const
{
	if (!MeshComponent) return;

	MeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	MeshComponent->SetCastShadow(false);
	MeshComponent->SetReceivesDecals(false);
	MeshComponent->SetCanEverAffectNavigation(false);
}

FTransform ASL_EvadeSilhouette::GetRelativeToSource(const USceneComponent* SourceComponent) const
{
	if (!SourceComponent) return FTransform::Identity;

	return SourceComponent->GetComponentTransform().GetRelativeTransform(HoldTransform);
}