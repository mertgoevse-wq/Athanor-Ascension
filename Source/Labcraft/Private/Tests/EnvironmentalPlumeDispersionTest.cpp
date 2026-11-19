// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "WorldChemistry/EnvironmentalPlumeManager.h"

#if WITH_DEV_AUTOMATION_TESTS

// Test 1: Gaussian puff release and spatial distance decay
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnvironmentalPlumeReleaseAndDispersionTest,
	"Labcraft.WorldChemistry.Plume.ReleaseAndSpatialDecay",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FEnvironmentalPlumeReleaseAndDispersionTest::RunTest(const FString& Parameters)
{
	UEnvironmentalPlumeManager* PlumeManager = NewObject<UEnvironmentalPlumeManager>();
	TestNotNull(TEXT("PlumeManager should be created"), PlumeManager);

	// Release 10 moles of NO2 gas at (0, 0, 100 cm)
	const FVector ReleasePoint(0.0f, 0.0f, 100.0f);
	PlumeManager->ReleaseGasPuff(TEXT("CHEM-NO2-GAS"), ReleasePoint, 10.0f, FVector::ZeroVector, 46.0f);

	TestEqual(TEXT("Active puff count is 1"), PlumeManager->GetActivePuffCount(), 1);

	// Advance 1 second to allow initial dispersion
	PlumeManager->StepPlumeSimulation(1.0f);

	// Concentration at release centroid
	const float CenterConcMolar = PlumeManager->SampleConcentrationMolar(ReleasePoint, TEXT("CHEM-NO2-GAS"));
	TestTrue(TEXT("Centroid concentration should be positive"), CenterConcMolar > 0.0f);

	// Concentration 10 meters away (1000 cm)
	const FVector FarPoint(1000.0f, 0.0f, 100.0f);
	const float FarConcMolar = PlumeManager->SampleConcentrationMolar(FarPoint, TEXT("CHEM-NO2-GAS"));

	TestTrue(TEXT("Far field concentration must be significantly lower than centroid"), FarConcMolar < (CenterConcMolar * 0.01f));

	return true;
}

// Test 2: Advection translation and HVAC dilution decay
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnvironmentalPlumeAdvectionAndHVACTest,
	"Labcraft.WorldChemistry.Plume.AdvectionAndHVACDilution",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FEnvironmentalPlumeAdvectionAndHVACTest::RunTest(const FString& Parameters)
{
	UEnvironmentalPlumeManager* PlumeManager = NewObject<UEnvironmentalPlumeManager>();
	// Set high ventilation rate: 36 ACH (0.01 / sec decay)
	PlumeManager->SetHVACAirChangesPerHour(36.0f);

	// Release puff with 50 cm/s velocity along +X
	const FVector Origin(0.0f, 0.0f, 0.0f);
	const FVector DriftVel(50.0f, 0.0f, 0.0f);
	PlumeManager->ReleaseGasPuff(TEXT("CHEM-CL2-GAS"), Origin, 5.0f, DriftVel, 71.0f);

	const float InitialPPM = PlumeManager->SampleConcentrationPPM(Origin, TEXT("CHEM-CL2-GAS"));
	TestTrue(TEXT("Initial PPM at origin should be positive"), InitialPPM > 0.0f);

	// Step simulation by 5 seconds
	PlumeManager->StepPlumeSimulation(5.0f);

	// The plume has translated towards +X and experienced HVAC dilution
	const float DilutedOriginPPM = PlumeManager->SampleConcentrationPPM(Origin, TEXT("CHEM-CL2-GAS"));
	TestTrue(TEXT("Origin PPM should decrease after advection and HVAC dilution"), DilutedOriginPPM < InitialPPM);

	return true;
}

// Test 3: Clear all plumes and zero concentration validation
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnvironmentalPlumeClearTest,
	"Labcraft.WorldChemistry.Plume.ClearPlumes",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FEnvironmentalPlumeClearTest::RunTest(const FString& Parameters)
{
	UEnvironmentalPlumeManager* PlumeManager = NewObject<UEnvironmentalPlumeManager>();

	PlumeManager->ReleaseGasPuff(TEXT("CHEM-NH3-GAS"), FVector::ZeroVector, 2.0f, FVector::ZeroVector);
	PlumeManager->ReleaseGasPuff(TEXT("CHEM-SO2-GAS"), FVector(100.0f, 0.0f, 0.0f), 3.0f, FVector::ZeroVector);

	TestEqual(TEXT("Active puff count is 2"), PlumeManager->GetActivePuffCount(), 2);

	PlumeManager->ClearAllPlumes();
	TestEqual(TEXT("Puff count should be 0 after clear"), PlumeManager->GetActivePuffCount(), 0);
	TestEqual(TEXT("Sample PPM is 0"), PlumeManager->SampleConcentrationPPM(FVector::ZeroVector, TEXT("CHEM-NH3-GAS")), 0.0f);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
