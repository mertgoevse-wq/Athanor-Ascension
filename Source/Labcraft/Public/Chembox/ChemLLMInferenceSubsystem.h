// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "ChemBox/ChemLLMInferenceSubsystem.generated.h"

class FHttpRequest;
class FHttpResponse;
struct FChemInferencePayload;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnChemLLMInferenceComplete, const FChemInferencePayload&, Payload);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnChemLLMInferenceError, const FString&, ErrorMessage);

/**
 * ChemLLM-7B Local Inference Node (Tier 2 of 4-tier AI cascade).
 * Streams NDJSON from Ollama HTTP endpoint with 2.0s connection timeout.
 * Falls back to Tier 3 (Google AI Pro) on timeout, connection refused, or invalid response.
 * Designed for headless testing via MockTransportDelegate.
 */
UCLASS()
class LABCRAFT_API UChemLLMInferenceSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;

    /** Request synthesis prediction from local ChemLLM-7B via Ollama */
    UFUNCTION(BlueprintCallable, Category = "ChemBox|AI|ChemLLM")
    void RequestSynthesisPrediction(
        const TArray<FString>& ReactantSMILES,
        float TemperatureKelvin,
        float PressureBar,
        const FString& SolventSMILES = TEXT("")
    );

    /** Cancel any in-flight request */
    UFUNCTION(BlueprintCallable, Category = "ChemBox|AI|ChemLLM")
    void CancelPendingRequest();

    /** Check if a request is currently in progress */
    UFUNCTION(BlueprintPure, Category = "ChemBox|AI|ChemLLM")
    bool IsRequestPending() const { return bRequestPending; }

    /** Set mock transport for headless testing (injects deterministic responses) */
    UFUNCTION(BlueprintCallable, Category = "ChemBox|AI|ChemLLM")
    void SetMockTransport(TSharedPtr<class IChemInferenceTransport> MockTransport);

    // Configuration
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox|AI|ChemLLM|Config", meta = (DisplayName = "Ollama Base URL"))
    FString OllamaBaseURL = TEXT("http://localhost:11434");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox|AI|ChemLLM|Config", meta = (DisplayName = "Model Name"))
    FString ModelName = TEXT("chemllm:7b");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox|AI|ChemLLM|Config", meta = (DisplayName = "Temperature (deterministic)"))
    float InferenceTemperature = 0.05f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox|AI|ChemLLM|Config", meta = (DisplayName = "Max Predict Tokens"))
    int32 MaxPredictTokens = 512;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox|AI|ChemLLM|Config", meta = (DisplayName = "Connection Timeout (seconds)"))
    float ConnectionTimeoutSeconds = 2.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox|AI|ChemLLM|Config", meta = (DisplayName = "Total Request Timeout (seconds)"))
    float TotalRequestTimeoutSeconds = 30.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox|AI|ChemLLM|Config", meta = (DisplayName = "Enable Streaming"))
    bool bEnableStreaming = true;

    // Delegates
    UPROPERTY(BlueprintAssignable, Category = "ChemBox|AI|ChemLLM")
    FOnChemLLMInferenceComplete OnInferenceComplete;

    UPROPERTY(BlueprintAssignable, Category = "ChemBox|AI|ChemLLM")
    FOnChemLLMInferenceError OnInferenceError;

    // Status
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ChemBox|AI|ChemLLM|Status")
    bool bRequestPending = false;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ChemBox|AI|ChemLLM|Status")
    FString LastErrorMessage;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ChemBox|AI|ChemLLM|Status")
    int32 TokensReceived = 0;

protected:
    // Internal HTTP transport interface for mockability
    class IChemInferenceTransport
    {
    public:
        virtual ~IChemInferenceTransport() = default;
        virtual void SendRequest(const FString& URL, const FString& Verb, const FString& Content, TFunction<void(int32, const FString&, bool)> OnComplete) = 0;
        virtual void SendStreamingRequest(const FString& URL, const FString& Verb, const FString& Content,
            TFunction<void(const FString&)> OnChunk, TFunction<void(int32, const FString&, bool)> OnComplete) = 0;
        virtual void Cancel() = 0;
    };

    // Real HTTP transport implementation
    class FHttpTransport : public IChemInferenceTransport
    {
    public:
        virtual void SendRequest(const FString& URL, const FString& Verb, const FString& Content, TFunction<void(int32, const FString&, bool)> OnComplete) override;
        virtual void SendStreamingRequest(const FString& URL, const FString& Verb, const FString& Content,
            TFunction<void(const FString&)> OnChunk, TFunction<void(int32, const FString&, bool)> OnComplete) override;
        virtual void Cancel() override;
    };

    // State
    TSharedPtr<IChemInferenceTransport> Transport;
    TUniquePtr<FHttpTransport> DefaultTransport;
    TSharedPtr<class FChemLLMPendingRequest> PendingRequest;

    void OnRequestComplete(int32 ResponseCode, const FString& ResponseBody, bool bWasSuccessful);
    void OnStreamChunk(const FString& Chunk);
    void OnStreamComplete(int32 ResponseCode, const FString& FinalBody, bool bWasSuccessful);
    bool ParseNDJSONResponse(const FString& FullResponse, FChemInferencePayload& OutPayload) const;
    FString BuildRequestBody(const TArray<FString>& ReactantSMILES, float TemperatureKelvin, float PressureBar, const FString& SolventSMILES) const;
    void TriggerFailover(const FString& Reason);
};

// Forward declaration for payload struct
USTRUCT(BlueprintType)
struct FChemInferencePayload
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadWrite, Category = "ChemBox|AI")
    TArray<FString> PredictedProductSMILES;

    UPROPERTY(BlueprintReadWrite, Category = "ChemBox|AI")
    TMap<FString, FString> Conditions; // Temperature, Pressure, Catalyst, Solvent, etc.

    UPROPERTY(BlueprintReadWrite, Category = "ChemBox|AI")
    float EnthalpyDeltaKJPerMol = 0.0f;

    UPROPERTY(BlueprintReadWrite, Category = "ChemBox|AI")
    float RateConstantK = 0.0f;

    UPROPERTY(BlueprintReadWrite, Category = "ChemBox|AI")
    float ConfidenceScore = 0.0f;

    UPROPERTY(BlueprintReadWrite, Category = "ChemBox|AI")
    FString SourceTier = TEXT("Tier2_ChemLLM");

    UPROPERTY(BlueprintReadWrite, Category = "ChemBox|AI")
    bool bValid = false;

    UPROPERTY(BlueprintReadWrite, Category = "ChemBox|AI")
    FString ErrorMessage;
};