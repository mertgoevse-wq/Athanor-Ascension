// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "WorldChemistry/WorldChemistryTypes.h"
#include "WorldChemistry/ChemicalSubstrateActor.h"
#include "WorldChemistry/EnvironmentalPlumeManager.h"

#if WITH_DEV_AUTOMATION_TESTS

// Integration Test: Spilled acid corrodes substrate, evolves toxic vapor plume, and is remediated
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWorldChemistryCoupledSpillPlumeIntegrationTest,
	"Labcraft.WorldChemistry.Integration.CoupledSpillPlumeAndRemediation",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FWorldChemistryCoupledSpillPlumeIntegrationTest::RunTest(const FString& Parameters)
{
	// 1. Arrange floor substrate and atmospheric plume manager
	AChemicalSubstrateActor* FloorSlab = NewObject<AChemicalSubstrateActor>();
	FloorSlab->InitialThickness_mm = 50.0f;
	FloorSlab->CurrentThickness_mm = 50.0f;

	UEnvironmentalPlumeManager* PlumeManager = NewObject<UEnvironmentalPlumeManager>();
	PlumeManager->SetHVACAirChangesPerHour(12.0f); // 12 ACH

	// 2. Deposit concentrated nitric acid spill on floor
	FChemicalSpillDeposit AcidSpill;
	AcidSpill.ChemicalID = TEXT("CHEM-HNO3-CONC");
	AcidSpill.Volume_mL = 250.0f;
	AcidSpill.Concentration_Molar = 15.8f;
	AcidSpill.Temperature_K = 310.0f;
	FloorSlab->ApplySpill(AcidSpill);

	// 3. Step corrosion: substrate begins digesting
	FloorSlab->SimulateCorrosionStep(60.0f);
	TestTrue(TEXT("Floor slab thickness decreased during acid digestion"), FloorSlab->CurrentThickness_mm < 50.0f);
	TestTrue(TEXT("Floor regime moved to active degradation"), FloorSlab->CurrentRegime != ECorrosionRegime::Pristine);

	// 4. Gas evolution: acid reaction produces NOx / CO2 vapor puff released at floor location
	const FVector FloorLocation(0.0f, 0.0f, 0.0f);
	PlumeManager->ReleaseGasPuff(TEXT("CHEM-NO2-GAS"), FloorLocation, 4.0f, FVector(0.0f, 0.0f, 20.0f), 46.0f);
	TestEqual(TEXT("Atmospheric plume manager registered 1 toxic puff"), PlumeManager->GetActivePuffCount(), 1);

	// 5. Measure toxic PPM at standing head height (160 cm above floor)
	const FVector HeadHeight(0.0f, 0.0f, 160.0f);
	PlumeManager->StepPlumeSimulation(1.0f);
	const float BreathingZonePPM = PlumeManager->SampleConcentrationPPM(HeadHeight, TEXT("CHEM-NO2-GAS"));
	TestTrue(TEXT("Toxic vapor should reach breathing zone"), BreathingZonePPM > 0.0f);

	// 6. Remediation step A: Neutralize floor spill with alkaline wash
	FloorSlab->NeutralizeSpill(500.0f, 8.0f); // 4.0 moles base > ~3.95 moles acid
	TestEqual(TEXT("Floor acid spills neutralized and purged"), FloorSlab->ActiveSpills.Num(), 0);

	const float ThicknessPostNeutralization = FloorSlab->CurrentThickness_mm;
	FloorSlab->SimulateCorrosionStep(100.0f);
	TestEqual(TEXT("Substrate digestion halted after neutralization"), FloorSlab->CurrentThickness_mm, ThicknessPostNeutralization);

	// 7. Remediation step B: Boost HVAC to maximum emergency purge (30 ACH)
	PlumeManager->SetHVACAirChangesPerHour(30.0f);
	PlumeManager->StepPlumeSimulation(60.0f);
	const float ClearedPPM = PlumeManager->SampleConcentrationPPM(HeadHeight, TEXT("CHEM-NO2-GAS"));
	TestTrue(TEXT("Breathing zone PPM must decrease dramatically after emergency HVAC purge"), ClearedPPM < BreathingZonePPM);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
