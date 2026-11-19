// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Character/LabcraftRPGTypes.h"
#include "Character/PhysicalDexterityComponent.h"

#if WITH_DEV_AUTOMATION_TESTS

// Test 1: Baseline physical dexterity state and initial tremor parameters
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicalDexterityBaselineTest,
	"Labcraft.RPG.Dexterity.BaselineStateAndTremor",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPhysicalDexterityBaselineTest::RunTest(const FString& Parameters)
{
	UPhysicalDexterityComponent* DexterityComp = NewObject<UPhysicalDexterityComponent>();
	TestNotNull(TEXT("Dexterity component instantiated"), DexterityComp);

	TestEqual(TEXT("Initial finger fitness is 100"), DexterityComp->DexterityState.FingerFitness, 100.0f);
	TestEqual(TEXT("Initial grip stamina is 100"), DexterityComp->DexterityState.GripStamina, 100.0f);
	TestEqual(TEXT("Initial jitter multiplier is 1.0"), DexterityComp->DexterityState.JitterMultiplier, 1.0f);
	TestEqual(TEXT("Base tremor amplitude is 0.10 mm"), DexterityComp->GetEffectiveTremorAmplitudeMM(), 0.10f);

	TestEqual(TEXT("Initial academic reputation is 0"), DexterityComp->GetReputation(EReputationFaction::AcademicRigor), 0.0f);
	TestEqual(TEXT("Initial commercial reputation is 0"), DexterityComp->GetReputation(EReputationFaction::IndustrialCommercial), 0.0f);
	TestEqual(TEXT("Initial clandestine reputation is 0"), DexterityComp->GetReputation(EReputationFaction::ClandestineDiscretion), 0.0f);

	return true;
}

// Test 2: Grip stamina depletion and tremor amplification under heavy physical fatigue
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicalDexterityStaminaFatigueTest,
	"Labcraft.RPG.Dexterity.GripStaminaFatigueDecay",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPhysicalDexterityStaminaFatigueTest::RunTest(const FString& Parameters)
{
	UPhysicalDexterityComponent* DexterityComp = NewObject<UPhysicalDexterityComponent>();

	const float InitialTremor = DexterityComp->GetEffectiveTremorAmplitudeMM();

	// Carry a 15 kg lead container for 3 seconds
	DexterityComp->ConsumeGripStamina(15.0f, 3.0f);

	TestTrue(TEXT("Grip stamina should be reduced below 100"), DexterityComp->DexterityState.GripStamina < 100.0f);
	TestTrue(TEXT("Jitter multiplier must increase with stamina deficit"), DexterityComp->DexterityState.JitterMultiplier > 1.0f);
	TestTrue(TEXT("Effective tremor amplitude must increase under fatigue"), DexterityComp->GetEffectiveTremorAmplitudeMM() > InitialTremor);

	// Drain stamina completely
	DexterityComp->ConsumeGripStamina(50.0f, 10.0f);
	TestEqual(TEXT("Stamina clamped to 0.0"), DexterityComp->DexterityState.GripStamina, 0.0f);

	return true;
}

// Test 3: Procedural 2D meniscus tremor generation and sub-microliter scaling
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicalDexterityMeniscusJitterTest,
	"Labcraft.RPG.Dexterity.MeniscusJitterOscillation",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPhysicalDexterityMeniscusJitterTest::RunTest(const FString& Parameters)
{
	UPhysicalDexterityComponent* DexterityComp = NewObject<UPhysicalDexterityComponent>();

	// Sample offset at t=0
	const FVector2D Offset0 = DexterityComp->CalculatePipetteMeniscusOffset(100.0f);

	// Step simulation clock
	DexterityComp->UpdateDexterity(0.05f); // 50 ms tick (half period of 10 Hz tremor)
	const FVector2D Offset1 = DexterityComp->CalculatePipetteMeniscusOffset(100.0f);

	TestNotEqual(TEXT("Meniscus offset must oscillate over time"), Offset0, Offset1);

	// Sub-microliter handling (<10 uL) scales amplitude
	const FVector2D MacroOffset = DexterityComp->CalculatePipetteMeniscusOffset(100.0f);
	const FVector2D MicroOffset = DexterityComp->CalculatePipetteMeniscusOffset(2.0f);

	TestTrue(TEXT("Sub-microliter transfer must have larger apparent meniscus jitter"),
		MicroOffset.Size() > MacroOffset.Size());

	return true;
}

// Test 4: Three-vector scientific reputation progression and boundaries
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicalDexterityReputationTest,
	"Labcraft.RPG.Dexterity.ThreeVectorReputationProgression",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPhysicalDexterityReputationTest::RunTest(const FString& Parameters)
{
	UPhysicalDexterityComponent* DexterityComp = NewObject<UPhysicalDexterityComponent>();

	DexterityComp->AddReputation(EReputationFaction::AcademicRigor, 250.0f);
	DexterityComp->AddReputation(EReputationFaction::IndustrialCommercial, 1500.0f);
	DexterityComp->AddReputation(EReputationFaction::ClandestineDiscretion, 50.0f);

	TestEqual(TEXT("Academic reputation reflects 250"), DexterityComp->GetReputation(EReputationFaction::AcademicRigor), 250.0f);
	TestEqual(TEXT("Industrial reputation reflects 1500"), DexterityComp->GetReputation(EReputationFaction::IndustrialCommercial), 1500.0f);
	TestEqual(TEXT("Clandestine reputation reflects 50"), DexterityComp->GetReputation(EReputationFaction::ClandestineDiscretion), 50.0f);

	// Test boundary clamp
	DexterityComp->AddReputation(EReputationFaction::AcademicRigor, 200000.0f);
	TestEqual(TEXT("Reputation clamped to 100,000 max"), DexterityComp->GetReputation(EReputationFaction::AcademicRigor), 100000.0f);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
