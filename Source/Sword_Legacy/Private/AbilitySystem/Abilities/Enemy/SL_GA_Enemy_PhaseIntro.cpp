#include "AbilitySystem/Abilities/Enemy/SL_GA_Enemy_PhaseIntro.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "AbilitySystemComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Characters/SL_PlayerCharacter.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameplayTags/SL_GameplayTags.h"
#include "Kismet/GameplayStatics.h"
#include "Utilities/SL_FunctionLibrary.h"

USL_GA_Enemy_PhaseIntro::USL_GA_Enemy_PhaseIntro()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;

	AbilityTags.AddTag(SL_GameplayTags::Enemy_Ability_PhaseIntro);

	ActivationOwnedTags.AddTag(SL_GameplayTags::Enemy_Status_Attacking);
	ActivationOwnedTags.AddTag(SL_GameplayTags::Enemy_Status_Unblockable);

	ActivationBlockedTags.AddTag(SL_GameplayTags::Shared_Status_Death);
}

void USL_GA_Enemy_PhaseIntro::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	bPhaseIntroFinished = false;
	bPresentationActive = false;
	LockedPlayer = nullptr;

	if (!PhaseIntroMontage)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	BeginPresentation();

	UAbilityTask_PlayMontageAndWait* PlayMontageTask = UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(
		this,
		NAME_None,
		PhaseIntroMontage
	);
	PlayMontageTask->OnCompleted.AddDynamic(this, &USL_GA_Enemy_PhaseIntro::OnPhaseIntroMontageFinished);
	PlayMontageTask->OnBlendOut.AddDynamic(this, &USL_GA_Enemy_PhaseIntro::OnPhaseIntroMontageFinished);
	PlayMontageTask->OnInterrupted.AddDynamic(this, &USL_GA_Enemy_PhaseIntro::OnPhaseIntroMontageFinished);
	PlayMontageTask->OnCancelled.AddDynamic(this, &USL_GA_Enemy_PhaseIntro::OnPhaseIntroMontageFinished);
	PlayMontageTask->ReadyForActivation();
}

void USL_GA_Enemy_PhaseIntro::EndAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	bool bReplicateEndAbility, bool bWasCancelled)
{
	EndPresentation();

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void USL_GA_Enemy_PhaseIntro::OnPhaseIntroMontageFinished()
{
	if (bPhaseIntroFinished) return;

	bPhaseIntroFinished = true;

	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}

void USL_GA_Enemy_PhaseIntro::BeginPresentation()
{
	AActor* EnemyAvatar = GetAvatarActorFromActorInfo();

	ASL_PlayerCharacter* Player = FindPlayerCharacter();

	if (!EnemyAvatar || !Player) return;

	bPresentationActive = true;
	LockedPlayer = Player;

	if (APlayerController* PlayerController = Cast<APlayerController>(Player->GetController()))
	{
		PlayerController->SetIgnoreMoveInput(true);
		PlayerController->SetIgnoreLookInput(true);
	}

	if (UCharacterMovementComponent* Movement = Player->GetCharacterMovement())
	{
		Movement->StopMovementImmediately();
	}

	CancelPlayerCombatAbilities(Player);

	if (USkeletalMeshComponent* CharacterMesh = Player->GetMesh())
	{
		if (UAnimInstance* AnimInstance = CharacterMesh->GetAnimInstance())
		{
			AnimInstance->StopAllMontages(0.1f);
		}
	}

	USL_FunctionLibrary::AddGameplayTagToActorIfNone(Player, SL_GameplayTags::Player_Status_PresentationLock);
	USL_FunctionLibrary::AddGameplayTagToActorIfNone(Player, SL_GameplayTags::Shared_Status_Invincible);
	USL_FunctionLibrary::AddGameplayTagToActorIfNone(EnemyAvatar, SL_GameplayTags::Shared_Status_Invincible);

	Player->CaptureFixedCombatCamera();
	Player->SetFixedCombatCameraLookAt(EnemyAvatar->GetActorLocation() + FVector(0.f, 0.f, CameraLookAtHeightOffset));
	Player->AddCameraActionState(SL_GameplayTags::Player_ActionState_BossPhaseIntro);
}

void USL_GA_Enemy_PhaseIntro::EndPresentation()
{
	if (!bPresentationActive) return;

	bPresentationActive = false;

	ASL_PlayerCharacter* Player = LockedPlayer.Get();
	AActor* EnemyAvatar = GetAvatarActorFromActorInfo();

	if (Player)
	{
		Player->ClearFixedCombatCamera();
		Player->RemoveCameraActionState(SL_GameplayTags::Player_ActionState_BossPhaseIntro);

		USL_FunctionLibrary::RemoveGameplayTagFromActorIfFound(Player, SL_GameplayTags::Player_Status_PresentationLock);
		USL_FunctionLibrary::RemoveGameplayTagFromActorIfFound(Player, SL_GameplayTags::Shared_Status_Invincible);

		if (APlayerController* PlayerController = Cast<APlayerController>(Player->GetController()))
		{
			PlayerController->SetIgnoreMoveInput(false);
			PlayerController->SetIgnoreLookInput(false);
		}
	}

	if (EnemyAvatar)
	{
		USL_FunctionLibrary::RemoveGameplayTagFromActorIfFound(EnemyAvatar, SL_GameplayTags::Shared_Status_Invincible);
	}

	LockedPlayer = nullptr;
}

ASL_PlayerCharacter* USL_GA_Enemy_PhaseIntro::FindPlayerCharacter() const
{
	if (APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(GetWorld(), 0))
	{
		return Cast<ASL_PlayerCharacter>(PlayerPawn);
	}

	return nullptr;
}

void USL_GA_Enemy_PhaseIntro::CancelPlayerCombatAbilities(ASL_PlayerCharacter* Player) const
{
	if (!Player) return;

	UAbilitySystemComponent* AbilitySystem = Player->GetAbilitySystemComponent();

	if (!AbilitySystem) return;

	FGameplayTagContainer CombatTags;
	CombatTags.AddTag(SL_GameplayTags::Player_Ability_Attack_Light_Katana);
	CombatTags.AddTag(SL_GameplayTags::Player_Ability_Attack_Heavy_Katana);
	CombatTags.AddTag(SL_GameplayTags::Player_Ability_Roll);
	CombatTags.AddTag(SL_GameplayTags::Player_Ability_Evade);
	CombatTags.AddTag(SL_GameplayTags::Player_Ability_Block);
	CombatTags.AddTag(SL_GameplayTags::Player_Ability_Parry);
	CombatTags.AddTag(SL_GameplayTags::Player_Ability_RageHeavyBlink);
	CombatTags.AddTag(SL_GameplayTags::Player_Ability_RageHeavenlyStrike);
	CombatTags.AddTag(SL_GameplayTags::Player_Ability_SpecialWeaponAbility_Light);
	CombatTags.AddTag(SL_GameplayTags::Player_Ability_SpecialWeaponAbility_Heavy);

	AbilitySystem->CancelAbilities(&CombatTags);
}