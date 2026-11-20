// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/NoExportTypes.h"
#include "Templates/SharedPointer.h"
#include "ChemInferenceTransport.h"
#include "ChemLLMInferenceSubsystem.h"
#include "ChemInferenceCoordinator.generated.h"

class UChemLLMInferenceSubsystem;
class UGoogleAIProBridgeSubsystem;

UENUM(BlueprintType)
enum class EChemInferenceTier : uint8
{
    Tier1_LocalDB       = 0 UMETA(DisplayName = "Tier 1: Local Database"),
    Tier2_ChemLLM       = 1 UMETA(DisplayName = "Tier 2: ChemLLM-7B (Ollama)"),
    Tier3_GoogleAIPro   = 2 UMETA(DisplayName = "Tier 3: Google AI Pro (Gemini)"),
    Tier4_Heuristic     = 3 UMETA(DisplayName = "Tier 4: Mayr-Patz Heuristic"),
    Tier_Exhausted      = 4 UMETA(DisplayName = "Exhausted - No Result")
};

USTRUCT(BlueprintType)
struct FChemInferenceRequest
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadWrite, Category = "ChemBox|AI")
    TArray<FString> ReactantSMILES;

    UPROPERTY(BlueprintReadWrite, Category = "ChemBox|AI")
    float TemperatureKelvin = 298.15f;

    UPROPERTY(BlueprintReadWrite, Category = "ChemBox|AI")
    float PressureBar = 1.0f;

    UPROPERTY(BlueprintReadWrite, Category = "ChemBox|AI")
    FString SolventSMILES;

    UPROPERTY(BlueprintReadWrite, Category = "ChemBox|AI")
    bool bSkipTier1 = false;

    UPROPERTY(BlueprintReadWrite, Category = "ChemBox|AI")
    bool bSkipTier2 = false;

    UPROPERTY(BlueprintReadWrite, Category = "ChemBox|AI")
    bool bSkipTier3 = false;
};

USTRUCT(BlueprintType)
struct FChemInferenceResult
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadWrite, Category = "ChemBox|AI")
    EChemInferenceTier SourceTier = EChemInferenceTier::Tier_Exhausted;

    UPROPERTY(BlueprintReadWrite, Category = "ChemBox|AI")
    TArray<FString> PredictedProductSMILES;

    UPROPERTY(BlueprintReadWrite, Category = "ChemBox|AI")
    TMap<FString, FString> Conditions;

    UPROPERTY(BlueprintReadWrite, Category = "ChemBox|AI")
    float EnthalpyDeltaKJPerMol = 0.0f;

    UPROPERTY(BlueprintReadWrite, Category = "ChemBox|AI")
    float RateConstantK = 0.0f;

    UPROPERTY(BlueprintReadWrite, Category = "ChemBox|AI")
    float ConfidenceScore = 0.0f;

    UPROPERTY(BlueprintReadWrite, Category = "ChemBox|AI")
    bool bValid = false;

    UPROPERTY(BlueprintReadWrite, Category = "ChemBox|AI")
    FString ErrorMessage;

    UPROPERTY(BlueprintReadWrite, Category = "ChemBox|AI")
    TArray<FString> TiersAttempted;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnInferenceComplete, const FChemInferenceResult&, Result);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnTierTransition, EChemInferenceTier, FromTier, EChemInferenceTier, ToTier);

/**
 * 4-Tier AI Inference Cascade Coordinator
 *
 * Tier 1: Local Database (FChemSearchIndex) - Deterministic, instant
 * Tier 2: ChemLLM-7B via Ollama - Local LLM, 2s timeout
 * Tier 3: Google AI Pro (Gemini) - Cloud, exponential backoff retry
 * Tier 4: Mayr-Patz Heuristic (FMayrPatzHeuristicSolver) - Pure C++ fallback
 *
 * All tiers implement deterministic headless testing via MockTransportDelegate.
 * Used by ChemBox Sandbox Mode for novel synthesis prediction.
 */
UCLASS(Blueprintable, BlueprintType)
class LABCRAFT_API UChemInferenceCoordinator : public UObject
{
    GENERATED_BODY()

public:
    UChemInferenceCoordinator();

    /** Initialize the cascade with subsystem references */
    UFUNCTION(BlueprintCallable, Category = "ChemBox|AI|Cascade")
    void InitializeCascade(
        UChemLLMInferenceSubsystem* InChemLLMSubsystem,
        UGoogleAIProBridgeSubsystem* InGoogleAIProSubsystem
    );

    /** Start a synthesis prediction request through the cascade */
    UFUNCTION(BlueprintCallable, Category = "ChemBox|AI|Cascade")
    void RequestSynthesisPrediction(const FChemInferenceRequest& Request);

    /** Cancel any in-flight cascade request */
    UFUNCTION(BlueprintCallable, Category = "ChemBox|AI|Cascade")
    void CancelCurrentRequest();

    /** Check if cascade is currently processing */
    UFUNCTION(BlueprintPure, Category = "ChemBox|AI|Cascade")
    bool IsProcessing() const { return bProcessing; }

    /** Get current tier being attempted */
    UFUNCTION(BlueprintPure, Category = "ChemBox|AI|Cascade")
    EChemInferenceTier GetCurrentTier() const { return CurrentTier; }

    /** Set mock transport for Tier 2 (ChemLLM) */
    UFUNCTION(BlueprintCallable, Category = "ChemBox|AI|Cascade")
    void SetTier2MockTransport(TScriptInterface<IChemInferenceTransport> MockTransport);

    /** Set mock transport for Tier 3 (Google AI Pro) */
    UFUNCTION(BlueprintCallable, Category = "ChemBox|AI|Cascade")
    void SetTier3MockTransport(TScriptInterface<IChemInferenceTransport> MockTransport);

    // Configuration
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox|AI|Cascade|Config")
    bool bEnableTier1 = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox|AI|Cascade|Config")
    bool bEnableTier2 = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox|AI|Cascade|Config")
    bool bEnableTier3 = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox|AI|Cascade|Config")
    bool bEnableTier4 = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox|AI|Cascade|Config", meta = (DisplayName = "Tier 1 Confidence Threshold"))
    float Tier1ConfidenceThreshold = 0.95f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox|AI|Cascade|Config", meta = (DisplayName = "Tier 2 Confidence Threshold"))
    float Tier2ConfidenceThreshold = 0.80f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox|AI|Cascade|Config", meta = (DisplayName = "Tier 3 Confidence Threshold"))
    float Tier3ConfidenceThreshold = 0.75f;

    // Delegates
    UPROPERTY(BlueprintAssignable, Category = "ChemBox|AI|Cascade")
    FOnInferenceComplete OnCascadeComplete;

    UPROPERTY(BlueprintAssignable, Category = "ChemBox|AI|Cascade")
    FOnTierTransition OnTierTransition;

    // Status
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ChemBox|AI|Cascade|Status")
    bool bProcessing = false;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ChemBox|AI|Cascade|Status")
    EChemInferenceTier CurrentTier = EChemInferenceTier::Tier1_LocalDB;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ChemBox|AI|Cascade|Status")
    FChemInferenceRequest CurrentRequest;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ChemBox|AI|Cascade|Status")
    TArray<FString> TiersAttempted;

protected:
    // Subsystem references
    UChemLLMInferenceSubsystem* ChemLLMSubsystem = nullptr;
    UGoogleAIProBridgeSubsystem* GoogleAIProSubsystem = nullptr;

    // Current request state
    FChemInferenceResult CurrentResult;

    // Tier execution
    void ExecuteTier1_LocalDB();
    void ExecuteTier2_ChemLLM();
    void ExecuteTier3_GoogleAIPro();
    void ExecuteTier4_Heuristic();

    void OnTierComplete(EChemInferenceTier Tier, const FChemInferenceResult& Result);
    void OnTierError(EChemInferenceTier Tier, const FString& Error);
    void AdvanceToNextTier(EChemInferenceTier CurrentTier, const FString& Reason);
    bool ShouldAcceptResult(const FChemInferenceResult& Result, EChemInferenceTier Tier) const;

    // Tier 1: Local Database lookup
    bool LookupInLocalDB(const FChemInferenceRequest& Request, FChemInferenceResult& OutResult) const;

    // Tier 4: Mayr-Patz Heuristic Solver (pure C++)
    bool SolveWithMayrPatzHeuristic(const FChemInferenceRequest& Request, FChemInferenceResult& OutResult) const;

    // Helper to convert subsystem payload to coordinator result
    FChemInferenceResult ConvertPayloadToResult(const FChemInferencePayload& Payload, EChemInferenceTier SourceTier) const;

    // Get confidence threshold for a tier
    float GetThresholdForTier(EChemInferenceTier Tier) const;

    // Delegate handlers for subsystem callbacks
    UFUNCTION()
    void OnChemLLMComplete(const FChemInferencePayload& Payload);

    UFUNCTION()
    void OnChemLLMError(const FString& Error);

    UFUNCTION()
    void OnGoogleAIProComplete(const FChemInferencePayload& Payload);

    UFUNCTION()
    void OnGoogleAIProError(const FString& Error);
};

/**
 * Mayr-Patz Heuristic Solver - Tier 4 Fallback
 * Pure C++ implementation, no external dependencies.
 * Implements Mayr-Patz equation: log10(k) = s_N * (N + E)
 * Where s_N is nucleophile-specific sensitivity, N is nucleophilicity, E is electrophilicity.
 * Used as final fallback when all AI tiers fail or are unavailable.
 */
class LABCRAFT_API FMayrPatzHeuristicSolver
{
public:
    struct FMayrPatzParameters
    {
        float NucleophileN = 0.0f;      // Nucleophilicity parameter N
        float NucleophileSN = 1.0f;     // Sensitivity parameter s_N
        float ElectrophileE = 0.0f;     // Electrophilicity parameter E
        float TemperatureKelvin = 298.15f;
        float PressureBar = 1.0f;
    };

    struct FMayrPatzResult
    {
        float RateConstantK = 0.0f;
        float Log10K = 0.0f;
        float EnthalpyEstimateKJPerMol = 0.0f;
        TArray<FString> PredictedProductSMILES;
        float Confidence = 0.3f; // Low confidence for heuristic
    };

    /** Solve reaction rate using Mayr-Patz equation */
    static FMayrPatzResult Solve(const FMayrPatzParameters& Params);

    /** Estimate parameters from SMILES (simplified heuristic) */
    static FMayrPatzParameters EstimateParametersFromSMILES(const TArray<FString>& ReactantSMILES);

    /** Get known Mayr-Patz parameters for common reagents */
    static bool GetKnownParameters(const FString& SMILES, float& OutN, float& OutSN, float& OutE);
};