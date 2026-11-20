// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Templates/SharedPointer.h"
#include "ChemInferenceTransport.h"
#include "GoogleAIProBridgeSubsystem.generated.h"

class FHttpRequest;
class FHttpResponse;
struct FChemInferencePayload;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnGoogleAIProInferenceComplete, const FChemInferencePayload&, Payload);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnGoogleAIProInferenceError, const FString&, ErrorMessage);

/**
 * Google AI Pro Cloud Grounding Bridge (Tier 3 of 4-tier AI cascade).
 * Calls Gemini API with structured chemical schema.
 * Exponential backoff retry: 1.0s → 2.0s → 4.0s on 5xx/timeout (max 3 retries).
 * HTTP 429 (quota) triggers immediate failover to Tier 4.
 * Network failures exhaust retries then fail over to Tier 4.
 * Designed for headless testing via MockTransportDelegate.
 */
UCLASS()
class LABCRAFT_API UGoogleAIProBridgeSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;

    /** Request synthesis prediction from Google AI Pro (Gemini) */
    UFUNCTION(BlueprintCallable, Category = "ChemBox|AI|GoogleAIPro")
    void RequestSynthesisPrediction(
        const TArray<FString>& ReactantSMILES,
        float TemperatureKelvin,
        float PressureBar,
        const FString& SolventSMILES = TEXT("")
    );

    /** Cancel any in-flight request */
    UFUNCTION(BlueprintCallable, Category = "ChemBox|AI|GoogleAIPro")
    void CancelPendingRequest();

    /** Check if a request is currently in progress */
    UFUNCTION(BlueprintPure, Category = "ChemBox|AI|GoogleAIPro")
    bool IsRequestPending() const { return bRequestPending; }

    /** Get current retry attempt number */
    UFUNCTION(BlueprintPure, Category = "ChemBox|AI|GoogleAIPro")
    int32 GetCurrentRetryAttempt() const { return CurrentRetryAttempt; }

    /** Set mock transport for headless testing */
    UFUNCTION(BlueprintCallable, Category = "ChemBox|AI|GoogleAIPro")
    void SetMockTransport(TScriptInterface<IChemInferenceTransport> MockTransport);

    // Configuration
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox|AI|GoogleAIPro|Config", meta = (DisplayName = "Gemini API Base URL"))
    FString GeminiBaseURL = TEXT("https://generativelanguage.googleapis.com/v1beta/models/gemini-pro:generateContent");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox|AI|GoogleAIPro|Config", meta = (DisplayName = "API Key"))
    FString APIKey;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox|AI|GoogleAIPro|Config", meta = (DisplayName = "Model Name"))
    FString ModelName = TEXT("gemini-pro");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox|AI|GoogleAIPro|Config", meta = (DisplayName = "Temperature"))
    float InferenceTemperature = 0.05f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox|AI|GoogleAIPro|Config", meta = (DisplayName = "Max Output Tokens"))
    int32 MaxOutputTokens = 512;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox|AI|GoogleAIPro|Config", meta = (DisplayName = "Max Retry Attempts"))
    int32 MaxRetryAttempts = 3;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox|AI|GoogleAIPro|Config", meta = (DisplayName = "Base Retry Delay (seconds)"))
    float BaseRetryDelaySeconds = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox|AI|GoogleAIPro|Config", meta = (DisplayName = "Request Timeout (seconds)"))
    float RequestTimeoutSeconds = 30.0f;

    // Delegates
    UPROPERTY(BlueprintAssignable, Category = "ChemBox|AI|GoogleAIPro")
    FOnGoogleAIProInferenceComplete OnInferenceComplete;

    UPROPERTY(BlueprintAssignable, Category = "ChemBox|AI|GoogleAIPro")
    FOnGoogleAIProInferenceError OnInferenceError;

    // Status
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ChemBox|AI|GoogleAIPro|Status")
    bool bRequestPending = false;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ChemBox|AI|GoogleAIPro|Status")
    FString LastErrorMessage;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ChemBox|AI|GoogleAIPro|Status")
    int32 CurrentRetryAttempt = 0;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ChemBox|AI|GoogleAIPro|Status")
    bool bFailoverTriggered = false;

protected:
    // Real HTTP transport implementation (implements shared IChemInferenceTransport interface with extended SendRequestWithHeaders)
    class FHttpTransport : public IChemInferenceTransport
    {
    public:
        virtual void SendRequest(const FString& URL, const FString& Verb, const FString& Content,
            TFunction<void(int32, const FString&, bool)> OnComplete) override
        {
            // Default implementation - unused for Google AI Pro
            OnComplete(0, TEXT(""), false);
        }
        virtual void SendStreamingRequest(const FString& URL, const FString& Verb, const FString& Content,
            TFunction<void(const FString&)> OnChunk, TFunction<void(int32, const FString&, bool)> OnComplete) override
        {
            // Not used for Google AI Pro
            OnComplete(0, TEXT(""), false);
        }
        virtual void Cancel() override {}

        // Google AI Pro specific method with headers
        virtual void SendRequestWithHeaders(const FString& URL, const FString& Verb, const FString& Content,
            const TMap<FString, FString>& Headers,
            TFunction<void(int32, const FString&, const TMap<FString, FString>&, bool)> OnComplete) = 0;
    };

    // Retry state
    struct FGoogleAIProPendingRequest
    {
        TArray<FString> ReactantSMILES;
        float TemperatureKelvin = 0.0f;
        float PressureBar = 0.0f;
        FString SolventSMILES;
        int32 RetryAttempt = 0;
        double RequestStartTime = 0.0;
    };

    TSharedPtr<IChemInferenceTransport> Transport;
    TUniquePtr<FHttpTransport> DefaultTransport;
    TUniquePtr<FGoogleAIProPendingRequest> PendingRequest;

    void OnRequestComplete(int32 ResponseCode, const FString& ResponseBody, const TMap<FString, FString>& ResponseHeaders, bool bWasSuccessful);
    bool ParseGeminiResponse(const FString& ResponseBody, FChemInferencePayload& OutPayload) const;
    FString BuildRequestBody(const TArray<FString>& ReactantSMILES, float TemperatureKelvin, float PressureBar, const FString& SolventSMILES) const;
    void ScheduleRetry(const FString& Reason);
    void TriggerFailover(const FString& Reason);
    bool ShouldRetry(int32 ResponseCode) const;
    float CalculateRetryDelay(int32 Attempt) const;
};