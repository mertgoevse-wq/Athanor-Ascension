// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Spagyric/SpagyricSummoningTypes.h"
#include "Spagyric/SpagyricPrimeProperties.h"
#include "Spagyric/SpagyricInventoryBridge.h"
#include "Spagyric/SpagyricSummoningSubsystem.h"
#include "Inventory/LabcraftInventoryComponent.h"

#if WITH_DEV_AUTOMATION_TESTS

// Test 1: AC-1 Five Primes Representation and Thermodynamic Constants
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpagyricPrimePropertiesTest,
    "Labcraft.Spagyric.FivePrimesThermodynamics",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSpagyricPrimePropertiesTest::RunTest(const FString& Parameters)
{
    // 1. Vulkanischer Azurschwefel
    const FAlchemicalPrimeProperties Azurschwefel = FSpagyricPrimeRegistry::GetPrimeProperties(EAlchemicalPrime::VulkanischerAzurschwefel);
    TestEqual(TEXT("Azurschwefel name"), Azurschwefel.PrimeDisplayName, TEXT("Vulkanischer Azurschwefel"));
    TestNearlyEqual(TEXT("Azurschwefel enthalpy is -285 kJ/mol"), Azurschwefel.StandardEnthalpyKJPerMol, -285.0f, 0.1f);
    TestTrue(TEXT("Azurschwefel is volatile"), Azurschwefel.VolatilityIndex > 0.7f);
    TestTrue(TEXT("Azurschwefel has blue aura"), Azurschwefel.PrimeAuraColor.B > Azurschwefel.PrimeAuraColor.R);

    // 2. Rotes Quecksilber
    const FAlchemicalPrimeProperties Quecksilber = FSpagyricPrimeRegistry::GetPrimeProperties(EAlchemicalPrime::RotesQuecksilber);
    TestEqual(TEXT("Quecksilber name"), Quecksilber.PrimeDisplayName, TEXT("Rotes Quecksilber"));
    TestTrue(TEXT("Quecksilber has crimson aura"), Quecksilber.PrimeAuraColor.R > 0.8f);
    TestTrue(TEXT("Quecksilber has high matrix affinity"), Quecksilber.MatrixAffinityConstant >= 1.8f);

    // 3. Astrales Vitriolsalz
    const FAlchemicalPrimeProperties Vitriol = FSpagyricPrimeRegistry::GetPrimeProperties(EAlchemicalPrime::AstralesVitriolsalz);
    TestTrue(TEXT("Vitriolsalz is non-volatile solid"), Vitriol.VolatilityIndex <= 0.1f);
    TestNearlyEqual(TEXT("Vitriolsalz enthalpy is -450 kJ/mol"), Vitriol.StandardEnthalpyKJPerMol, -450.0f, 0.1f);

    // 4. Aetherischer Azoth
    const FAlchemicalPrimeProperties Azoth = FSpagyricPrimeRegistry::GetPrimeProperties(EAlchemicalPrime::AetherischerAzoth);
    TestTrue(TEXT("Azoth is hyper-volatile"), Azoth.VolatilityIndex >= 0.90f);
    TestEqual(TEXT("Azoth maximum matrix affinity"), Azoth.MatrixAffinityConstant, 2.0f);

    // 5. Terra Damnata
    const FAlchemicalPrimeProperties Terra = FSpagyricPrimeRegistry::GetPrimeProperties(EAlchemicalPrime::TerraDamnata);
    TestTrue(TEXT("Terra Damnata is inert slag"), Terra.VolatilityIndex <= 0.05f);
    TestNearlyEqual(TEXT("Terra Damnata enthalpy is -620 kJ/mol"), Terra.StandardEnthalpyKJPerMol, -620.0f, 0.1f);

    return true;
}

// Test 2: AC-2 Stoichiometry Solver and Deficit Reporting
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpagyricStoichiometryValidationTest,
    "Labcraft.Spagyric.StoichiometryValidationAndDeficits",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSpagyricStoichiometryValidationTest::RunTest(const FString& Parameters)
{
    // Test Glassware Carrier: requires Vitriolsalz 2.0, Quecksilber 1.0, Level 1, Purity 60%
    FSpagyricPrimeConcentration DeficientPool;
    DeficientPool.AstralesVitriolsalzMoles = 0.5f; // missing 1.5
    DeficientPool.RotesQuecksilberMoles = 1.0f;
    DeficientPool.AveragePurityPercentage = 95.0f;

    FString ErrorMsg;
    bool bSuccess = FSpagyricPrimeRegistry::ValidateStoichiometry(
        DeficientPool, EAnimaConstructClass::VitreousGlasswareCarrier, 5, ErrorMsg);

    TestFalse(TEXT("Deficient pool rejected"), bSuccess);
    TestTrue(TEXT("Error contains Astrales Vitriolsalz deficit"), ErrorMsg.Contains(TEXT("Astrales Vitriolsalz")));

    // Test Skill Level Gating: Cryo-Nixie requires level 10
    FSpagyricPrimeConcentration CryoPool;
    CryoPool.AetherischerAzothMoles = 2.0f;
    CryoPool.AstralesVitriolsalzMoles = 2.0f;
    CryoPool.AveragePurityPercentage = 85.0f;

    bool bLowLevelSuccess = FSpagyricPrimeRegistry::ValidateStoichiometry(
        CryoPool, EAnimaConstructClass::CryoNixieCondenser, 5, ErrorMsg);

    TestFalse(TEXT("Rejected due to low level"), bLowLevelSuccess);
    TestTrue(TEXT("Error specifies level requirement"), ErrorMsg.Contains(TEXT("Requires Level 10")));

    // Test Valid Synthesis at Level 10
    bool bHighLevelSuccess = FSpagyricPrimeRegistry::ValidateStoichiometry(
        CryoPool, EAnimaConstructClass::CryoNixieCondenser, 12, ErrorMsg);

    TestTrue(TEXT("Valid Cryo-Nixie stoichiometry approved"), bHighLevelSuccess);

    return true;
}

// Test 3: AC-3 Quadratic Resonance Scaling
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpagyricResonanceCapacityTest,
    "Labcraft.Spagyric.QuadraticResonanceScaling",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSpagyricResonanceCapacityTest::RunTest(const FString& Parameters)
{
    USpagyricSummoningSubsystem* Subsystem = NewObject<USpagyricSummoningSubsystem>();
    Subsystem->Initialize(FSubsystemCollectionBase());

    const float BaseCap = USpagyricSummoningSubsystem::GetBaseCapacityForClass(EAnimaConstructClass::PyrosolSalamander); // Base: 1200
    TestEqual(TEXT("Pyrosol Salamander base capacity is 1200"), BaseCap, 1200.0f);

    // 100% Purity at Skill Level 0: R_max = 1200 * (1.0)^2 * (1.0 + 0) = 1200
    FSpagyricPrimeConcentration Primes100;
    Primes100.AzurschwefelMoles = 3.0f;
    Primes100.RotesQuecksilberMoles = 2.0f;
    Primes100.AveragePurityPercentage = 100.0f;

    FAnimaMatrixFlask Flask100;
    FString Error;
    bool bOk100 = Subsystem->SynthesizeMatrixFlask(Primes100, EAnimaConstructClass::PyrosolSalamander, 15, Flask100, Error);
    TestTrue(TEXT("Synthesized 100% purity flask"), bOk100);
    // At level 15: 1200 * 1.0 * (1.0 + 0.15) = 1380
    TestNearlyEqual(TEXT("Resonance at level 15 100% is 1380"), Flask100.MaxResonance, 1380.0f, 1.0f);

    // 80% Purity at Skill Level 15: R_max = 1200 * (0.8)^2 * 1.15 = 1200 * 0.64 * 1.15 = 883.2
    FSpagyricPrimeConcentration Primes80;
    Primes80.AzurschwefelMoles = 3.0f;
    Primes80.RotesQuecksilberMoles = 2.0f;
    Primes80.AveragePurityPercentage = 80.0f;

    FAnimaMatrixFlask Flask80;
    bool bOk80 = Subsystem->SynthesizeMatrixFlask(Primes80, EAnimaConstructClass::PyrosolSalamander, 15, Flask80, Error);
    TestTrue(TEXT("Synthesized 80% purity flask"), bOk80);
    TestNearlyEqual(TEXT("Quadratic reduction: ~883.2 resonance"), Flask80.MaxResonance, 883.2f, 2.0f);

    return true;
}

// Test 4: AC-4 Inventory Bridge Synthesis, Packing, and Deconstruction Round-Trip
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpagyricInventoryRoundTripTest,
    "Labcraft.Spagyric.InventoryBridgeRoundTrip",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSpagyricInventoryRoundTripTest::RunTest(const FString& Parameters)
{
    ULabcraftInventoryComponent* Inventory = NewObject<ULabcraftInventoryComponent>();
    Inventory->InitializeCapacity(20, 100.0, 50.0);

    // Add raw prime lots to inventory
    FInventoryChemicalLot VitriolLot;
    VitriolLot.ChemicalId = PRIME_ID_ASTRALES_VITRIOL;
    VitriolLot.ChemicalName = TEXT("Astrales Vitriolsalz");
    VitriolLot.Moles = 10.0;
    VitriolLot.MassKg = 1.0;
    VitriolLot.VolumeLiters = 0.5;
    Inventory->AddChemicalReagent(VitriolLot);

    FInventoryChemicalLot QuecksilberLot;
    QuecksilberLot.ChemicalId = PRIME_ID_ROTES_QUECKSILBER;
    QuecksilberLot.ChemicalName = TEXT("Rotes Quecksilber");
    QuecksilberLot.Moles = 5.0;
    QuecksilberLot.MassKg = 0.8;
    QuecksilberLot.VolumeLiters = 0.2;
    Inventory->AddChemicalReagent(QuecksilberLot);

    // Verify scan detects available primes
    FSpagyricPrimeConcentration Scanned = USpagyricInventoryBridge::ScanPrimeInventory(Inventory);
    TestEqual(TEXT("Found 10 mol vitriol in inventory"), Scanned.AstralesVitriolsalzMoles, 10.0f);
    TestEqual(TEXT("Found 5 mol quecksilber in inventory"), Scanned.RotesQuecksilberMoles, 5.0f);

    // Synthesize and pack Vitreous Glassware Carrier flask (needs 2.0 vitriol, 1.0 quecksilber)
    FAnimaMatrixFlask GeneratedFlask;
    FGuid ItemGuid;
    FString ErrorMsg;
    bool bPacked = USpagyricInventoryBridge::SynthesizeAndPackMatrixFlask(
        Inventory, EAnimaConstructClass::VitreousGlasswareCarrier, 1, GeneratedFlask, ItemGuid, ErrorMsg);

    TestTrue(TEXT("Synthesize and pack into inventory succeeded"), bPacked);
    TestTrue(TEXT("Item instance GUID is valid"), ItemGuid.IsValid());
    TestEqual(TEXT("Inventory has 1 equipment item"), Inventory->GetEquipmentItems().Num(), 1);

    // Verify moles deducted: Vitriol remaining should be 8.0, Quecksilber 4.0
    double RemVitriol = Inventory->GetUnreservedChemicalMoles(PRIME_ID_ASTRALES_VITRIOL);
    double RemQuecksilber = Inventory->GetUnreservedChemicalMoles(PRIME_ID_ROTES_QUECKSILBER);
    TestNearlyEqual(TEXT("Vitriol reduced to 8.0 mol"), RemVitriol, 8.0, 0.01);
    TestNearlyEqual(TEXT("Quecksilber reduced to 4.0 mol"), RemQuecksilber, 4.0, 0.01);

    // Extract flask back from equipment item
    const FInventoryEquipmentItem* ItemInInv = Inventory->FindItem(ItemGuid);
    TestNotNull(TEXT("Item found in inventory"), ItemInInv);

    FAnimaMatrixFlask ExtractedFlask;
    bool bExtracted = USpagyricInventoryBridge::ExtractFlaskFromEquipmentItem(*ItemInInv, ExtractedFlask);
    TestTrue(TEXT("Extracted flask successfully"), bExtracted);
    TestEqual(TEXT("Target class preserved"), ExtractedFlask.TargetClass, EAnimaConstructClass::VitreousGlasswareCarrier);

    // Deconstruct flask back to reagents with 0.10 yield retention bonus (recovers 90%)
    bool bDeconstructed = USpagyricInventoryBridge::DeconstructFlaskToReagents(Inventory, ItemGuid, 0.10f, ErrorMsg);
    TestTrue(TEXT("Deconstruction succeeded"), bDeconstructed);
    TestEqual(TEXT("Equipment item removed from inventory"), Inventory->GetEquipmentItems().Num(), 0);

    // Recovered ~1.8 mol vitriol -> Total ~9.8 mol
    double FinalVitriol = Inventory->GetUnreservedChemicalMoles(PRIME_ID_ASTRALES_VITRIOL);
    TestTrue(TEXT("Reagents recovered to inventory"), FinalVitriol > 9.5);

    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
