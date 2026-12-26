#include "Level/SL_LevelPortal.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Pawn.h"
#include "GameplayTagContainer.h"
#include "NiagaraComponent.h"
#include "Particles/ParticleSystemComponent.h"
#include "Utilities/SL_FunctionLibrary.h"

ASL_LevelPortal::ASL_LevelPortal()
{
	PrimaryActorTick.bCanEverTick = false;

	PortalRoot = CreateDefaultSubobject<USceneComponent>(TEXT("PortalRoot"));
	SetRootComponent(PortalRoot);

	PortalTrigger = CreateDefaultSubobject<UBoxComponent>(TEXT("PortalTrigger"));
	PortalTrigger->SetupAttachment(PortalRoot);
	PortalTrigger->SetBoxExtent(FVector(70.f, 160.f, 180.f));
	PortalTrigger->SetRelativeLocation(FVector(0.f, 0.f, 180.f));
	PortalTrigger->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	PortalTrigger->SetCollisionObjectType(ECC_WorldDynamic);
	PortalTrigger->SetCollisionResponseToAllChannels(ECR_Ignore);
	PortalTrigger->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
	PortalTrigger->SetGenerateOverlapEvents(true);

	PortalSeal = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PortalSeal"));
	PortalSeal->SetupAttachment(PortalRoot);
	PortalSeal->SetRelativeLocation(FVector(0.f, 0.f, 180.f));
	PortalSeal->SetRelativeScale3D(FVector(0.35f, 3.2f, 3.6f));
	PortalSeal->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PortalSeal->SetCastShadow(false);

	PortalLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("PortalLight"));
	PortalLight->SetupAttachment(PortalRoot);
	PortalLight->SetRelativeLocation(FVector(80.f, 0.f, 200.f));
	PortalLight->SetIntensity(SealedLightIntensity);
	PortalLight->SetAttenuationRadius(700.f);
	PortalLight->SetLightColor(FLinearColor(0.45f, 0.62f, 1.f));
	PortalLight->SetCastShadows(false);

	PortalSurface = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PortalSurface"));
	PortalSurface->SetupAttachment(PortalRoot);
	PortalSurface->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PortalSurface->SetCastShadow(false);

	PortalParticles = CreateDefaultSubobject<UNiagaraComponent>(TEXT("PortalParticles"));
	PortalParticles->SetupAttachment(PortalRoot);
	PortalParticles->SetAutoActivate(false);

	PortalOpeningEffect = CreateDefaultSubobject<UParticleSystemComponent>(TEXT("PortalOpeningEffect"));
	PortalOpeningEffect->SetupAttachment(PortalRoot);
	PortalOpeningEffect->SetAutoActivate(false);

	PortalOpeningSound = CreateDefaultSubobject<UAudioComponent>(TEXT("PortalOpeningSound"));
	PortalOpeningSound->SetupAttachment(PortalRoot);
	PortalOpeningSound->SetAutoActivate(false);
}

void ASL_LevelPortal::BeginPlay()
{
	Super::BeginPlay();

	PortalTrigger->OnComponentBeginOverlap.AddDynamic(this, &ASL_LevelPortal::OnPortalOverlap);
	ApplySealedState();
}

void ASL_LevelPortal::OpenPortal()
{
	if (bPortalOpen) return;

	bPortalOpen = true;
	ApplyOpenState();
}

void ASL_LevelPortal::ApplySealedState()
{
	bPortalOpen = false;

	if (PortalSeal)
	{
		PortalSeal->SetVisibility(true);
	}

	if (PortalSurface)
	{
		PortalSurface->SetVisibility(false);
	}

	if (PortalParticles)
	{
		PortalParticles->DeactivateImmediate();
	}

	if (PortalOpeningEffect)
	{
		PortalOpeningEffect->DeactivateSystem();
	}

	if (PortalTrigger)
	{
		PortalTrigger->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		PortalTrigger->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
	}

	if (PortalLight)
	{
		PortalLight->SetIntensity(SealedLightIntensity);
	}
}

void ASL_LevelPortal::ApplyOpenState()
{
	if (PortalSeal)
	{
		PortalSeal->SetVisibility(false);
	}

	if (PortalSurface)
	{
		PortalSurface->SetVisibility(true);
	}

	if (PortalParticles && PortalParticles->GetAsset())
	{
		PortalParticles->Activate(true);
	}

	if (PortalOpeningEffect && PortalOpeningEffect->Template)
	{
		PortalOpeningEffect->ActivateSystem(true);
	}

	if (PortalOpeningSound && PortalOpeningSound->Sound)
	{
		PortalOpeningSound->Play();
	}

	if (PortalTrigger)
	{
		// The seal is gone, so the doorway only listens for the player walking through.
		PortalTrigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		PortalTrigger->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	}

	if (PortalLight)
	{
		PortalLight->SetIntensity(OpenLightIntensity);
	}
}

void ASL_LevelPortal::OnPortalOverlap(
	UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult)
{
	if (!bPortalOpen || bTravelStarted) return;

	const APawn* Pawn = Cast<APawn>(OtherActor);

	if (!Pawn || !Pawn->IsPlayerControlled()) return;

	TravelToNextLevel();
}

void ASL_LevelPortal::TravelToNextLevel()
{
	FGameplayTag NextLevelTag;

	if (!USL_FunctionLibrary::GetNextProgressionLevelTag(this, NextLevelTag))
	{
		UE_LOG(LogTemp, Warning, TEXT("Portal opened, but no next level is set in Level Progression."));
		return;
	}

	bTravelStarted = true;

	if (PortalSurface)
	{
		PortalSurface->SetVisibility(false);
	}

	if (PortalParticles)
	{
		PortalParticles->DeactivateImmediate();
	}

	USL_FunctionLibrary::OpenLevelByTagWithLoadingScreen(this, NextLevelTag);
}