#include "AbilitySystem/Abilities/Player/SL_GA_Player_Evade.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Characters/SL_PlayerCharacter.h"
#include "Effects/SL_EvadeSilhouette.h"
#include "GameplayTags/SL_GameplayTags.h"
#include "TimerManager.h"
#include "Utilities/SL_FunctionLibrary.h"

USL_GA_Player_Evade::USL_GA_Player_Evade()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;

	AbilityTags.AddTag(SL_GameplayTags::Player_Ability_Evade);
	ActivationOwnedTags.AddTag(SL_GameplayTags::Player_Status_Evading);
}

void USL_GA_Player_Evade::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	bEvadeFinished = false;

	UAnimMontage* EvadeMontage = SelectEvadeMontage();

	if (!EvadeMontage)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	StartEvadeInvincibility();
	SpawnEvadeSilhouette();

	UAbilityTask_PlayMontageAndWait* PlayMontageTask = UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(
		this,
		NAME_None,
		EvadeMontage,
		EvadePlayRate
	);
	
	if (PlayMontageTask)
	{
		PlayMontageTask->OnCompleted.AddDynamic(this, &USL_GA_Player_Evade::OnMontageCompleted);
		PlayMontageTask->OnBlendOut.AddDynamic(this, &USL_GA_Player_Evade::OnMontageCompleted);
		PlayMontageTask->OnInterrupted.AddDynamic(this, &USL_GA_Player_Evade::OnMontageCompleted);
		PlayMontageTask->OnCancelled.AddDynamic(this, &USL_GA_Player_Evade::OnMontageCompleted);
		PlayMontageTask->ReadyForActivation();
	}
	else
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
	}
}

void USL_GA_Player_Evade::EndAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	bool bReplicateEndAbility, bool bWasCancelled)
{
	ClearEvadeInvincibility();

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

UAnimMontage* USL_GA_Player_Evade::SelectEvadeMontage()
{
	ASL_PlayerCharacter* PlayerChar = GetPlayerCharacterFromActorInfo();

	if (!PlayerChar) return GetFallbackEvadeMontage();

	const FVector LastInput = PlayerChar->GetLastMovementInputVector();
	const FVector EvadeDirection = LastInput.IsNearlyZero(0.0001f)
		? -PlayerChar->GetActorForwardVector()
		: LastInput.GetSafeNormal2D();

	const FVector Forward = PlayerChar->GetActorForwardVector().GetSafeNormal2D();
	const FVector Right = PlayerChar->GetActorRightVector().GetSafeNormal2D();
	const float ForwardDot = FVector::DotProduct(EvadeDirection, Forward);
	const float RightDot = FVector::DotProduct(EvadeDirection, Right);
	const float AngleDegrees = FMath::RadiansToDegrees(FMath::Atan2(RightDot, ForwardDot));

	UAnimMontage* SelectedMontage = EvadeForwardMontage;

	if (AngleDegrees >= -22.5f && AngleDegrees < 22.5f)
	{
		SelectedMontage = EvadeForwardMontage;
	}
	else if (AngleDegrees >= 22.5f && AngleDegrees < 67.5f)
	{
		SelectedMontage = EvadeForwardRightMontage;
	}
	else if (AngleDegrees >= 67.5f && AngleDegrees < 112.5f)
	{
		SelectedMontage = EvadeRightMontage;
	}
	else if (AngleDegrees >= 112.5f && AngleDegrees < 157.5f)
	{
		SelectedMontage = EvadeBackRightMontage;
	}
	else if (AngleDegrees >= 157.5f || AngleDegrees < -157.5f)
	{
		SelectedMontage = EvadeBackMontage;
	}
	else if (AngleDegrees >= -157.5f && AngleDegrees < -112.5f)
	{
		SelectedMontage = EvadeBackLeftMontage;
	}
	else if (AngleDegrees >= -112.5f && AngleDegrees < -67.5f)
	{
		SelectedMontage = EvadeLeftMontage;
	}
	else
	{
		SelectedMontage = EvadeForwardLeftMontage;
	}

	return SelectedMontage ? SelectedMontage : GetFallbackEvadeMontage();
}

UAnimMontage* USL_GA_Player_Evade::GetFallbackEvadeMontage() const
{
	if (FallbackEvadeMontage) return FallbackEvadeMontage;

	if (EvadeBackMontage) return EvadeBackMontage;

	if (EvadeForwardMontage) return EvadeForwardMontage;

	return nullptr;
}

void USL_GA_Player_Evade::StartEvadeInvincibility()
{
	AActor* AvatarActor = GetAvatarActorFromActorInfo();

	if (!AvatarActor) return;

	if (!USL_FunctionLibrary::NativeDoesActorHaveTag(AvatarActor, SL_GameplayTags::Shared_Status_Invincible))
	{
		USL_FunctionLibrary::AddGameplayTagToActorIfNone(AvatarActor, SL_GameplayTags::Shared_Status_Invincible);
		bEvadeInvincibleActive = true;
	}

	if (!bEvadeInvincibleActive || InvincibleDuration <= 0.f) return;

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(
			InvincibleTimerHandle,
			this,
			&USL_GA_Player_Evade::OnInvincibleWindowFinished,
			InvincibleDuration,
			false
		);
	}
}

void USL_GA_Player_Evade::ClearEvadeInvincibility()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(InvincibleTimerHandle);
	}

	if (!bEvadeInvincibleActive) return;

	if (AActor* AvatarActor = GetAvatarActorFromActorInfo())
	{
		USL_FunctionLibrary::RemoveGameplayTagFromActorIfFound(AvatarActor, SL_GameplayTags::Shared_Status_Invincible);
	}

	bEvadeInvincibleActive = false;
}

void USL_GA_Player_Evade::SpawnEvadeSilhouette()
{
	ASL_PlayerCharacter* PlayerChar = GetPlayerCharacterFromActorInfo();
	UWorld* World = GetWorld();

	if (!PlayerChar || !World) return;

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = PlayerChar;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	ASL_EvadeSilhouette* Silhouette = World->SpawnActor<ASL_EvadeSilhouette>(
		ASL_EvadeSilhouette::StaticClass(),
		PlayerChar->GetActorTransform(),
		SpawnParams
	);

	if (!Silhouette) return;

	Silhouette->InitializeFromCharacter(
		PlayerChar,
		SilhouetteMaterial,
		SilhouetteHoldDuration,
		SilhouetteCatchUpDuration
	);
}

void USL_GA_Player_Evade::OnMontageCompleted()
{
	if (bEvadeFinished) return;

	bEvadeFinished = true;

	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}

void USL_GA_Player_Evade::OnInvincibleWindowFinished()
{
	ClearEvadeInvincibility();
}