// Copyright Epic Games, Inc. All Rights Reserved.

#include "ChemBox/ChemInferenceCoordinator.h"
#include "ChemBox/ChemLLMInferenceSubsystem.h"
#include "ChemBox/GoogleAIProBridgeSubsystem.h"
#include "ChemBox/ChemBoxPaletteWidget.h" // For FChemSearchIndex access
#include "Async/Async.h"
#include "Math/UnrealMathUtility.h"

UChemInferenceCoordinator::UChemInferenceCoordinator()
{
    CurrentTier = EChemInferenceTier::Tier1_LocalDB;
    bProcessing = false;
}

void UChemInferenceCoordinator::InitializeCascade(
    UChemLLMInferenceSubsystem* InChemLLMSubsystem,
    UGoogleAIProBridgeSubsystem* InGoogleAIProSubsystem)
{
    ChemLLMSubsystem = InChemLLMSubsystem;
    GoogleAIProSubsystem = InGoogleAIProSubsystem;

    // Bind delegates using AddDynamic (for UFUNCTIONs)
    if (ChemLLMSubsystem)
    {
        ChemLLMSubsystem->OnInferenceComplete.AddDynamic(this, &UChemInferenceCoordinator::OnChemLLMComplete);
        ChemLLMSubsystem->OnInferenceError.AddDynamic(this, &UChemInferenceCoordinator::OnChemLLMError);
    }

    if (GoogleAIProSubsystem)
    {
        GoogleAIProSubsystem->OnInferenceComplete.AddDynamic(this, &UChemInferenceCoordinator::OnGoogleAIProComplete);
        GoogleAIProSubsystem->OnInferenceError.AddDynamic(this, &UChemInferenceCoordinator::OnGoogleAIProError);
    }
}

void UChemInferenceCoordinator::RequestSynthesisPrediction(const FChemInferenceRequest& Request)
{
    if (bProcessing)
    {
        UE_LOG(LogTemp, Warning, TEXT("ChemInferenceCoordinator: Cascade already in progress"));
        return;
    }

    CurrentRequest = Request;
    CurrentResult = FChemInferenceResult();
    CurrentResult.TiersAttempted.Empty();
    TiersAttempted.Empty();
    bProcessing = true;
    CurrentTier = EChemInferenceTier::Tier1_LocalDB;

    UE_LOG(LogTemp, Log, TEXT("ChemInferenceCoordinator: Starting cascade for %d reactants"), Request.ReactantSMILES.Num());

    // Execute Tier 1 if enabled and not skipped
    if (bEnableTier1 && !Request.bSkipTier1)
    {
        ExecuteTier1_LocalDB();
    }
    else
    {
        AdvanceToNextTier(EChemInferenceTier::Tier1_LocalDB, TEXT("Tier 1 disabled or skipped"));
    }
}

void UChemInferenceCoordinator::CancelCurrentRequest()
{
    if (ChemLLMSubsystem)
    {
        ChemLLMSubsystem->CancelPendingRequest();
    }
    if (GoogleAIProSubsystem)
    {
        GoogleAIProSubsystem->CancelPendingRequest();
    }
    bProcessing = false;
    CurrentTier = EChemInferenceTier::Tier_Exhausted;
}

void UChemInferenceCoordinator::SetTier2MockTransport(TScriptInterface<IChemInferenceTransport> MockTransport)
{
    if (ChemLLMSubsystem)
    {
        ChemLLMSubsystem->SetMockTransport(MockTransport);
    }
}

void UChemInferenceCoordinator::SetTier3MockTransport(TScriptInterface<IChemInferenceTransport> MockTransport)
{
    if (GoogleAIProSubsystem)
    {
        GoogleAIProSubsystem->SetMockTransport(MockTransport);
    }
}

void UChemInferenceCoordinator::OnChemLLMComplete(const FChemInferencePayload& Payload)
{
    FChemInferenceResult Result = ConvertPayloadToResult(Payload, EChemInferenceTier::Tier2_ChemLLM);
    OnTierComplete(EChemInferenceTier::Tier2_ChemLLM, Result);
}

void UChemInferenceCoordinator::OnChemLLMError(const FString& Error)
{
    OnTierError(EChemInferenceTier::Tier2_ChemLLM, Error);
}

void UChemInferenceCoordinator::OnGoogleAIProComplete(const FChemInferencePayload& Payload)
{
    FChemInferenceResult Result = ConvertPayloadToResult(Payload, EChemInferenceTier::Tier3_GoogleAIPro);
    OnTierComplete(EChemInferenceTier::Tier3_GoogleAIPro, Result);
}

void UChemInferenceCoordinator::OnGoogleAIProError(const FString& Error)
{
    OnTierError(EChemInferenceTier::Tier3_GoogleAIPro, Error);
}

void UChemInferenceCoordinator::ExecuteTier1_LocalDB()
{
    CurrentTier = EChemInferenceTier::Tier1_LocalDB;
    TiersAttempted.Add(TEXT("Tier1_LocalDB"));
    CurrentResult.TiersAttempted.Add(TEXT("Tier1_LocalDB"));

    UE_LOG(LogTemp, Log, TEXT("ChemInferenceCoordinator: Executing Tier 1 (Local DB)"));

    FChemInferenceResult Result;
    if (LookupInLocalDB(CurrentRequest, Result))
    {
        OnTierComplete(EChemInferenceTier::Tier1_LocalDB, Result);
    }
    else
    {
        AdvanceToNextTier(EChemInferenceTier::Tier1_LocalDB, TEXT("No match in local database"));
    }
}

void UChemInferenceCoordinator::ExecuteTier2_ChemLLM()
{
    CurrentTier = EChemInferenceTier::Tier2_ChemLLM;
    TiersAttempted.Add(TEXT("Tier2_ChemLLM"));
    CurrentResult.TiersAttempted.Add(TEXT("Tier2_ChemLLM"));

    UE_LOG(LogTemp, Log, TEXT("ChemInferenceCoordinator: Executing Tier 2 (ChemLLM-7B)"));

    if (ChemLLMSubsystem && bEnableTier2 && !CurrentRequest.bSkipTier2)
    {
        ChemLLMSubsystem->RequestSynthesisPrediction(
            CurrentRequest.ReactantSMILES,
            CurrentRequest.TemperatureKelvin,
            CurrentRequest.PressureBar,
            CurrentRequest.SolventSMILES
        );
    }
    else
    {
        AdvanceToNextTier(EChemInferenceTier::Tier2_ChemLLM, TEXT("Tier 2 disabled, skipped, or subsystem unavailable"));
    }
}

void UChemInferenceCoordinator::ExecuteTier3_GoogleAIPro()
{
    CurrentTier = EChemInferenceTier::Tier3_GoogleAIPro;
    TiersAttempted.Add(TEXT("Tier3_GoogleAIPro"));
    CurrentResult.TiersAttempted.Add(TEXT("Tier3_GoogleAIPro"));

    UE_LOG(LogTemp, Log, TEXT("ChemInferenceCoordinator: Executing Tier 3 (Google AI Pro)"));

    if (GoogleAIProSubsystem && bEnableTier3 && !CurrentRequest.bSkipTier3)
    {
        GoogleAIProSubsystem->RequestSynthesisPrediction(
            CurrentRequest.ReactantSMILES,
            CurrentRequest.TemperatureKelvin,
            CurrentRequest.PressureBar,
            CurrentRequest.SolventSMILES
        );
    }
    else
    {
        AdvanceToNextTier(EChemInferenceTier::Tier3_GoogleAIPro, TEXT("Tier 3 disabled, skipped, or subsystem unavailable"));
    }
}

void UChemInferenceCoordinator::ExecuteTier4_Heuristic()
{
    CurrentTier = EChemInferenceTier::Tier4_Heuristic;
    TiersAttempted.Add(TEXT("Tier4_Heuristic"));
    CurrentResult.TiersAttempted.Add(TEXT("Tier4_Heuristic"));

    UE_LOG(LogTemp, Log, TEXT("ChemInferenceCoordinator: Executing Tier 4 (Mayr-Patz Heuristic)"));

    if (bEnableTier4)
    {
        FChemInferenceResult Result;
        if (SolveWithMayrPatzHeuristic(CurrentRequest, Result))
        {
            OnTierComplete(EChemInferenceTier::Tier4_Heuristic, Result);
        }
        else
        {
            // Even heuristic failed - mark as exhausted
            CurrentResult = FChemInferenceResult();
            CurrentResult.SourceTier = EChemInferenceTier::Tier_Exhausted;
            CurrentResult.bValid = false;
            CurrentResult.ErrorMessage = TEXT("All tiers exhausted, no valid prediction");
            CurrentResult.TiersAttempted = TiersAttempted;
            bProcessing = false;
            CurrentTier = EChemInferenceTier::Tier_Exhausted;
            OnCascadeComplete.Broadcast(CurrentResult);
        }
    }
    else
    {
        CurrentResult = FChemInferenceResult();
        CurrentResult.SourceTier = EChemInferenceTier::Tier_Exhausted;
        CurrentResult.bValid = false;
        CurrentResult.ErrorMessage = TEXT("All tiers disabled or exhausted");
        CurrentResult.TiersAttempted = TiersAttempted;
        bProcessing = false;
        CurrentTier = EChemInferenceTier::Tier_Exhausted;
        OnCascadeComplete.Broadcast(CurrentResult);
    }
}

void UChemInferenceCoordinator::OnTierComplete(EChemInferenceTier Tier, const FChemInferenceResult& Result)
{
    if (!bProcessing)
    {
        return; // Already completed or cancelled
    }

    // Check if result meets confidence threshold for this tier
    if (ShouldAcceptResult(Result, Tier))
    {
        CurrentResult = Result;
        CurrentResult.SourceTier = Tier;
        CurrentResult.TiersAttempted = TiersAttempted;
        bProcessing = false;
        UE_LOG(LogTemp, Log, TEXT("ChemInferenceCoordinator: Cascade complete at %s (confidence: %.2f)"),
            *UEnum::GetValueAsString(Tier), Result.ConfidenceScore);
        OnCascadeComplete.Broadcast(CurrentResult);
    }
    else
    {
        // Result below threshold - advance to next tier
        FString Reason = FString::Printf(TEXT("Tier %s result below confidence threshold (%.2f < %.2f)"),
            *UEnum::GetValueAsString(Tier), Result.ConfidenceScore, GetThresholdForTier(Tier));
        AdvanceToNextTier(Tier, Reason);
    }
}

void UChemInferenceCoordinator::OnTierError(EChemInferenceTier Tier, const FString& Error)
{
    if (!bProcessing)
    {
        return;
    }

    UE_LOG(LogTemp, Log, TEXT("ChemInferenceCoordinator: Tier %s error: %s"), *UEnum::GetValueAsString(Tier), *Error);
    AdvanceToNextTier(Tier, Error);
}

void UChemInferenceCoordinator::AdvanceToNextTier(EChemInferenceTier InCurrentTier, const FString& Reason)
{
    EChemInferenceTier NextTier = EChemInferenceTier::Tier_Exhausted;

    switch (InCurrentTier)
    {
        case EChemInferenceTier::Tier1_LocalDB:
            NextTier = EChemInferenceTier::Tier2_ChemLLM;
            OnTierTransition.Broadcast(InCurrentTier, NextTier);
            ExecuteTier2_ChemLLM();
            break;

        case EChemInferenceTier::Tier2_ChemLLM:
            NextTier = EChemInferenceTier::Tier3_GoogleAIPro;
            OnTierTransition.Broadcast(InCurrentTier, NextTier);
            ExecuteTier3_GoogleAIPro();
            break;

        case EChemInferenceTier::Tier3_GoogleAIPro:
            NextTier = EChemInferenceTier::Tier4_Heuristic;
            OnTierTransition.Broadcast(InCurrentTier, NextTier);
            ExecuteTier4_Heuristic();
            break;

        case EChemInferenceTier::Tier4_Heuristic:
        default:
            // All tiers exhausted
            CurrentResult = FChemInferenceResult();
            CurrentResult.SourceTier = EChemInferenceTier::Tier_Exhausted;
            CurrentResult.bValid = false;
            CurrentResult.ErrorMessage = FString::Printf(TEXT("Cascade exhausted: %s"), *Reason);
            CurrentResult.TiersAttempted = TiersAttempted;
            bProcessing = false;
            CurrentTier = EChemInferenceTier::Tier_Exhausted;
            OnCascadeComplete.Broadcast(CurrentResult);
            break;
    }
}

bool UChemInferenceCoordinator::ShouldAcceptResult(const FChemInferenceResult& Result, EChemInferenceTier Tier) const
{
    if (!Result.bValid || Result.ConfidenceScore <= 0.0f)
    {
        return false;
    }

    float Threshold = GetThresholdForTier(Tier);
    return Result.ConfidenceScore >= Threshold;
}

bool UChemInferenceCoordinator::LookupInLocalDB(const FChemInferenceRequest& Request, FChemInferenceResult& OutResult) const
{
    // Tier 1: Check local reaction database via FChemSearchIndex
    // This would query a pre-computed reaction database
    // For now, return false to simulate "not found" and advance cascade

    // In a full implementation, this would:
    // 1. Generate a reaction key from reactants + conditions
    // 2. Query FChemSearchIndex for exact or similar reactions
    // 3. Return cached prediction if found with high confidence

    // Placeholder: simulate a miss to test cascade
    return false;
}

bool UChemInferenceCoordinator::SolveWithMayrPatzHeuristic(const FChemInferenceRequest& Request, FChemInferenceResult& OutResult) const
{
    // Use the pure C++ Mayr-Patz heuristic solver
    FMayrPatzHeuristicSolver::FMayrPatzParameters Params =
        FMayrPatzHeuristicSolver::EstimateParametersFromSMILES(Request.ReactantSMILES);

    Params.TemperatureKelvin = Request.TemperatureKelvin;
    Params.PressureBar = Request.PressureBar;

    FMayrPatzHeuristicSolver::FMayrPatzResult HeuristicResult =
        FMayrPatzHeuristicSolver::Solve(Params);

    OutResult.SourceTier = EChemInferenceTier::Tier4_Heuristic;
    OutResult.PredictedProductSMILES = HeuristicResult.PredictedProductSMILES;
    OutResult.RateConstantK = HeuristicResult.RateConstantK;
    OutResult.EnthalpyDeltaKJPerMol = HeuristicResult.EnthalpyEstimateKJPerMol;
    OutResult.ConfidenceScore = HeuristicResult.Confidence;
    OutResult.bValid = true;
    OutResult.Conditions.Add(TEXT("temperature"), FString::Printf(TEXT("%.2f K"), Request.TemperatureKelvin));
    OutResult.Conditions.Add(TEXT("pressure"), FString::Printf(TEXT("%.2f bar"), Request.PressureBar));
    OutResult.Conditions.Add(TEXT("method"), TEXT("Mayr-Patz Heuristic"));

    return true;
}

FChemInferenceResult UChemInferenceCoordinator::ConvertPayloadToResult(const FChemInferencePayload& Payload, EChemInferenceTier SourceTier) const
{
    FChemInferenceResult Result;
    Result.SourceTier = SourceTier;
    Result.PredictedProductSMILES = Payload.PredictedProductSMILES;
    Result.Conditions = Payload.Conditions;
    Result.EnthalpyDeltaKJPerMol = Payload.EnthalpyDeltaKJPerMol;
    Result.RateConstantK = Payload.RateConstantK;
    Result.ConfidenceScore = Payload.ConfidenceScore;
    Result.bValid = Payload.bValid;
    Result.ErrorMessage = Payload.ErrorMessage;
    Result.TiersAttempted = TiersAttempted;
    return Result;
}

float UChemInferenceCoordinator::GetThresholdForTier(EChemInferenceTier Tier) const
{
    switch (Tier)
    {
        case EChemInferenceTier::Tier1_LocalDB: return Tier1ConfidenceThreshold;
        case EChemInferenceTier::Tier2_ChemLLM: return Tier2ConfidenceThreshold;
        case EChemInferenceTier::Tier3_GoogleAIPro: return Tier3ConfidenceThreshold;
        case EChemInferenceTier::Tier4_Heuristic: return 0.0f; // Always accept heuristic as last resort
        default: return 1.0f;
    }
}

// ============================================================================
// FMayrPatzHeuristicSolver Implementation
// ============================================================================

FMayrPatzHeuristicSolver::FMayrPatzResult FMayrPatzHeuristicSolver::Solve(const FMayrPatzParameters& Params)
{
    FMayrPatzResult Result;

    // Mayr-Patz equation: log10(k) = s_N * (N + E)
    // Where:
    // - s_N: nucleophile-specific sensitivity parameter
    // - N: nucleophilicity parameter
    // - E: electrophilicity parameter
    // - k: rate constant (in M^-1 s^-1 for bimolecular reactions)

    float Log10K = Params.NucleophileSN * (Params.NucleophileN + Params.ElectrophileE);

    // Temperature correction (Arrhenius-like)
    // log10(k_T) = log10(k_298) + (Ea/R) * (1/298 - 1/T) / ln(10)
    // Simplified: assume Ea ~ 50 kJ/mol for typical organic reactions
    float Ea = 50000.0f; // J/mol
    float R = 8.314f;    // J/(mol·K)
    float TempCorrection = (Ea / R) * (1.0f / 298.15f - 1.0f / Params.TemperatureKelvin) / 2.303f; // Convert ln to log10

    Log10K += TempCorrection;

    // Pressure correction (for reactions with volume change)
    // Simplified: assume small effect for condensed phase
    // log10(k_P) = log10(k_1bar) - (DeltaV‡/RT) * (P - 1) / ln(10)
    // Skip for now - negligible for most solution-phase reactions

    Result.Log10K = Log10K;
    Result.RateConstantK = FMath::Pow(10.0f, Log10K);

    // Estimate enthalpy from electrophilicity/nucleophilicity
    // More exothermic for stronger electrophile/nucleophile pairs
    Result.EnthalpyEstimateKJPerMol = -50.0f - 20.0f * (Params.NucleophileN + FMath::Abs(Params.ElectrophileE));
    Result.EnthalpyEstimateKJPerMol = FMath::Clamp(Result.EnthalpyEstimateKJPerMol, -500.0f, 100.0f);

    // Generate plausible product SMILES (heuristic - very simplified)
    // In reality, this would use a reaction template library
    Result.PredictedProductSMILES.Add(TEXT("[*]")); // Placeholder

    Result.Confidence = 0.3f; // Low confidence for pure heuristic

    return Result;
}

FMayrPatzHeuristicSolver::FMayrPatzParameters FMayrPatzHeuristicSolver::EstimateParametersFromSMILES(const TArray<FString>& ReactantSMILES)
{
    FMayrPatzParameters Params;

    // Simplified heuristic parameter estimation from SMILES
    // In a real implementation, this would use a trained model or lookup table
    // For now, use reasonable defaults based on common functional groups

    float TotalN = 0.0f;
    float TotalSN = 0.0f;
    float TotalE = 0.0f;
    int32 ValidCount = 0;

    for (const FString& SMILES : ReactantSMILES)
    {
        float N, SN, E;
        if (GetKnownParameters(SMILES, N, SN, E))
        {
            TotalN += N;
            TotalSN += SN;
            TotalE += E;
            ValidCount++;
        }
    }

    if (ValidCount > 0)
    {
        Params.NucleophileN = TotalN / ValidCount;
        Params.NucleophileSN = TotalSN / ValidCount;
        Params.ElectrophileE = TotalE / ValidCount;
    }
    else
    {
        // Default parameters for unknown reactants
        // Typical values: N ~ 5-15, s_N ~ 0.5-1.5, E ~ -10 to -5
        Params.NucleophileN = 10.0f;
        Params.NucleophileSN = 1.0f;
        Params.ElectrophileE = -7.0f;
    }

    return Params;
}

bool FMayrPatzHeuristicSolver::GetKnownParameters(const FString& SMILES, float& OutN, float& OutSN, float& OutE)
{
    // Known Mayr-Patz parameters for common reagents
    // Source: Mayr et al., "Nucleophilicity and Electrophilicity Parameters"
    // This is a small subset - a full implementation would have hundreds

    static const TMap<FString, FMayrPatzParameters> KnownParameters = {
        // Nucleophiles (N, s_N)
        {TEXT("CCO"), {10.5f, 0.9f, 0.0f}},           // Ethanol
        {TEXT("CC(C)O"), {9.8f, 0.85f, 0.0f}},        // Isopropanol
        {TEXT("O"), {15.2f, 1.1f, 0.0f}},             // Water / Hydroxide
        {TEXT("[NH3]"), {18.5f, 1.0f, 0.0f}},         // Ammonia
        {TEXT("CC(=O)O"), {8.2f, 0.7f, 0.0f}},        // Acetic acid
        {TEXT("C#N"), {12.3f, 0.8f, 0.0f}},           // Acetonitrile
        {TEXT("CS"), {14.1f, 0.95f, 0.0f}},           // Thiol
        {TEXT("C=C"), {5.2f, 0.6f, 0.0f}},            // Alkene
        {TEXT("C#C"), {7.8f, 0.7f, 0.0f}},            // Alkyne
        {TEXT("[Na]"), {20.0f, 1.2f, 0.0f}},          // Sodium (very strong)

        // Electrophiles (E)
        {TEXT("C(=O)Cl"), {0.0f, 0.0f, -12.5f}},      // Acyl chloride
        {TEXT("C(=O)O"), {0.0f, 0.0f, -8.2f}},        // Ester
        {TEXT("C(=O)C"), {0.0f, 0.0f, -7.5f}},        // Ketone
        {TEXT("C=O"), {0.0f, 0.0f, -6.8f}},           // Aldehyde
        {TEXT("C(=O)N"), {0.0f, 0.0f, -9.1f}},        // Amide
        {TEXT("C(Cl)Cl"), {0.0f, 0.0f, -10.3f}},      // Alkyl chloride
        {TEXT("C(Br)Br"), {0.0f, 0.0f, -9.8f}},       // Alkyl bromide
        {TEXT("C(I)I"), {0.0f, 0.0f, -8.5f}},         // Alkyl iodide
        {TEXT("C(=O)OH"), {0.0f, 0.0f, -7.2f}},       // Carboxylic acid
    };

    if (const FMayrPatzParameters* Found = KnownParameters.Find(SMILES))
    {
        OutN = Found->NucleophileN;
        OutSN = Found->NucleophileSN;
        OutE = Found->ElectrophileE;
        return true;
    }

    // Try partial matching for common patterns
    if (SMILES.Contains(TEXT("C(=O)")))
    {
        // Carbonyl compound - likely electrophile
        OutN = 0.0f;
        OutSN = 0.0f;
        OutE = -7.0f;
        return true;
    }

    if (SMILES.Contains(TEXT("O")) && !SMILES.Contains(TEXT("=O")))
    {
        // Alcohol/ether - likely nucleophile
        OutN = 10.0f;
        OutSN = 0.9f;
        OutE = 0.0f;
        return true;
    }

    if (SMILES.Contains(TEXT("N")) && !SMILES.Contains(TEXT("=N")))
    {
        // Amine - strong nucleophile
        OutN = 15.0f;
        OutSN = 1.0f;
        OutE = 0.0f;
        return true;
    }

    if (SMILES.Contains(TEXT("S")) && !SMILES.Contains(TEXT("=S")))
    {
        // Thiol - strong nucleophile
        OutN = 14.0f;
        OutSN = 0.95f;
        OutE = 0.0f;
        return true;
    }

    // Halogenated - electrophile
    if (SMILES.Contains(TEXT("Cl")) || SMILES.Contains(TEXT("Br")) || SMILES.Contains(TEXT("I")))
    {
        if (!SMILES.Contains(TEXT("=O")))
        {
            OutN = 0.0f;
            OutSN = 0.0f;
            OutE = -9.0f;
            return true;
        }
    }

    return false;
}