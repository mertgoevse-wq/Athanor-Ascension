// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Chembox/ChemboxUniversalTypes.h"
#include "Chembox/ChemboxUniversalSubsystem.h"

#if WITH_DEV_AUTOMATION_TESTS

// Test 1: Compound Cache and CAS Number Resolution
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FChemboxCompoundLookupTest,
	"Labcraft.Chembox.CompoundRegistrationAndLookup",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FChemboxCompoundLookupTest::RunTest(const FString& Parameters)
{
	UChemboxUniversalSubsystem* Subsystem = NewObject<UChemboxUniversalSubsystem>();
	Subsystem->Initialize(FSubsystemCollectionBase());

	TestTrue(TEXT("Baseline molecules populated"), Subsystem->GetCachedMoleculeCount() > 5);

	// Lookup by common name
	FChemboxMoleculeData Mol;
	bool bFoundName = Subsystem->FindCachedMolecule(TEXT("Water"), Mol);
	TestTrue(TEXT("Found water by name"), bFoundName);
	TestEqual(TEXT("Water CAS is 7732-18-5"), Mol.CASNumber, TEXT("7732-18-5"));
	TestNearlyEqual(TEXT("Water molecular weight is 18.015"), Mol.MolecularWeightGPerMol, 18.015f, 0.01f);

	// Lookup by CAS number
	bool bFoundCAS = Subsystem->FindCachedMolecule(TEXT("64-17-5"), Mol);
	TestTrue(TEXT("Found ethanol by CAS"), bFoundCAS);
	TestEqual(TEXT("CAS 64-17-5 is Ethanol"), Mol.CommonName, TEXT("Ethanol"));

	return true;
}

// Test 2: Standard Synthesis & Acid-Base Neutralization
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FChemboxNeutralizationAndEsterificationTest,
	"Labcraft.Chembox.StandardReactionsNeutralizationAndEsterification",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FChemboxNeutralizationAndEsterificationTest::RunTest(const FString& Parameters)
{
	UChemboxUniversalSubsystem* Subsystem = NewObject<UChemboxUniversalSubsystem>();
	Subsystem->Initialize(FSubsystemCollectionBase());

	// Test HCl + NaOH Neutralization
	TArray<FString> NeutralizationReactants = {TEXT("Hydrochloric Acid"), TEXT("Sodium Hydroxide")};
	FChemboxReactionPrediction NeutResult = Subsystem->SimulateUniversalReaction(NeutralizationReactants);

	TestTrue(TEXT("Neutralization is valid"), NeutResult.bIsValidReaction);
	TestEqual(TEXT("Forms 2 products"), NeutResult.Products.Num(), 2);
	TestNearlyEqual(TEXT("Neutralization delta H is -57.1 kJ/mol"), NeutResult.EnthalpyDeltaHKJPerMol, -57.1f, 0.1f);
	TestTrue(TEXT("Neutralization is exothermic"), NeutResult.bIsExothermic);

	// Test Aspirin Synthesis
	TArray<FString> AspirinReactants = {TEXT("Salicylic Acid"), TEXT("Acetic Anhydride")};
	FChemboxReactionPrediction AspirinResult = Subsystem->SimulateUniversalReaction(AspirinReactants);

	TestTrue(TEXT("Aspirin synthesis valid"), AspirinResult.bIsValidReaction);
	TestTrue(TEXT("Forms crystalline precipitate"), AspirinResult.bFormsPrecipitate);
	TestEqual(TEXT("Primary product is Aspirin"), AspirinResult.Products[0].MoleculeName, TEXT("Acetylsalicylic Acid (Aspirin)"));

	return true;
}

// Test 3: Universal Sandbox Reaction Prediction for Arbitrary Reactants
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FChemboxUniversalArbitraryPredictionTest,
	"Labcraft.Chembox.UniversalArbitraryReagentsSimulation",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FChemboxUniversalArbitraryPredictionTest::RunTest(const FString& Parameters)
{
	UChemboxUniversalSubsystem* Subsystem = NewObject<UChemboxUniversalSubsystem>();
	Subsystem->Initialize(FSubsystemCollectionBase());

	// Simulate completely arbitrary reactants without any predefined game recipe
	TArray<FString> CustomReactants = {TEXT("Luminol"), TEXT("Potassium Ferricyanide")};
	FChemboxReactionPrediction Prediction = Subsystem->SimulateUniversalReaction(CustomReactants, 310.0f, 2.0f);

	TestTrue(TEXT("Universal prediction generates valid physical simulation"), Prediction.bIsValidReaction);
	TestEqual(TEXT("Reactants recorded"), Prediction.Reactants.Num(), 2);
	TestEqual(TEXT("Product adduct generated"), Prediction.Products.Num(), 1);
	TestTrue(TEXT("Enthalpy calculated"), Prediction.EnthalpyDeltaHKJPerMol < 0.0f);
	TestTrue(TEXT("Activation energy calculated"), Prediction.ActivationEnergyEaKJPerMol > 0.0f);
	TestTrue(TEXT("Phenomenological description present"), Prediction.ColorTransition.Len() > 0);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
