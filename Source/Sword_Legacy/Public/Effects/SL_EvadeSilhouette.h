#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SL_EvadeSilhouette.generated.h"

class ACharacter;
class UMaterialInterface;
class UMeshComponent;
class USceneComponent;
class USkeletalMeshComponent;
class UStaticMeshComponent;

UCLASS()
class SWORD_LEGACY_API ASL_EvadeSilhouette : public AActor
{
	GENERATED_BODY()

public:
	ASL_EvadeSilhouette();

	void InitializeFromCharacter(
		TObjectPtr<ACharacter> InSourceCharacter,
		TObjectPtr<UMaterialInterface> InSilhouetteMaterial,
		float InLifeDuration
	);

private:
	// Capture
	void CaptureCharacterMeshes(TObjectPtr<ACharacter> InSourceCharacter);
	void CaptureWeaponMesh(TObjectPtr<ACharacter> InSourceCharacter);
	void CaptureSkeletalMesh(TObjectPtr<USkeletalMeshComponent> SourceMesh);
	void CaptureStaticMesh(TObjectPtr<UStaticMeshComponent> SourceMesh);
	TObjectPtr<USkeletalMeshComponent> GetPoseSourceMesh(TObjectPtr<USkeletalMeshComponent> SourceMesh) const;

	// Mesh Setup
	void ApplySilhouetteMaterial(TObjectPtr<UMeshComponent> MeshComponent) const;
	void ConfigureCapturedMesh(TObjectPtr<UMeshComponent> MeshComponent) const;
	FTransform GetRelativeToSource(TObjectPtr<const USceneComponent> SourceComponent) const;

	FTransform HoldTransform = FTransform::Identity;

	UPROPERTY(VisibleAnywhere, Category = "Silhouette")
	TObjectPtr<USceneComponent> SilhouetteRoot;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> SilhouetteMaterial;
};