// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Laboratories/LabWorkstationTypes.h"
#include "Laboratories/LabWorkstationActor.h"
#include "Laboratories/ContainmentAtmosphereVolume.h"

#if WITH_DEV_AUTOMATION_TESTS

// Test 1: Workbench snap mounting and dismounting logic
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLabWorkstationSnapMountingTest,
	"Labcraft.Facilities.Workstation.SnapMounting",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLabWorkstationSnapMountingTest::RunTest(const FString& Parameters)
{
	ALabWorkstationActor* Bench = NewObject<ALabWorkstationActor>();
	TestNotNull(TEXT("Workbench should instantiate"), Bench);

	AActor* ApparatusA = NewObject<AActor>();
	AActor* ApparatusB = NewObject<AActor>();

	// Mount ApparatusA into Slot_Center
	const bool bMountedFirst = Bench->MountApparatus(FName("Slot_Center"), ApparatusA);
	TestTrue(TEXT("Mounting into empty Slot_Center should succeed"), bMountedFirst);

	// Attempting to mount ApparatusB into the same occupied slot must fail
	const bool bMountedSecond = Bench->MountApparatus(FName("Slot_Center"), ApparatusB);
	TestFalse(TEXT("Mounting into occupied slot must fail"), bMountedSecond);

	// Dismount ApparatusA
	AActor* OutDismounted = nullptr;
	const bool bDismounted = Bench->DismountApparatus(FName("Slot_Center"), OutDismounted);
	TestTrue(TEXT("Dismounting from Slot_Center should succeed"), bDismounted);
	TestEqual(TEXT("Dismounted actor should match ApparatusA"), OutDismounted, ApparatusA);

	// Slot should now be available again
	const bool bMountedAfterClear = Bench->MountApparatus(FName("Slot_Center"), ApparatusB);
	TestTrue(TEXT("Mounting into cleared slot should succeed"), bMountedAfterClear);

	return true;
}

// Test 2: Electrical overload circuit breaker trip
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLabWorkstationCircuitBreakerTest,
	"Labcraft.Facilities.Workstation.CircuitBreakerTrip",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLabWorkstationCircuitBreakerTest::RunTest(const FString& Parameters)
{
	ALabWorkstationActor* Bench = NewObject<ALabWorkstationActor>();
	Bench->UtilityState.MaxRatedPowerWatts = 3000.0f; // 3 kW limit

	TestFalse(TEXT("Circuit breaker initially untripped"), Bench->UtilityState.bCircuitBreakerTripped);

	// Register 2000 W (safe load)
	Bench->RegisterPowerLoad(2000.0f);
	TestFalse(TEXT("2000 W under 3000 W limit should not trip breaker"), Bench->UtilityState.bCircuitBreakerTripped);
	TestTrue(TEXT("Power utility remains available"), Bench->HasUtility(EWorkstationUtilityFlags::ElectricalPower));

	// Register additional 1500 W (total 3500 W -> Exceeds 3000 W limit)
	Bench->RegisterPowerLoad(1500.0f);
	TestTrue(TEXT("Overcurrent load must trip circuit breaker"), Bench->UtilityState.bCircuitBreakerTripped);
	TestFalse(TEXT("Power utility cuts out when breaker is tripped"), Bench->HasUtility(EWorkstationUtilityFlags::ElectricalPower));

	// Reset attempt while still overloaded must fail
	Bench->ResetCircuitBreaker();
	TestTrue(TEXT("Resetting overloaded breaker should fail while load is high"), Bench->UtilityState.bCircuitBreakerTripped);

	// Remove load down to 1000 W
	Bench->UnregisterPowerLoad(2500.0f);
	Bench->ResetCircuitBreaker();
	TestFalse(TEXT("Resetting breaker succeeds once load is within safe capacity"), Bench->UtilityState.bCircuitBreakerTripped);
	TestTrue(TEXT("Power utility restored"), Bench->HasUtility(EWorkstationUtilityFlags::ElectricalPower));

	return true;
}

// Test 3: Analytical tare digital balance math
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLabWorkstationAnalyticalTareTest,
	"Labcraft.Facilities.Workstation.AnalyticalTareBalance",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLabWorkstationAnalyticalTareTest::RunTest(const FString& Parameters)
{
	ALabWorkstationActor* Bench = NewObject<ALabWorkstationActor>();

	// Initial tare offset is 0.0
	TestEqual(TEXT("Initial net weight with 0 tare"), Bench->ComputeNetWeight(125.5f), 125.5f);

	// Set tare offset for a 45.2 g glass beaker
	Bench->SetTare(45.2f);
	TestEqual(TEXT("Tare offset should be set to 45.2 g"), Bench->TareOffset_g, 45.2f);

	// Gross weight is 75.2 g (45.2 g beaker + 30.0 g reagent)
	const float NetWeight = Bench->ComputeNetWeight(75.2f);
	TestNearlyEqual(TEXT("Net weight should evaluate to exactly 30.0 g"), NetWeight, 30.0f, 1e-4f);

	return true;
}

// Test 4: Atmosphere containment volume inert gas purge kinetics
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FContainmentAtmospherePurgeTest,
	"Labcraft.Facilities.Atmosphere.InertPurgeKinetics",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FContainmentAtmospherePurgeTest::RunTest(const FString& Parameters)
{
	AContainmentAtmosphereVolume* GloveboxVolume = NewObject<AContainmentAtmosphereVolume>();

	TestEqual(TEXT("Initial atmosphere is ambient air"), GloveboxVolume->PurgeState, EAtmospherePurgeState::AmbientAir);
	TestFalse(TEXT("Initially not inert"), GloveboxVolume->IsInertAtmosphere());

	// Purge with ultra-pure Argon for 60 seconds
	GloveboxVolume->PurgeInertGas(EWorkstationUtilityFlags::InertArgonGas, 60.0f);

	TestTrue(TEXT("Atmosphere should be inert after 60s Argon purge"), GloveboxVolume->IsInertAtmosphere());
	TestEqual(TEXT("Purge state is InertArgonPurged"), GloveboxVolume->PurgeState, EAtmospherePurgeState::InertArgonPurged);
	TestTrue(TEXT("Oxygen content < 0.1 ppm"), GloveboxVolume->OxygenContent_ppm < 0.1f);
	TestTrue(TEXT("Moisture content < 0.1 ppm"), GloveboxVolume->MoistureContent_ppm < 0.1f);

	// Vent back to ambient
	GloveboxVolume->VentToAtmosphere();
	TestEqual(TEXT("Purge state restored to AmbientAir"), GloveboxVolume->PurgeState, EAtmospherePurgeState::AmbientAir);
	TestFalse(TEXT("Vented volume is no longer inert"), GloveboxVolume->IsInertAtmosphere());

	return true;
}

// Test 5: Hot cell lead shielding radiation attenuation
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FContainmentAtmosphereRadiationAttenuationTest,
	"Labcraft.Facilities.Atmosphere.RadiationShieldingAttenuation",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FContainmentAtmosphereRadiationAttenuationTest::RunTest(const FString& Parameters)
{
	AContainmentAtmosphereVolume* HotCell = NewObject<AContainmentAtmosphereVolume>();
	HotCell->LeadShielding_mm = 100.0f; // 100 mm lead shielding

	const float UnshieldedDose_mSv = 500.0f; // 500 mSv lethal dose
	const float AttenuatedDose = HotCell->ComputeAttenuatedDose(UnshieldedDose_mSv);

	// Expected attenuation: exp(-0.115 * 100) = exp(-11.5) approx 1.01e-5
	// Attenuated dose should be ~0.005 mSv (< 0.01 mSv)
	TestTrue(FString::Printf(TEXT("Dose should be attenuated to safe levels (Actual: %f mSv)"), AttenuatedDose), AttenuatedDose < 0.01f);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
