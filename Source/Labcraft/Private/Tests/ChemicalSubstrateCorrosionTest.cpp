// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "WorldChemistry/WorldChemistryTypes.h"
#include "WorldChemistry/ChemicalSubstrateActor.h"

#if WITH_DEV_AUTOMATION_TESTS

// Test 1: Baseline Arrhenius acid digestion and regime transition
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FChemicalSubstrateBaselineCorrosionTest,
	"Labcraft.WorldChemistry.Substrate.BaselineCorrosionAndRegime",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FChemicalSubstrateBaselineCorrosionTest::RunTest(const FString& Parameters)
{
	AChemicalSubstrateActor* Substrate = NewObject<AChemicalSubstrateActor>();
	TestNotNull(TEXT("Substrate actor should be instantiated"), Substrate);

	TestEqual(TEXT("Initial thickness is 50 mm"), Substrate->InitialThickness_mm, 50.0f);
	TestEqual(TEXT("Current thickness matches initial"), Substrate->CurrentThickness_mm, 50.0f);
	TestEqual(TEXT("Initial regime is Pristine"), Substrate->CurrentRegime, ECorrosionRegime::Pristine);
	TestEqual(TEXT("Initial degradation is 0%"), Substrate->GetDegradationPercentage(), 0.0f);

	// Apply 100 mL hot concentrated nitric acid spill
	FChemicalSpillDeposit NitricSpill;
	NitricSpill.ChemicalID = TEXT("CHEM-HNO3-CONC");
	NitricSpill.Volume_mL = 100.0f;
	NitricSpill.Concentration_Molar = 15.8f;
	NitricSpill.Temperature_K = 330.0f; // 57 C

	Substrate->ApplySpill(NitricSpill);
	TestEqual(TEXT("Active spills count is 1"), Substrate->ActiveSpills.Num(), 1);

	// Advance corrosion simulation over 200 seconds
	Substrate->SimulateCorrosionStep(200.0f);

	TestTrue(TEXT("Substrate thickness must be reduced"), Substrate->CurrentThickness_mm < 50.0f);
	TestTrue(TEXT("Degradation percentage is greater than 0"), Substrate->GetDegradationPercentage() > 0.0f);
	TestTrue(TEXT("Substrate regime has advanced past Pristine"), Substrate->CurrentRegime != ECorrosionRegime::Pristine);

	return true;
}

// Test 2: Stoichiometric base wash halts substrate digestion
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FChemicalSubstrateNeutralizationTest,
	"Labcraft.WorldChemistry.Substrate.StoichiometricNeutralization",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FChemicalSubstrateNeutralizationTest::RunTest(const FString& Parameters)
{
	AChemicalSubstrateActor* Substrate = NewObject<AChemicalSubstrateActor>();

	// Apply 100 mL of 2.0 M acid (0.2 moles H+)
	FChemicalSpillDeposit Spill;
	Spill.Volume_mL = 100.0f;
	Spill.Concentration_Molar = 2.0f;
	Spill.Temperature_K = 295.0f;
	Substrate->ApplySpill(Spill);

	// Neutralize with 200 mL of 1.0 M base wash (0.2 moles OH-)
	Substrate->NeutralizeSpill(200.0f, 1.0f);

	TestEqual(TEXT("All active acid spills should be neutralized and purged"), Substrate->ActiveSpills.Num(), 0);

	const float ThicknessBeforeTick = Substrate->CurrentThickness_mm;
	Substrate->SimulateCorrosionStep(500.0f);

	TestEqual(TEXT("Substrate thickness remains unchanged after complete neutralization"),
		Substrate->CurrentThickness_mm, ThicknessBeforeTick);

	return true;
}

// Test 3: Complete structural perforation and boundary clamping
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FChemicalSubstratePerforationTest,
	"Labcraft.WorldChemistry.Substrate.StructuralPerforation",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FChemicalSubstratePerforationTest::RunTest(const FString& Parameters)
{
	AChemicalSubstrateActor* Substrate = NewObject<AChemicalSubstrateActor>();
	Substrate->InitialThickness_mm = 0.05f; // Thin 50-micron barrier
	Substrate->CurrentThickness_mm = 0.05f;

	FChemicalSpillDeposit AggressiveSpill;
	AggressiveSpill.Volume_mL = 250.0f;
	AggressiveSpill.Concentration_Molar = 18.0f;
	AggressiveSpill.Temperature_K = 350.0f;
	Substrate->ApplySpill(AggressiveSpill);

	// Simulate heavy corrosion to complete perforation
	Substrate->SimulateCorrosionStep(100.0f);

	TestEqual(TEXT("Thickness clamped to exactly 0 mm"), Substrate->CurrentThickness_mm, 0.0f);
	TestEqual(TEXT("Degradation percentage is 100%"), Substrate->GetDegradationPercentage(), 100.0f);
	TestEqual(TEXT("Regime transitioned to CompletePerforation"), Substrate->CurrentRegime, ECorrosionRegime::CompletePerforation);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
