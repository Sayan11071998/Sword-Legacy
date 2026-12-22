#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/Abilities/SL_PlayerGameplayAbility.h"
#include "SL_GA_Player_SpawnSheath.generated.h"

class UStaticMesh;

UCLASS()
class SWORD_LEGACY_API USL_GA_Player_SpawnSheath : public USL_PlayerGameplayAbility
{
	GENERATED_BODY()

public:
	USL_GA_Player_SpawnSheath();

protected:
	// ~ Begin UGameplayAbility Interface
	virtual void ActivateAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		const FGameplayEventData* TriggerEventData
	) override;
	// ~ End UGameplayAbility Interface

	UPROPERTY(EditDefaultsOnly, Category = "Sheath")
	TObjectPtr<UStaticMesh> SheathMesh;

	UPROPERTY(EditDefaultsOnly, Category = "Sheath")
	FName SocketName;

	UPROPERTY(EditDefaultsOnly, Category = "Sheath")
	FVector SheathScale = FVector(1.f, 1.f, 1.f);
};