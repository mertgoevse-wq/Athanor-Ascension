// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#include "Progression/LabcraftAttributeSet.h"
#include "GameplayEffectExtension.h"

ULabcraftAttributeSet::ULabcraftAttributeSet()
	: DisciplineXPModifier(1.0f)
	, InventorySlotBonus(0.0f)
	, YieldRetentionBonus(0.0f)
	, PipettingPrecisionModifier(1.0f)
	, SafetyReactionWindowModifier(1.0f)
	, AethericResonance(1000.0f)
	, MaxAethericResonance(1000.0f)
{
}

void ULabcraftAttributeSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	Super::PreAttributeChange(Attribute, NewValue);

	if (Attribute == GetDisciplineXPModifierAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 1.0f, 3.0f);
	}
	else if (Attribute == GetInventorySlotBonusAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.0f, 20.0f);
	}
	else if (Attribute == GetYieldRetentionBonusAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.0f, 0.50f);
	}
	else if (Attribute == GetPipettingPrecisionModifierAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 1.0f, 2.5f);
	}
	else if (Attribute == GetSafetyReactionWindowModifierAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 1.0f, 2.5f);
	}
	else if (Attribute == GetMaxAethericResonanceAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 100.0f, 10000.0f);
	}
	else if (Attribute == GetAethericResonanceAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.0f, GetMaxAethericResonance());
	}
}

void ULabcraftAttributeSet::PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data)
{
	Super::PostGameplayEffectExecute(Data);

	if (Data.EvaluatedData.Attribute == GetDisciplineXPModifierAttribute())
	{
		SetDisciplineXPModifier(FMath::Clamp(GetDisciplineXPModifier(), 1.0f, 3.0f));
	}
	else if (Data.EvaluatedData.Attribute == GetInventorySlotBonusAttribute())
	{
		SetInventorySlotBonus(FMath::Clamp(GetInventorySlotBonus(), 0.0f, 20.0f));
	}
	else if (Data.EvaluatedData.Attribute == GetYieldRetentionBonusAttribute())
	{
		SetYieldRetentionBonus(FMath::Clamp(GetYieldRetentionBonus(), 0.0f, 0.50f));
	}
	else if (Data.EvaluatedData.Attribute == GetPipettingPrecisionModifierAttribute())
	{
		SetPipettingPrecisionModifier(FMath::Clamp(GetPipettingPrecisionModifier(), 1.0f, 2.5f));
	}
	else if (Data.EvaluatedData.Attribute == GetSafetyReactionWindowModifierAttribute())
	{
		SetSafetyReactionWindowModifier(FMath::Clamp(GetSafetyReactionWindowModifier(), 1.0f, 2.5f));
	}
	else if (Data.EvaluatedData.Attribute == GetMaxAethericResonanceAttribute())
	{
		SetMaxAethericResonance(FMath::Clamp(GetMaxAethericResonance(), 100.0f, 10000.0f));
		if (GetAethericResonance() > GetMaxAethericResonance())
		{
			SetAethericResonance(GetMaxAethericResonance());
		}
	}
	else if (Data.EvaluatedData.Attribute == GetAethericResonanceAttribute())
	{
		SetAethericResonance(FMath::Clamp(GetAethericResonance(), 0.0f, GetMaxAethericResonance()));
	}
}
