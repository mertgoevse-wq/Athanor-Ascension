// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "Progression/SkillProgressionTypes.h"
#include "Progression/LabcraftAttributeSet.h"
#include "SkillProgressionComponent.generated.h"

class UAbilitySystemComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnAbilityActivatedSignature, const FGameplayTag&, AbilityTag);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnAbilityCooldownExpiredSignature, const FGameplayTag&, CooldownTag);

/**
 * Actor component bridging gameplay progression, GAS attributes, tier perk buffs, and active abilities.
 */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class LABCRAFT_API USkillProgressionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USkillProgressionComponent();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Binds this component to an existing AbilitySystemComponent and AttributeSet */
	UFUNCTION(BlueprintCallable, Category = "Progression|GAS")
	void InitializeWithAbilitySystem(UAbilitySystemComponent* InASC, ULabcraftAttributeSet* InAttributeSet);

	/** Applies tier-based passive bonuses to the attribute set */
	UFUNCTION(BlueprintCallable, Category = "Progression|Perks")
	void ApplyTierPerkBuff(EDisciplineMasteryTier Tier);

	/** Resets all applied tier perk buffs back to baseline attributes */
	UFUNCTION(BlueprintCallable, Category = "Progression|Perks")
	void ResetAllPerks();

	/** Attempts to activate an experimental active ability governed by a cooldown tag */
	UFUNCTION(BlueprintCallable, Category = "Progression|Abilities")
	bool TryActivateExperimentalAbility(const FGameplayTag& AbilityTag, const FGameplayTag& CooldownTag, float CooldownDuration);

	/** Queries whether an ability is currently on cooldown */
	UFUNCTION(BlueprintPure, Category = "Progression|Abilities")
	bool IsAbilityOnCooldown(const FGameplayTag& CooldownTag) const;

	/** Clears an active cooldown tag */
	UFUNCTION(BlueprintCallable, Category = "Progression|Abilities")
	void ClearCooldown(const FGameplayTag& CooldownTag);

	/** Returns pointer to associated attribute set */
	UFUNCTION(BlueprintPure, Category = "Progression|GAS")
	ULabcraftAttributeSet* GetAttributeSet() const { return AttributeSet; }

	/** Broadcast when an active ability successfully activates */
	UPROPERTY(BlueprintAssignable, Category = "Progression|Events")
	FOnAbilityActivatedSignature OnAbilityActivated;

	/** Broadcast when an ability cooldown expires */
	UPROPERTY(BlueprintAssignable, Category = "Progression|Events")
	FOnAbilityCooldownExpiredSignature OnAbilityCooldownExpired;

protected:
	UPROPERTY()
	TObjectPtr<UAbilitySystemComponent> AbilitySystemComponent;

	UPROPERTY()
	TObjectPtr<ULabcraftAttributeSet> AttributeSet;

	/** Active cooldown timers mapped by cooldown tag */
	TMap<FGameplayTag, float> ActiveCooldownTimers;

	/** Active gameplay tags on this component */
	UPROPERTY()
	FGameplayTagContainer ActiveTags;
};
