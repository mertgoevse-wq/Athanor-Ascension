// Copyright (c) 2026 Mert Cobanoglu. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "LaboratoryTypes.generated.h"

/**
 * Facility infrastructure tiers representing technological sophistication and procurement access.
 */
UENUM(BlueprintType)
enum class ELaboratoryTier : uint8
{
	ImprovisedField       UMETA(DisplayName = "Tier 1: Improvised / Field"),
	StandardAcademic      UMETA(DisplayName = "Tier 2: Standard Academic"),
	IndustrialFacility    UMETA(DisplayName = "Tier 3: Industrial / High-Tech"),
	FrontierClassified    UMETA(DisplayName = "Tier 4: Frontier / Classified")
};

/**
 * 14 scientific and alchemical disciplines represented in Athanor Ascension: Labcraft.
 */
UENUM(BlueprintType)
enum class ELaboratoryDiscipline : uint8
{
	ClandestineChemistry           UMETA(DisplayName = "Clandestine Chemistry"),
	AnalyticalChemistry            UMETA(DisplayName = "Analytical Chemistry"),
	EnvironmentalChemistry         UMETA(DisplayName = "Environmental & Soil Chemistry"),
	MaterialsScienceMetallurgy     UMETA(DisplayName = "Materials Science & Metallurgy"),
	ForensicChemistry              UMETA(DisplayName = "Forensic Chemistry"),
	RadiochemistryIsotopes         UMETA(DisplayName = "Radiochemistry & Isotope Separation"),
	HighEnergyPhysics              UMETA(DisplayName = "High-Energy & Particle Physics"),
	PharmacologyNeurochemistry     UMETA(DisplayName = "Pharmacology & Neurochemistry"),
	GeneticsCloning                UMETA(DisplayName = "Genetics & Molecular Cloning"),
	ChemicalBiologyFermentation    UMETA(DisplayName = "Chemical Biology & Bio-Fermentation"),
	PetrochemicalPolymer           UMETA(DisplayName = "Petrochemical & Polymer Engineering"),
	ExplosivesEnergetics           UMETA(DisplayName = "Explosives & Energetic Materials"),
	AstrochemistryPlanetary        UMETA(DisplayName = "Astrochemistry & Planetary Science"),
	AncientAlchemySpagyrics        UMETA(DisplayName = "Ancient Alchemy & Hermetic Spagyrics")
};

/**
 * Environmental containment and biosafety/cleanroom rating standards.
 */
UENUM(BlueprintType)
enum class EContainmentRating : uint8
{
	UnratedAmbient                 UMETA(DisplayName = "Unrated Ambient"),
	BiosafetyLevel1                UMETA(DisplayName = "BSL-1"),
	BiosafetyLevel2                UMETA(DisplayName = "BSL-2"),
	BiosafetyLevel3                UMETA(DisplayName = "BSL-3"),
	BiosafetyLevel4                UMETA(DisplayName = "BSL-4"),
	CleanroomISOClass1To4          UMETA(DisplayName = "ISO 14644 Class 1-4 (Ultra-Clean)"),
	CleanroomISOClass5To8          UMETA(DisplayName = "ISO 14644 Class 5-8 (Standard Clean)"),
	RadiologicalHotCell            UMETA(DisplayName = "Radiological Hot Cell (Shielded)"),
	ExtremeVacuumInertGlovebox     UMETA(DisplayName = "Ultra-High Vacuum / Inert Atmosphere")
};

/**
 * Utility grid infrastructure requirements for powering and maintaining laboratory equipment.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FLaboratoryUtilityRequirements
{
	GENERATED_BODY()

	/** Continuous electrical power budget in kilowatts (kW) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Utilities")
	double PowerKW = 10.0;

	/** Requires 480V 3-phase industrial power supply */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Utilities")
	bool bThreePhasePower = false;

	/** High-vacuum roughing/turbomolecular line manifold */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Utilities")
	bool bHighVacuumLine = false;

	/** High-purity inert gas supply (Argon 5.0 or Nitrogen 5.5) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Utilities")
	bool bInertGasLine = false;

	/** Closed-loop cryogenic liquid nitrogen/helium chilling (77 K / 4.2 K) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Utilities")
	bool bCryogenicCooling = false;

	/** Acid/toxic vapor exhaust with wet scrubber and charcoal filters */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Utilities")
	bool bScrubberExhaust = false;

	/** Demineralized / Milli-Q ultra-pure process water connection */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Utilities")
	bool bProcessWater = true;
};

/**
 * Pre-configured apparatus and hardware setup item within a laboratory space.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FLaboratoryEquipmentPreset
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Equipment")
	FName EquipmentIdentifier = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Equipment")
	FString DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Equipment")
	int32 Quantity = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Equipment")
	FGameplayTag MountLocationTag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Equipment")
	TMap<FName, FString> OperatingParameters;
};

/**
 * Starting chemical reagent or solvent stock in laboratory storage cabinets.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FLaboratoryReagentStock
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Reagent")
	FName ChemicalIdentifier = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Reagent")
	FString ChemicalFormula;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Reagent")
	double InitialQuantityMoles = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Reagent")
	FString PurityGrade;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Reagent")
	bool bHazardousStorage = false;
};

/**
 * Engineering controls and emergency safety installations present in the laboratory.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FLaboratorySafetyInfrastructure
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety")
	bool bEmergencyShower = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety")
	bool bEyewashFountain = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety")
	bool bFumeHood = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety")
	bool bBlastShield = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety")
	bool bClassDFireExtinguisher = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety")
	TArray<FName> StockedNeutralizingAgents;
};

/**
 * Complete definition for a specialized, fully equipped laboratory facility.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FLaboratoryDefinition
{
	GENERATED_BODY()

	/** Unique alphanumeric laboratory identifier (e.g., LAB-CLAND-001) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Laboratory")
	FName LabIdentifier = NAME_None;

	/** Full human-readable facility title */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Laboratory")
	FString DisplayName;

	/** Primary scientific or alchemical discipline */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Laboratory")
	ELaboratoryDiscipline Discipline = ELaboratoryDiscipline::AnalyticalChemistry;

	/** Technological and resource tier (1 through 4) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Laboratory")
	ELaboratoryTier Tier = ELaboratoryTier::StandardAcademic;

	/** Biological, radiological, or cleanroom containment rating */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Laboratory")
	EContainmentRating Containment = EContainmentRating::UnratedAmbient;

	/** High-fidelity physical description of the facility layout and ambiance */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Laboratory")
	FString Description;

	/** Baseline ambient temperature in Kelvin (default 293.15 K / 20°C) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Laboratory")
	double AmbientTemperatureK = 293.15;

	/** Baseline ambient pressure in bar (default 1.01325 bar) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Laboratory")
	double AmbientPressureBar = 1.01325;

	/** Utility grid power, gas, vacuum, and chilling requirements */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Laboratory")
	FLaboratoryUtilityRequirements Utilities;

	/** Default apparatus and modular glassware fixtures */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Laboratory")
	TArray<FLaboratoryEquipmentPreset> EquipmentPresets;

	/** List of installed analytical instrument suites */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Laboratory")
	TArray<FName> AnalyticalInstruments;

	/** Pre-stocked chemical reagents and consumables */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Laboratory")
	TArray<FLaboratoryReagentStock> InitialReagents;

	/** Safety engineering controls and emergency gear */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Laboratory")
	FLaboratorySafetyInfrastructure SafetyControls;
};
