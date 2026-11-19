// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Progression/LabcraftAttributeSet.h"
#include "Progression/SkillProgressionComponent.h"
#include "GameplayTagContainer.h"

#if WITH_DEV_AUTOMATION_TESTS

// TC-SKILL-003-A: Passive tier perk attribute bonuses across all 5 tiers
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLabcraftGASTierPerkScalingTest,
	"Labcraft.Progression.GAS.TierPerkScaling",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLabcraftGASTierPerkScalingTest::RunTest(const FString& Parameters)
{
	USkillProgressionComponent* Component = NewObject<USkillProgressionComponent>();
	Component->InitializeWithAbilitySystem(nullptr, nullptr);

	ULabcraftAttributeSet* Attributes = Component->GetAttributeSet();
	TestNotNull(TEXT("Attribute set should be initialized"), Attributes);

	// Tier 1: +10% XP, +1 slot, 0% yield retention
	Component->ApplyTierPerkBuff(EDisciplineMasteryTier::Novice);
	TestNearlyEqual(TEXT("Tier 1 XP modifier should be 1.10"), Attributes->GetDisciplineXPModifier(), 1.10f, 1e-4f);
	TestEqual(TEXT("Tier 1 Inventory slot bonus should be 1"), Attributes->GetInventorySlotBonus(), 1.0f);
	TestNearlyEqual(TEXT("Tier 1 Yield retention bonus should be 0.0"), Attributes->GetYieldRetentionBonus(), 0.0f, 1e-4f);

	// Tier 2: +20% XP, +2 slots, +10% yield retention
	Component->ApplyTierPerkBuff(EDisciplineMasteryTier::Adept);
	TestNearlyEqual(TEXT("Tier 2 XP modifier should be 1.20"), Attributes->GetDisciplineXPModifier(), 1.20f, 1e-4f);
	TestEqual(TEXT("Tier 2 Inventory slot bonus should be 2"), Attributes->GetInventorySlotBonus(), 2.0f);
	TestNearlyEqual(TEXT("Tier 2 Yield retention bonus should be 0.10"), Attributes->GetYieldRetentionBonus(), 0.10f, 1e-4f);

	// Tier 3: +30% XP, +3 slots, +20% yield retention
	Component->ApplyTierPerkBuff(EDisciplineMasteryTier::Expert);
	TestNearlyEqual(TEXT("Tier 3 XP modifier should be 1.30"), Attributes->GetDisciplineXPModifier(), 1.30f, 1e-4f);
	TestEqual(TEXT("Tier 3 Inventory slot bonus should be 3"), Attributes->GetInventorySlotBonus(), 3.0f);
	TestNearlyEqual(TEXT("Tier 3 Yield retention bonus should be 0.20"), Attributes->GetYieldRetentionBonus(), 0.20f, 1e-4f);

	// Tier 4: +40% XP, +4 slots, +30% yield retention
	Component->ApplyTierPerkBuff(EDisciplineMasteryTier::Master);
	TestNearlyEqual(TEXT("Tier 4 XP modifier should be 1.40"), Attributes->GetDisciplineXPModifier(), 1.40f, 1e-4f);
	TestEqual(TEXT("Tier 4 Inventory slot bonus should be 4"), Attributes->GetInventorySlotBonus(), 4.0f);
	TestNearlyEqual(TEXT("Tier 4 Yield retention bonus should be 0.30"), Attributes->GetYieldRetentionBonus(), 0.30f, 1e-4f);

	// Tier 5: +50% XP, +5 slots, +40% yield retention
	Component->ApplyTierPerkBuff(EDisciplineMasteryTier::Grandmaster);
	TestNearlyEqual(TEXT("Tier 5 XP modifier should be 1.50"), Attributes->GetDisciplineXPModifier(), 1.50f, 1e-4f);
	TestEqual(TEXT("Tier 5 Inventory slot bonus should be 5"), Attributes->GetInventorySlotBonus(), 5.0f);
	TestNearlyEqual(TEXT("Tier 5 Yield retention bonus should be 0.40"), Attributes->GetYieldRetentionBonus(), 0.40f, 1e-4f);

	return true;
}

// TC-SKILL-003-B & TC-SKILL-003-C: Active ability execution and cooldown tag blocking
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLabcraftGASAbilityCooldownTest,
	"Labcraft.Progression.GAS.AbilityCooldownBlocking",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLabcraftGASAbilityCooldownTest::RunTest(const FString& Parameters)
{
	USkillProgressionComponent* Component = NewObject<USkillProgressionComponent>();
	Component->InitializeWithAbilitySystem(nullptr, nullptr);

	const FGameplayTag AbilityTag = FGameplayTag::RequestGameplayTag(FName("Ability.Labcraft.ReactionOptimization"), false);
	const FGameplayTag CooldownTag = FGameplayTag::RequestGameplayTag(FName("Cooldown.Ability.ReactionOptimization"), false);

	// Initial activation should succeed
	const bool bActivatedFirst = Component->TryActivateExperimentalAbility(AbilityTag, CooldownTag, 10.0f);
	TestTrue(TEXT("First activation of ability should succeed"), bActivatedFirst);
	TestTrue(TEXT("Cooldown tag should now be active"), Component->IsAbilityOnCooldown(CooldownTag));

	// Second activation during cooldown must be blocked
	const bool bActivatedSecond = Component->TryActivateExperimentalAbility(AbilityTag, CooldownTag, 10.0f);
	TestFalse(TEXT("Activation while on cooldown must be blocked"), bActivatedSecond);

	// Clear cooldown manually
	Component->ClearCooldown(CooldownTag);
	TestFalse(TEXT("Cooldown tag should be cleared"), Component->IsAbilityOnCooldown(CooldownTag));

	// Now activation succeeds again
	const bool bActivatedThird = Component->TryActivateExperimentalAbility(AbilityTag, CooldownTag, 5.0f);
	TestTrue(TEXT("Activation should succeed after clearing cooldown"), bActivatedThird);

	return true;
}

// TC-SKILL-003-D: Perk removal and attribute restoration on respec
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLabcraftGASPerkResetTest,
	"Labcraft.Progression.GAS.PerkResetRestoration",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLabcraftGASPerkResetTest::RunTest(const FString& Parameters)
{
	USkillProgressionComponent* Component = NewObject<USkillProgressionComponent>();
	Component->InitializeWithAbilitySystem(nullptr, nullptr);

	// Apply Grandmaster perks
	Component->ApplyTierPerkBuff(EDisciplineMasteryTier::Grandmaster);
	ULabcraftAttributeSet* Attributes = Component->GetAttributeSet();

	TestNearlyEqual(TEXT("XP modifier is 1.50 before reset"), Attributes->GetDisciplineXPModifier(), 1.50f, 1e-4f);
	TestEqual(TEXT("Inventory bonus is 5 before reset"), Attributes->GetInventorySlotBonus(), 5.0f);

	// Reset all perks
	Component->ResetAllPerks();

	TestNearlyEqual(TEXT("XP modifier must reset to 1.00"), Attributes->GetDisciplineXPModifier(), 1.00f, 1e-4f);
	TestEqual(TEXT("Inventory bonus must reset to 0.0"), Attributes->GetInventorySlotBonus(), 0.0f);
	TestNearlyEqual(TEXT("Yield retention bonus must reset to 0.0"), Attributes->GetYieldRetentionBonus(), 0.0f, 1e-4f);

	return true;
}

// TC-SKILL-003-E: Clamping bounds validation on ULabcraftAttributeSet
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLabcraftGASAttributeClampingTest,
	"Labcraft.Progression.GAS.AttributeClamping",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLabcraftGASAttributeClampingTest::RunTest(const FString& Parameters)
{
	ULabcraftAttributeSet* Attributes = NewObject<ULabcraftAttributeSet>();

	// Test DisciplineXPModifier clamping [1.0, 3.0]
	float TestVal = 5.0f;
	Attributes->PreAttributeChange(Attributes->GetDisciplineXPModifierAttribute(), TestVal);
	TestEqual(TEXT("DisciplineXPModifier should clamp high to 3.0"), TestVal, 3.0f);

	TestVal = 0.2f;
	Attributes->PreAttributeChange(Attributes->GetDisciplineXPModifierAttribute(), TestVal);
	TestEqual(TEXT("DisciplineXPModifier should clamp low to 1.0"), TestVal, 1.0f);

	// Test InventorySlotBonus clamping [0.0, 20.0]
	TestVal = 50.0f;
	Attributes->PreAttributeChange(Attributes->GetInventorySlotBonusAttribute(), TestVal);
	TestEqual(TEXT("InventorySlotBonus should clamp high to 20.0"), TestVal, 20.0f);

	TestVal = -10.0f;
	Attributes->PreAttributeChange(Attributes->GetInventorySlotBonusAttribute(), TestVal);
	TestEqual(TEXT("InventorySlotBonus should clamp low to 0.0"), TestVal, 0.0f);

	// Test YieldRetentionBonus clamping [0.0, 0.50]
	TestVal = 0.90f;
	Attributes->PreAttributeChange(Attributes->GetYieldRetentionBonusAttribute(), TestVal);
	TestEqual(TEXT("YieldRetentionBonus should clamp high to 0.50"), TestVal, 0.50f);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
