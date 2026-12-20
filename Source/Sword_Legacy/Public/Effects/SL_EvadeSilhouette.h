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

	virtual void Tick(float DeltaSeconds) override;

	void InitializeFromCharacter(
		ACharacter* InSourceCharacter,
		UMaterialInterface* InSilhouetteMaterial,
		float InHoldDuration,
		float InCatchUpDuration
	);

private:
	// Capture
	void CaptureCharacterMeshes(ACharacter* InSourceCharacter);
	void CaptureWeaponMesh(ACharacter* InSourceCharacter);
	void CaptureSkeletalMesh(USkeletalMeshComponent* SourceMesh);
	void CaptureStaticMesh(UStaticMeshComponent* SourceMesh);
	USkeletalMeshComponent* GetPoseSourceMesh(USkeletalMeshComponent* SourceMesh) const;

	// Mesh Setup
	void ApplySilhouetteMaterial(UMeshComponent* MeshComponent) const;
	void ConfigureCapturedMesh(UMeshComponent* MeshComponent) const;
	FTransform GetRelativeToSource(const USceneComponent* SourceComponent) const;

	float HoldDuration = 0.08f;
	float CatchUpDuration = 0.2f;
	float ElapsedTime = 0.f;
	FTransform HoldTransform = FTransform::Identity;

	UPROPERTY(VisibleAnywhere, Category = "Silhouette")
	TObjectPtr<USceneComponent> SilhouetteRoot;

	UPROPERTY()
	TWeakObjectPtr<ACharacter> SourceCharacter;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> SilhouetteMaterial;
};