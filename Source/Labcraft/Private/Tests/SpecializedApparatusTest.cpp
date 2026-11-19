// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Laboratories/LabWorkstationTypes.h"
#include "Laboratories/LabWorkstationActor.h"
#include "Laboratories/SpecializedApparatusActor.h"

#if WITH_DEV_AUTOMATION_TESTS

// Test 1: Apparatus utility requirement gating and activation
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpecializedApparatusActivationTest,
	"Labcraft.Facilities.Apparatus.ActivationAndPowerLoad",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSpecializedApparatusActivationTest::RunTest(const FString& Parameters)
{
	ALabWorkstationActor* Bench = NewObject<ALabWorkstationActor>();
	ASpecializedApparatusActor* Stirrer = NewObject<ASpecializedApparatusActor>();
	Stirrer->PowerRatingWatts = 500.0f;
	Stirrer->RequiredUtilities = EWorkstationUtilityFlags::ElectricalPower;

	// Turn on with powered bench
	const bool bTurnedOn = Stirrer->TurnOn(Bench);
	TestTrue(TEXT("Apparatus should power on with active electrical utility"), bTurnedOn);
	TestTrue(TEXT("Apparatus is running"), Stirrer->IsRunning());
	TestEqual(TEXT("Bench power draw should reflect 500 W"), Bench->UtilityState.PowerDrawWatts, 500.0f);

	// Turn off
	Stirrer->TurnOff(Bench);
	TestFalse(TEXT("Apparatus is no longer running"), Stirrer->IsRunning());
	TestEqual(TEXT("Bench power draw should return to 0 W"), Bench->UtilityState.PowerDrawWatts, 0.0f);

	return true;
}

// Test 2: Missing utility supply rejection
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpecializedApparatusMissingUtilityTest,
	"Labcraft.Facilities.Apparatus.MissingUtilityRejection",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSpecializedApparatusMissingUtilityTest::RunTest(const FString& Parameters)
{
	ALabWorkstationActor* Bench = NewObject<ALabWorkstationActor>();
	// Disable electrical power on bench
	Bench->SetUtilityEnabled(EWorkstationUtilityFlags::ElectricalPower, false);

	ASpecializedApparatusActor* Heater = NewObject<ASpecializedApparatusActor>();
	Heater->RequiredUtilities = EWorkstationUtilityFlags::ElectricalPower;

	const bool bActivated = Heater->TurnOn(Bench);
	TestFalse(TEXT("Apparatus activation must be rejected when utility line is disconnected"), bActivated);
	TestFalse(TEXT("Heater remains off"), Heater->IsRunning());

	return true;
}

// Test 3: Operational value interpolation and automatic emergency safety trip
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpecializedApparatusSafetyTripTest,
	"Labcraft.Facilities.Apparatus.EmergencySafetyTrip",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSpecializedApparatusSafetyTripTest::RunTest(const FString& Parameters)
{
	ALabWorkstationActor* Bench = NewObject<ALabWorkstationActor>();
	ASpecializedApparatusActor* Mantle = NewObject<ASpecializedApparatusActor>();
	Mantle->MaxOperatingValue = 500.0f;     // 500 C limit
	Mantle->MaxSafeOperatingValue = 400.0f; // 400 C safety trip threshold

	Mantle->TurnOn(Bench);

	// Set target operating value to 450 C (exceeds 400 C safe threshold)
	Mantle->SetTargetOperatingValue(450.0f);

	// Advance simulation over several seconds to allow temperature ramp
	for (int32 Step = 0; Step < 10; ++Step)
	{
		Mantle->UpdateApparatusState(1.0f, Bench);
		if (Mantle->bEmergencyShutdownTripped)
		{
			break;
		}
	}

	TestTrue(TEXT("Apparatus should trigger emergency trip when exceeding 400 C"), Mantle->bEmergencyShutdownTripped);
	TestFalse(TEXT("Apparatus is powered off after safety trip"), Mantle->IsRunning());
	TestEqual(TEXT("Bench power draw reset to 0 W after emergency trip"), Bench->UtilityState.PowerDrawWatts, 0.0f);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
