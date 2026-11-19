// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#include "Progression/SkillProgressionComponent.h"
#include "AbilitySystemComponent.h"

USkillProgressionComponent::USkillProgressionComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void USkillProgressionComponent::BeginPlay()
{
	Super::BeginPlay();

	if (!AttributeSet)
	{
		AttributeSet = NewObject<ULabcraftAttributeSet>(this);
	}
}

void USkillProgressionComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	TArray<FGameplayTag> ExpiredTags;

	for (auto& Pair : ActiveCooldownTimers)
	{
		Pair.Value -= DeltaTime;
		if (Pair.Value <= 0.0f)
		{
			ExpiredTags.Add(Pair.Key);
		}
	}

	for (const FGameplayTag& Tag : ExpiredTags)
	{
		ClearCooldown(Tag);
	}
}

void USkillProgressionComponent::InitializeWithAbilitySystem(UAbilitySystemComponent* InASC, ULabcraftAttributeSet* InAttributeSet)
{
	AbilitySystemComponent = InASC;
	AttributeSet = InAttributeSet ? InAttributeSet : NewObject<ULabcraftAttributeSet>(this);

	if (AttributeSet)
	{
		AttributeSet->SetDisciplineXPModifier(1.0f);
		AttributeSet->SetInventorySlotBonus(0.0f);
		AttributeSet->SetYieldRetentionBonus(0.0f);
	}
}

void USkillProgressionComponent::ApplyTierPerkBuff(EDisciplineMasteryTier Tier)
{
	if (!AttributeSet)
	{
		AttributeSet = NewObject<ULabcraftAttributeSet>(this);
	}

	float XPMod = 1.0f;
	float SlotBonus = 0.0f;
	float YieldRetention = 0.0f;

	switch (Tier)
	{
	case EDisciplineMasteryTier::Novice:
		XPMod = 1.10f;
		SlotBonus = 1.0f;
		YieldRetention = 0.0f;
		break;
	case EDisciplineMasteryTier::Adept:
		XPMod = 1.20f;
		SlotBonus = 2.0f;
		YieldRetention = 0.10f;
		break;
	case EDisciplineMasteryTier::Expert:
		XPMod = 1.30f;
		SlotBonus = 3.0f;
		YieldRetention = 0.20f;
		break;
	case EDisciplineMasteryTier::Master:
		XPMod = 1.40f;
		SlotBonus = 4.0f;
		YieldRetention = 0.30f;
		break;
	case EDisciplineMasteryTier::Grandmaster:
		XPMod = 1.50f;
		SlotBonus = 5.0f;
		YieldRetention = 0.40f;
		break;
	default:
		break;
	}

	AttributeSet->SetDisciplineXPModifier(XPMod);
	AttributeSet->SetInventorySlotBonus(SlotBonus);
	AttributeSet->SetYieldRetentionBonus(YieldRetention);
}

void USkillProgressionComponent::ResetAllPerks()
{
	if (!AttributeSet)
	{
		return;
	}

	AttributeSet->SetDisciplineXPModifier(1.0f);
	AttributeSet->SetInventorySlotBonus(0.0f);
	AttributeSet->SetYieldRetentionBonus(0.0f);
}

bool USkillProgressionComponent::TryActivateExperimentalAbility(const FGameplayTag& AbilityTag, const FGameplayTag& CooldownTag, float CooldownDuration)
{
	if (IsAbilityOnCooldown(CooldownTag))
	{
		return false;
	}

	if (CooldownTag.IsValid() && CooldownDuration > 0.0f)
	{
		ActiveTags.AddTag(CooldownTag);
		ActiveCooldownTimers.Add(CooldownTag, CooldownDuration);
	}

	OnAbilityActivated.Broadcast(AbilityTag);
	return true;
}

bool USkillProgressionComponent::IsAbilityOnCooldown(const FGameplayTag& CooldownTag) const
{
	if (!CooldownTag.IsValid())
	{
		return false;
	}
	return ActiveTags.HasTag(CooldownTag);
}

void USkillProgressionComponent::ClearCooldown(const FGameplayTag& CooldownTag)
{
	if (!CooldownTag.IsValid())
	{
		return;
	}

	ActiveCooldownTimers.Remove(CooldownTag);
	ActiveTags.RemoveTag(CooldownTag);
	OnAbilityCooldownExpired.Broadcast(CooldownTag);
}
