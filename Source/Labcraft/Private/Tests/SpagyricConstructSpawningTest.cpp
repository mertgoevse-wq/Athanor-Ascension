// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Spagyric/SpagyricSummoningTypes.h"
#include "Spagyric/SpagyricPrimeProperties.h"
#include "Spagyric/AnimaConstructCharacter.h"

#if WITH_DEV_AUTOMATION_TESTS

// Test 1: AC-1 8 Distinct Archetype Stat Initialization
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpagyricArchetypeStatsTest,
    "Labcraft.Spagyric.ArchetypeStatsInitialization",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSpagyricArchetypeStatsTest::RunTest(const FString& Parameters)
{
    AAnimaConstructCharacter* Construct = NewObject<AAnimaConstructCharacter>();

    // Test Vitreous Glassware Carrier
    FAnimaMatrixFlask CarrierFlask;
    CarrierFlask.TargetClass = EAnimaConstructClass::VitreousGlasswareCarrier;
    CarrierFlask.MaxResonance = 1000.0f;
    CarrierFlask.CurrentResonance = 1000.0f;
    CarrierFlask.BaseUpkeepPerSecond = 1.0f;

    Construct->InitializeFromMatrixFlask(CarrierFlask, 10);
    TestEqual(TEXT("Class is Glassware Carrier"), Construct->GetConstructClass(), EAnimaConstructClass::VitreousGlasswareCarrier);
    TestTrue(TEXT("Glassware carrier has 100% vibration stabilization"), Construct->GetVibrationStabilizationFactor() >= 0.99f);
    TestTrue(TEXT("Glassware transport is immune to breakage"), Construct->IsGlasswareTransportImmune());
    TestEqual(TEXT("Carrier capacity is 25 kg"), Construct->GetCarryingCapacityKg(), 25.0f);

    // Test Galvanic Clockwork Golem
    FAnimaMatrixFlask GolemFlask;
    GolemFlask.TargetClass = EAnimaConstructClass::GalvanicClockworkGolem;
    GolemFlask.MaxResonance = 1500.0f;
    GolemFlask.CurrentResonance = 1500.0f;
    GolemFlask.BaseUpkeepPerSecond = 2.0f;

    Construct->InitializeFromMatrixFlask(GolemFlask, 25);
    TestEqual(TEXT("Class is Clockwork Golem"), Construct->GetConstructClass(), EAnimaConstructClass::GalvanicClockworkGolem);
    TestEqual(TEXT("Golem heavy cargo capacity is 120 kg"), Construct->GetCarryingCapacityKg(), 120.0f);

    return true;
}

// Test 2: AC-4 Thermal Coupling (Cryo-Nixie & Pyrosol Salamander)
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpagyricThermalCouplingTest,
    "Labcraft.Spagyric.ThermalCouplingCryoPyrosol",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSpagyricThermalCouplingTest::RunTest(const FString& Parameters)
{
    AAnimaConstructCharacter* Construct = NewObject<AAnimaConstructCharacter>();

    // Cryo-Nixie Condenser: cools down overheating vessel (e.g. from 380 K down towards 293 K)
    FAnimaMatrixFlask CryoFlask;
    CryoFlask.TargetClass = EAnimaConstructClass::CryoNixieCondenser;
    Construct->InitializeFromMatrixFlask(CryoFlask, 20);

    const float InitialHotTemp = 380.0f;
    const float TargetCoolTemp = 293.15f;
    const float CooledTemp = Construct->AbsorbThermalEnergy(InitialHotTemp, TargetCoolTemp, 1.0f);

    TestTrue(TEXT("Cryo-Nixie successfully cooled temperature"), CooledTemp < InitialHotTemp);
    TestTrue(TEXT("Temperature cooled towards target"), CooledTemp >= TargetCoolTemp);

    // Pyrosol Salamander: heats up cold vessel (e.g. from 293 K up towards 350 K)
    FAnimaMatrixFlask PyroFlask;
    PyroFlask.TargetClass = EAnimaConstructClass::PyrosolSalamander;
    Construct->InitializeFromMatrixFlask(PyroFlask, 20);

    const float HeatedTemp = Construct->ProvidePyrolysisHeat(293.15f, 350.0f, 1.0f);
    TestTrue(TEXT("Pyrosol Salamander heated vessel"), HeatedTemp > 293.15f);
    TestTrue(TEXT("Temperature heated towards target"), HeatedTemp <= 350.0f);

    return true;
}

// Test 3: Resonance Depletion and Dissolution Trigger
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpagyricResonanceDissolutionTest,
    "Labcraft.Spagyric.ResonanceDepletionAndDissolution",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSpagyricResonanceDissolutionTest::RunTest(const FString& Parameters)
{
    AAnimaConstructCharacter* Construct = NewObject<AAnimaConstructCharacter>();

    FAnimaMatrixFlask Flask;
    Flask.TargetClass = EAnimaConstructClass::AstralSpectralSkryer;
    Flask.CurrentResonance = 50.0f;
    Flask.MaxResonance = 1000.0f;
    Construct->InitializeFromMatrixFlask(Flask, 50);

    TestFalse(TEXT("Initially not dissolving"), Construct->GetRuntimeState().bIsDissolving);

    // Apply delta that reduces resonance to 0
    Construct->ApplyResonanceDelta(-60.0f);

    TestEqual(TEXT("Resonance clamped at zero"), Construct->GetRuntimeState().CurrentResonance, 0.0f);
    TestTrue(TEXT("Dissolution state active"), Construct->GetRuntimeState().bIsDissolving);

    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
