// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "AttributeSet.h"
#include "AbilitySystemComponent.h"
#include "LabcraftAttributeSet.generated.h"

#define ATTRIBUTE_ACCESSORS(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_GETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_SETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_INITTER(PropertyName)

/**
 * Gameplay Ability System attribute set governing chemical RPG character progression,
 * physical dexterity, yield retention, and discipline XP scaling.
 */
UCLASS()
class LABCRAFT_API ULabcraftAttributeSet : public UAttributeSet
{
	GENERATED_BODY()

public:
	ULabcraftAttributeSet();

	virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;
	virtual void PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data) override;

	/** Multiplier applied to raw XP earned across all disciplines [1.0, 3.0] */
	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Progression")
	FGameplayAttributeData DisciplineXPModifier;
	ATTRIBUTE_ACCESSORS(ULabcraftAttributeSet, DisciplineXPModifier)

	/** Extra inventory slots granted by mastery perks [0.0, 20.0] */
	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Inventory")
	FGameplayAttributeData InventorySlotBonus;
	ATTRIBUTE_ACCESSORS(ULabcraftAttributeSet, InventorySlotBonus)

	/** Yield retention bonus reducing spillage and degradation [0.0, 0.50] (0% to 50%) */
	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Chemistry")
	FGameplayAttributeData YieldRetentionBonus;
	ATTRIBUTE_ACCESSORS(ULabcraftAttributeSet, YieldRetentionBonus)

	/** Pipetting precision modifier reducing meniscus alignment jitter [1.0, 2.5] */
	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Dexterity")
	FGameplayAttributeData PipettingPrecisionModifier;
	ATTRIBUTE_ACCESSORS(ULabcraftAttributeSet, PipettingPrecisionModifier)

	/** Safety reaction window modifier extending thermal spike reaction time buffer [1.0, 2.5] */
	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Safety")
	FGameplayAttributeData SafetyReactionWindowModifier;
	ATTRIBUTE_ACCESSORS(ULabcraftAttributeSet, SafetyReactionWindowModifier)

	/** Current Aetheric Anima Resonance reserve powering spagyric constructs [0.0, MaxAethericResonance] */
	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Spagyric")
	FGameplayAttributeData AethericResonance;
	ATTRIBUTE_ACCESSORS(ULabcraftAttributeSet, AethericResonance)

	/** Maximum Aetheric Anima Resonance pool capacity [100.0, 10000.0] */
	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Spagyric")
	FGameplayAttributeData MaxAethericResonance;
	ATTRIBUTE_ACCESSORS(ULabcraftAttributeSet, MaxAethericResonance)
};
