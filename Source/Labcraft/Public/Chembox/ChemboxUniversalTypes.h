#pragma once

#include "CoreMinimal.h"
#include "ChemboxUniversalTypes.generated.h"

/**
 * Operating mode for ChemBox Universal Chemistry Reactor.
 */
UENUM(BlueprintType)
enum class EChemboxSimulationMode : uint8
{
    DeterministicOffline    UMETA(DisplayName = "Deterministic Physical Heuristics"),
    LocalChemLLM            UMETA(DisplayName = "Local ChemLLM-7B Inference"),
    CloudGoogleAIPro        UMETA(DisplayName = "Google AI Pro 100M+ Compound Hub")
};

/**
 * Universal molecular specification for ChemBox compounds.
 */
USTRUCT(BlueprintType)
struct FChemboxMoleculeData
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox")
    FString CASNumber;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox")
    FString CommonName;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox")
    FString IUPACName;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox")
    FString SMILES;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox")
    float MolecularWeightGPerMol = 18.015f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox")
    float DensityGPerCM3 = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox")
    float StandardEnthalpyFormationKJPerMol = -285.83f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox")
    TArray<FString> GHSHazardCodes;
};

/**
 * Reaction reactant or product stoichiometric entry.
 */
USTRUCT(BlueprintType)
struct FChemboxReactionComponent
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox")
    FString MoleculeName;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox")
    float StoichiometricMoles = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox")
    float Purity = 100.0f;
};

/**
 * Complete universal chemical reaction output predicted by ChemBox.
 */
USTRUCT(BlueprintType)
struct FChemboxReactionPrediction
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox")
    FString ReactionTitle = TEXT("Predicted Chemical Reaction");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox")
    bool bIsValidReaction = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox")
    TArray<FChemboxReactionComponent> Reactants;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox")
    TArray<FChemboxReactionComponent> Products;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox")
    float EnthalpyDeltaHKJPerMol = -50.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox")
    float ActivationEnergyEaKJPerMol = 60.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox")
    float EquilibriumConstantKeq = 1.5e3f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox")
    bool bIsExothermic = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox")
    FString ColorTransition = TEXT("Colorless to pale yellow");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox")
    bool bFormsPrecipitate = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox")
    TArray<FString> EvolvedGases;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox")
    EChemboxSimulationMode SourceEngine = EChemboxSimulationMode::DeterministicOffline;
};
