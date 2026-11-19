// Copyright (c) 2026 Mert Cobanoglu. All Rights Reserved.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Laboratories/LaboratoryTypes.h"
#include "Laboratories/LaboratoryCatalogSubsystem.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLaboratoryCatalogTotalCountTest,
	"Labcraft.Facilities.Catalog.TotalCount",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLaboratoryCatalogTotalCountTest::RunTest(const FString& Parameters)
{
	ULaboratoryCatalogSubsystem* Catalog = NewObject<ULaboratoryCatalogSubsystem>();
	TestNotNull(TEXT("Catalog subsystem should be instantiated"), Catalog);

	Catalog->Initialize(*reinterpret_cast<FSubsystemCollectionBase*>(nullptr));

	const int32 TotalCount = Catalog->GetTotalLaboratoryCount();
	TestTrue(FString::Printf(TEXT("Catalog should contain at least 80+ laboratories (Actual: %d)"), TotalCount), TotalCount >= 84);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLaboratoryCatalogDisciplineCompletenessTest,
	"Labcraft.Facilities.Catalog.DisciplineCompleteness",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLaboratoryCatalogDisciplineCompletenessTest::RunTest(const FString& Parameters)
{
	ULaboratoryCatalogSubsystem* Catalog = NewObject<ULaboratoryCatalogSubsystem>();
	Catalog->Initialize(*reinterpret_cast<FSubsystemCollectionBase*>(nullptr));

	const TArray<ELaboratoryDiscipline> AllDisciplines = {
		ELaboratoryDiscipline::ClandestineChemistry,
		ELaboratoryDiscipline::AnalyticalChemistry,
		ELaboratoryDiscipline::EnvironmentalChemistry,
		ELaboratoryDiscipline::MaterialsScienceMetallurgy,
		ELaboratoryDiscipline::ForensicChemistry,
		ELaboratoryDiscipline::RadiochemistryIsotopes,
		ELaboratoryDiscipline::HighEnergyPhysics,
		ELaboratoryDiscipline::PharmacologyNeurochemistry,
		ELaboratoryDiscipline::GeneticsCloning,
		ELaboratoryDiscipline::ChemicalBiologyFermentation,
		ELaboratoryDiscipline::PetrochemicalPolymer,
		ELaboratoryDiscipline::ExplosivesEnergetics,
		ELaboratoryDiscipline::AstrochemistryPlanetary,
		ELaboratoryDiscipline::AncientAlchemySpagyrics
	};

	TestEqual(TEXT("There should be exactly 14 disciplines"), AllDisciplines.Num(), 14);

	for (ELaboratoryDiscipline Disc : AllDisciplines)
	{
		TArray<FLaboratoryDefinition> Labs = Catalog->GetLaboratoriesByDiscipline(Disc);
		TestTrue(FString::Printf(TEXT("Discipline %d must have at least 6 laboratories (Actual: %d)"), static_cast<int32>(Disc), Labs.Num()), Labs.Num() >= 6);

		for (const FLaboratoryDefinition& Lab : Labs)
		{
			TestFalse(FString::Printf(TEXT("Lab %s should have non-empty DisplayName"), *Lab.LabIdentifier.ToString()), Lab.DisplayName.IsEmpty());
			TestTrue(FString::Printf(TEXT("Lab %s temperature should be > 0 K"), *Lab.LabIdentifier.ToString()), Lab.AmbientTemperatureK > 0.0);
			TestTrue(FString::Printf(TEXT("Lab %s pressure should be > 0 bar"), *Lab.LabIdentifier.ToString()), Lab.AmbientPressureBar > 0.0);
			TestTrue(FString::Printf(TEXT("Lab %s should have equipment presets"), *Lab.LabIdentifier.ToString()), Lab.EquipmentPresets.Num() > 0);
		}
	}

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLaboratoryCatalogLookupAndFieldIntegrityTest,
	"Labcraft.Facilities.Catalog.LookupAndFieldIntegrity",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLaboratoryCatalogLookupAndFieldIntegrityTest::RunTest(const FString& Parameters)
{
	ULaboratoryCatalogSubsystem* Catalog = NewObject<ULaboratoryCatalogSubsystem>();
	Catalog->Initialize(*reinterpret_cast<FSubsystemCollectionBase*>(nullptr));

	FLaboratoryDefinition NmrLab;
	const bool bFound = Catalog->GetLaboratoryDefinition(TEXT("LAB-ANAL-001"), NmrLab);
	TestTrue(TEXT("LAB-ANAL-001 must exist in the catalog"), bFound);
	TestEqual(TEXT("DisplayName matches 900 MHz Cryo-NMR Facility"), NmrLab.DisplayName, TEXT("Central Metrology & 900 MHz Cryo-NMR Facility"));
	TestEqual(TEXT("Discipline is Analytical Chemistry"), NmrLab.Discipline, ELaboratoryDiscipline::AnalyticalChemistry);
	TestEqual(TEXT("Tier is FrontierClassified"), NmrLab.Tier, ELaboratoryTier::FrontierClassified);
	TestTrue(TEXT("Cryogenic cooling utility must be true for 900 MHz NMR"), NmrLab.Utilities.bCryogenicCooling);
	TestTrue(TEXT("High vacuum utility must be true for NMR"), NmrLab.Utilities.bHighVacuumLine);
	TestTrue(TEXT("Contains 900MHz NMR instrument"), NmrLab.AnalyticalInstruments.Contains(TEXT("NMR_900MHz_Spectrometer")));

	const FLaboratoryDefinition* Ptr = Catalog->FindLaboratoryPtr(TEXT("LAB-ANAL-001"));
	TestNotNull(TEXT("Direct pointer lookup should return valid pointer"), Ptr);
	TestEqual(TEXT("Pointer LabIdentifier matches"), Ptr->LabIdentifier, FName(TEXT("LAB-ANAL-001")));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLaboratoryCatalogAstrochemistryExtremeConditionsTest,
	"Labcraft.Facilities.Catalog.AstrochemistryExtremeConditions",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLaboratoryCatalogAstrochemistryExtremeConditionsTest::RunTest(const FString& Parameters)
{
	ULaboratoryCatalogSubsystem* Catalog = NewObject<ULaboratoryCatalogSubsystem>();
	Catalog->Initialize(*reinterpret_cast<FSubsystemCollectionBase*>(nullptr));

	// Test LAB-ASTRO-001 (Interstellar Ice Analog Chamber at 10 K and UHV)
	FLaboratoryDefinition InterstellarLab;
	TestTrue(TEXT("LAB-ASTRO-001 found"), Catalog->GetLaboratoryDefinition(TEXT("LAB-ASTRO-001"), InterstellarLab));
	TestNearlyEqual(TEXT("Interstellar chamber operates at 10.0 K"), InterstellarLab.AmbientTemperatureK, 10.0, 0.01);
	TestTrue(TEXT("Interstellar chamber operates under deep UHV (< 1e-9 bar)"), InterstellarLab.AmbientPressureBar <= 1e-9);
	TestTrue(TEXT("Requires high vacuum line"), InterstellarLab.Utilities.bHighVacuumLine);
	TestTrue(TEXT("Requires cryogenic cooling"), InterstellarLab.Utilities.bCryogenicCooling);

	// Test LAB-ASTRO-004 (Titan Lake Reactor at 94.15 K and 1.5 bar N2)
	FLaboratoryDefinition TitanLab;
	TestTrue(TEXT("LAB-ASTRO-004 found"), Catalog->GetLaboratoryDefinition(TEXT("LAB-ASTRO-004"), TitanLab));
	TestNearlyEqual(TEXT("Titan lake chamber operates at 94.15 K"), TitanLab.AmbientTemperatureK, 94.15, 0.01);
	TestNearlyEqual(TEXT("Titan lake chamber operates at 1.50 bar"), TitanLab.AmbientPressureBar, 1.50, 0.01);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLaboratoryCatalogRadiochemistrySafetyInfrastructureTest,
	"Labcraft.Facilities.Catalog.RadiochemistrySafetyInfrastructure",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLaboratoryCatalogRadiochemistrySafetyInfrastructureTest::RunTest(const FString& Parameters)
{
	ULaboratoryCatalogSubsystem* Catalog = NewObject<ULaboratoryCatalogSubsystem>();
	Catalog->Initialize(*reinterpret_cast<FSubsystemCollectionBase*>(nullptr));

	FLaboratoryDefinition HotCell;
	TestTrue(TEXT("LAB-RADIO-001 found"), Catalog->GetLaboratoryDefinition(TEXT("LAB-RADIO-001"), HotCell));
	TestEqual(TEXT("Containment is RadiologicalHotCell"), HotCell.Containment, EContainmentRating::RadiologicalHotCell);
	TestTrue(TEXT("Hot cell has emergency shower"), HotCell.SafetyControls.bEmergencyShower);
	TestTrue(TEXT("Hot cell has blast shield"), HotCell.SafetyControls.bBlastShield);
	TestTrue(TEXT("Hot cell has scrubber exhaust"), HotCell.Utilities.bScrubberExhaust);
	TestTrue(TEXT("Hot cell has Class D fire extinguisher"), HotCell.SafetyControls.bClassDFireExtinguisher);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLaboratoryCatalogFilterByTierAndContainmentTest,
	"Labcraft.Facilities.Catalog.FilterByTierAndContainment",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLaboratoryCatalogFilterByTierAndContainmentTest::RunTest(const FString& Parameters)
{
	ULaboratoryCatalogSubsystem* Catalog = NewObject<ULaboratoryCatalogSubsystem>();
	Catalog->Initialize(*reinterpret_cast<FSubsystemCollectionBase*>(nullptr));

	TArray<FLaboratoryDefinition> FrontierLabs = Catalog->GetLaboratoriesByTier(ELaboratoryTier::FrontierClassified);
	TestTrue(FString::Printf(TEXT("Should have multiple Frontier/Classified facilities (Actual: %d)"), FrontierLabs.Num()), FrontierLabs.Num() >= 12);

	TArray<FLaboratoryDefinition> ImprovisedLabs = Catalog->GetLaboratoriesByTier(ELaboratoryTier::ImprovisedField);
	TestTrue(FString::Printf(TEXT("Should have multiple Improvised/Field facilities (Actual: %d)"), ImprovisedLabs.Num()), ImprovisedLabs.Num() >= 6);

	TArray<FLaboratoryDefinition> GloveboxLabs = Catalog->GetLaboratoriesByContainment(EContainmentRating::ExtremeVacuumInertGlovebox);
	TestTrue(FString::Printf(TEXT("Should have multiple Extreme Vacuum / Glovebox facilities (Actual: %d)"), GloveboxLabs.Num()), GloveboxLabs.Num() >= 8);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
