// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Spagyric/SpagyricSummoningTypes.h"
#include "SpagyricPrimeProperties.generated.h"

/**
 * Thermodynamic and alchemical properties of a single Alchemical Prime.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FAlchemicalPrimeProperties
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric|Thermodynamics")
    EAlchemicalPrime PrimeType = EAlchemicalPrime::VulkanischerAzurschwefel;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric|Thermodynamics")
    FString PrimeDisplayName = TEXT("Vulkanischer Azurschwefel");

    /** Standard formation enthalpy (kJ/mol) */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric|Thermodynamics")
    float StandardEnthalpyKJPerMol = -142.5f;

    /** Volatility index [0.0 = non-volatile crystal, 1.0 = hyper-volatile gas] */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric|Thermodynamics")
    float VolatilityIndex = 0.65f;

    /** Anima matrix affinity constant [0.5, 2.0] */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric|Thermodynamics")
    float MatrixAffinityConstant = 1.25f;

    /** Visual emissive flame/shimmer hex color */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric|Visual")
    FLinearColor PrimeAuraColor = FLinearColor(0.0f, 0.45f, 1.0f, 1.0f);
};

/**
 * Required stoichiometric recipe parameters for synthesizing a specific construct matrix.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FConstructMatrixRecipe
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric|Recipe")
    EAnimaConstructClass TargetClass = EAnimaConstructClass::VitreousGlasswareCarrier;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric|Recipe")
    float MinAzurschwefelMoles = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric|Recipe")
    float MinRotesQuecksilberMoles = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric|Recipe")
    float MinAstralesVitriolsalzMoles = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric|Recipe")
    float MinAetherischerAzothMoles = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric|Recipe")
    float MinTerraDamnataMoles = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric|Recipe")
    float MinRequiredPurity = 70.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric|Recipe")
    int32 RequiredSpagyricLevel = 1;
};

/**
 * Static registry and mathematical validator for Spagyric Primes and Matrix Recipes.
 */
class LABCRAFT_API FSpagyricPrimeRegistry
{
public:
    /** Returns thermodynamic properties for a given prime */
    static FAlchemicalPrimeProperties GetPrimeProperties(EAlchemicalPrime Prime)
    {
        FAlchemicalPrimeProperties Props;
        Props.PrimeType = Prime;

        switch (Prime)
        {
        case EAlchemicalPrime::VulkanischerAzurschwefel:
            Props.PrimeDisplayName = TEXT("Vulkanischer Azurschwefel");
            Props.StandardEnthalpyKJPerMol = -285.0f;
            Props.VolatilityIndex = 0.85f;
            Props.MatrixAffinityConstant = 1.4f;
            Props.PrimeAuraColor = FLinearColor(0.05f, 0.35f, 1.0f, 1.0f); // Vivid Azure Flame
            break;

        case EAlchemicalPrime::RotesQuecksilber:
            Props.PrimeDisplayName = TEXT("Rotes Quecksilber");
            Props.StandardEnthalpyKJPerMol = -90.8f;
            Props.VolatilityIndex = 0.45f;
            Props.MatrixAffinityConstant = 1.8f;
            Props.PrimeAuraColor = FLinearColor(0.85f, 0.05f, 0.12f, 1.0f); // Liquid Crimson Shimmer
            break;

        case EAlchemicalPrime::AstralesVitriolsalz:
            Props.PrimeDisplayName = TEXT("Astrales Vitriolsalz der Weisen");
            Props.StandardEnthalpyKJPerMol = -450.0f;
            Props.VolatilityIndex = 0.05f;
            Props.MatrixAffinityConstant = 1.5f;
            Props.PrimeAuraColor = FLinearColor(0.4f, 0.9f, 0.85f, 1.0f); // Crystalline Teal
            break;

        case EAlchemicalPrime::AetherischerAzoth:
            Props.PrimeDisplayName = TEXT("Ätherischer Azoth (Prima Materia)");
            Props.StandardEnthalpyKJPerMol = -120.0f;
            Props.VolatilityIndex = 0.95f;
            Props.MatrixAffinityConstant = 2.0f;
            Props.PrimeAuraColor = FLinearColor(0.95f, 0.9f, 1.0f, 0.9f); // Iridescent Opal
            break;

        case EAlchemicalPrime::TerraDamnata:
            Props.PrimeDisplayName = TEXT("Terra Damnata (Nigredo-Schlacke)");
            Props.StandardEnthalpyKJPerMol = -620.0f;
            Props.VolatilityIndex = 0.01f;
            Props.MatrixAffinityConstant = 1.1f;
            Props.PrimeAuraColor = FLinearColor(0.12f, 0.08f, 0.15f, 1.0f); // Obsidian Nigredo
            break;
        }

        return Props;
    }

    /** Returns stoichiometric recipe requirements for all 8 construct classes */
    static FConstructMatrixRecipe GetRecipeForClass(EAnimaConstructClass ConstructClass)
    {
        FConstructMatrixRecipe Recipe;
        Recipe.TargetClass = ConstructClass;

        switch (ConstructClass)
        {
        case EAnimaConstructClass::VitreousGlasswareCarrier:
            // Vitriolsalz (structure) + Rotes Quecksilber (fluidity)
            Recipe.MinAstralesVitriolsalzMoles = 2.0f;
            Recipe.MinRotesQuecksilberMoles = 1.0f;
            Recipe.MinRequiredPurity = 60.0f;
            Recipe.RequiredSpagyricLevel = 1;
            break;

        case EAnimaConstructClass::CryoNixieCondenser:
            // Azoth (phase shift) + Vitriolsalz (cooling crystal)
            Recipe.MinAetherischerAzothMoles = 1.5f;
            Recipe.MinAstralesVitriolsalzMoles = 2.0f;
            Recipe.MinRequiredPurity = 70.0f;
            Recipe.RequiredSpagyricLevel = 10;
            break;

        case EAnimaConstructClass::PyrosolSalamander:
            // Azurschwefel (pyrolysis flame) + Rotes Quecksilber (catalysis)
            Recipe.MinAzurschwefelMoles = 2.5f;
            Recipe.MinRotesQuecksilberMoles = 1.0f;
            Recipe.MinRequiredPurity = 70.0f;
            Recipe.RequiredSpagyricLevel = 15;
            break;

        case EAnimaConstructClass::GalvanicClockworkGolem:
            // Terra Damnata (heavy armature) + Vitriolsalz (gears) + Azurschwefel (galvanic spark)
            Recipe.MinTerraDamnataMoles = 3.0f;
            Recipe.MinAstralesVitriolsalzMoles = 2.0f;
            Recipe.MinAzurschwefelMoles = 1.0f;
            Recipe.MinRequiredPurity = 75.0f;
            Recipe.RequiredSpagyricLevel = 25;
            break;

        case EAnimaConstructClass::AlkahestEtchSwarm:
            // Azoth (universal solvent) + Azurschwefel (acidic etch)
            Recipe.MinAetherischerAzothMoles = 2.5f;
            Recipe.MinAzurschwefelMoles = 2.0f;
            Recipe.MinRequiredPurity = 80.0f;
            Recipe.RequiredSpagyricLevel = 40;
            break;

        case EAnimaConstructClass::AstralSpectralSkryer:
            // Azoth (astral sight) + Rotes Quecksilber (optic catalysis)
            Recipe.MinAetherischerAzothMoles = 3.0f;
            Recipe.MinRotesQuecksilberMoles = 2.0f;
            Recipe.MinRequiredPurity = 85.0f;
            Recipe.RequiredSpagyricLevel = 50;
            break;

        case EAnimaConstructClass::FulminatingChimera:
            // Azurschwefel + Rotes Quecksilber + Terra Damnata (violent detonation shockwave)
            Recipe.MinAzurschwefelMoles = 3.0f;
            Recipe.MinRotesQuecksilberMoles = 2.5f;
            Recipe.MinTerraDamnataMoles = 2.0f;
            Recipe.MinRequiredPurity = 85.0f;
            Recipe.RequiredSpagyricLevel = 65;
            break;

        case EAnimaConstructClass::QuintessenceTitan:
            // All 5 Primes in grand equilibrium
            Recipe.MinAzurschwefelMoles = 3.0f;
            Recipe.MinRotesQuecksilberMoles = 3.0f;
            Recipe.MinAstralesVitriolsalzMoles = 3.0f;
            Recipe.MinAetherischerAzothMoles = 3.0f;
            Recipe.MinTerraDamnataMoles = 3.0f;
            Recipe.MinRequiredPurity = 95.0f;
            Recipe.RequiredSpagyricLevel = 80;
            break;
        }

        return Recipe;
    }

    /**
     * Validates whether input prime concentration satisfies recipe requirements.
     * Returns true if valid, or false with specific deficit explanations.
     */
    static bool ValidateStoichiometry(
        const FSpagyricPrimeConcentration& InputPrimes,
        EAnimaConstructClass TargetClass,
        int32 PlayerSkillLevel,
        FString& OutErrorDescription)
    {
        const FConstructMatrixRecipe Recipe = GetRecipeForClass(TargetClass);

        if (PlayerSkillLevel < Recipe.RequiredSpagyricLevel)
        {
            OutErrorDescription = FString::Printf(
                TEXT("Insufficient Spagyric Skill Level %d (Requires Level %d)"),
                PlayerSkillLevel, Recipe.RequiredSpagyricLevel);
            return false;
        }

        if (InputPrimes.AveragePurityPercentage < Recipe.MinRequiredPurity)
        {
            OutErrorDescription = FString::Printf(
                TEXT("Reagent Purity %.1f%% below matrix threshold of %.1f%%"),
                InputPrimes.AveragePurityPercentage, Recipe.MinRequiredPurity);
            return false;
        }

        TArray<FString> Deficits;

        if (InputPrimes.AzurschwefelMoles < Recipe.MinAzurschwefelMoles)
        {
            Deficits.Add(FString::Printf(TEXT("Azurschwefel: missing %.2f mol"),
                Recipe.MinAzurschwefelMoles - InputPrimes.AzurschwefelMoles));
        }
        if (InputPrimes.RotesQuecksilberMoles < Recipe.MinRotesQuecksilberMoles)
        {
            Deficits.Add(FString::Printf(TEXT("Rotes Quecksilber: missing %.2f mol"),
                Recipe.MinRotesQuecksilberMoles - InputPrimes.RotesQuecksilberMoles));
        }
        if (InputPrimes.AstralesVitriolsalzMoles < Recipe.MinAstralesVitriolsalzMoles)
        {
            Deficits.Add(FString::Printf(TEXT("Astrales Vitriolsalz: missing %.2f mol"),
                Recipe.MinAstralesVitriolsalzMoles - InputPrimes.AstralesVitriolsalzMoles));
        }
        if (InputPrimes.AetherischerAzothMoles < Recipe.MinAetherischerAzothMoles)
        {
            Deficits.Add(FString::Printf(TEXT("Ätherischer Azoth: missing %.2f mol"),
                Recipe.MinAetherischerAzothMoles - InputPrimes.AetherischerAzothMoles));
        }
        if (InputPrimes.TerraDamnataMoles < Recipe.MinTerraDamnataMoles)
        {
            Deficits.Add(FString::Printf(TEXT("Terra Damnata: missing %.2f mol"),
                Recipe.MinTerraDamnataMoles - InputPrimes.TerraDamnataMoles));
        }

        if (Deficits.Num() > 0)
        {
            OutErrorDescription = FString::Printf(TEXT("Stoichiometric Deficit: %s"),
                *FString::Join(Deficits, TEXT("; ")));
            return false;
        }

        return true;
    }
};
