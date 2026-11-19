// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "WorldChemistryTypes.generated.h"

/**
 * Structural and architectural material substrates in laboratory and world environments.
 */
UENUM(BlueprintType)
enum class ESubstrateMaterialType : uint8
{
	BorosilicateGlass    UMETA(DisplayName = "Borosilicate Glass 3.3"),
	EpoxyResinLabWorktop UMETA(DisplayName = "Epoxy Resin Lab Bench"),
	StainlessSteel316L   UMETA(DisplayName = "Stainless Steel 316L"),
	ReinforcedConcrete   UMETA(DisplayName = "Reinforced Concrete Floor"),
	TreatedHardwood      UMETA(DisplayName = "Treated Alchemical Hardwood"),
	HumanSkinEpidermis   UMETA(DisplayName = "Human Epidermis (Tissue)")
};

/**
 * Visual and structural degradation stages of a corroded substrate.
 */
UENUM(BlueprintType)
enum class ECorrosionRegime : uint8
{
	Pristine,              // No visible degradation
	PassiveEtching,        // Surface gloss loss, micro-pitting
	ActiveDissolution,     // Visible thinning, bubbling effervescence
	StructuralSpalling,    // Deep pitting, crumbling, hole formation
	CompletePerforation    // Substrate completely eaten through
};

/**
 * Kinetic rate parameters for chemical corrosion against a specific material substrate.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FSubstrateCorrosionParameters
{
	GENERATED_BODY()

	/** Material substrate type */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Substrate|Corrosion")
	ESubstrateMaterialType SubstrateType = ESubstrateMaterialType::ReinforcedConcrete;

	/** Rate constant k_corr in (mm / (hour * (mol/L)^n)) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Substrate|Corrosion")
	float RateConstant_k = 0.05f;

	/** Reaction order with respect to acid/base concentration */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Substrate|Corrosion")
	float ReactionOrder_n = 1.0f;

	/** Arrhenius activation energy Ea in J/mol */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Substrate|Corrosion")
	float ActivationEnergy_Ea = 45000.0f; // 45 kJ/mol

	/** Effervescence gas emission factor (moles gas / mole substrate dissolved) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Substrate|Corrosion")
	float GasEvolutionFactor = 1.0f; // e.g. 1.0 mol CO2 per mol CaCO3
};

/**
 * State record of a chemical deposit/spill pooled onto an environmental surface.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FChemicalSpillDeposit
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spill|Properties")
	FString ChemicalID = TEXT("CHEM-HNO3-CONC");

	/** Pooled volume in milliliters */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spill|Properties")
	float Volume_mL = 100.0f;

	/** Molar concentration in mol/L */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spill|Properties")
	float Concentration_Molar = 15.8f; // ~68% Nitric Acid

	/** Solution pH (-1.0 to 14.0) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spill|Properties")
	float pH = -1.2f;

	/** Liquid temperature in Kelvin */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spill|Properties")
	float Temperature_K = 293.15f;

	/** Surface puddle radius in centimeters */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spill|Properties")
	float PuddleRadius_cm = 25.0f;
};
