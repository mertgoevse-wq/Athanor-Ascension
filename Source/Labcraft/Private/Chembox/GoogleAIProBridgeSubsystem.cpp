// Copyright Epic Games, Inc. All Rights Reserved.

#include "ChemBox/GoogleAIProBridgeSubsystem.h"
#include "HttpModule.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Async/Async.h"
#include "Math/UnrealMathUtility.h"

void UGoogleAIProBridgeSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);

    DefaultTransport = MakeUnique<FHttpTransport>();
    Transport = DefaultTransport.Get();
}

void UGoogleAIProBridgeSubsystem::Deinitialize()
{
    CancelPendingRequest();
    Transport.Reset();
    DefaultTransport.Reset();
    Super::Deinitialize();
}

void UGoogleAIProBridgeSubsystem::SetMockTransport(IChemInferenceTransport* MockTransport)
{
    Transport = MockTransport;
}

void UGoogleAIProBridgeSubsystem::RequestSynthesisPrediction(
    const TArray<FString>& ReactantSMILES,
    float TemperatureKelvin,
    float PressureBar,
    const FString& SolventSMILES)
{
    if (bRequestPending)
    {
        UE_LOG(LogTemp, Warning, TEXT("GoogleAIPro: Request already pending, ignoring new request"));
        return;
    }

    if (ReactantSMILES.IsEmpty())
    {
        OnInferenceError.Broadcast(TEXT("No reactants provided"));
        return;
    }

    if (!Transport.IsValid())
    {
        OnInferenceError.Broadcast(TEXT("No transport available"));
        return;
    }

    if (APIKey.IsEmpty())
    {
        UE_LOG(LogTemp, Warning, TEXT("GoogleAIPro: No API key configured, will failover to Tier 4"));
        TriggerFailover(TEXT("No API key configured"));
        return;
    }

    // Initialize pending request
    PendingRequest = MakeUnique<FGoogleAIProPendingRequest>();
    PendingRequest->ReactantSMILES = ReactantSMILES;
    PendingRequest->TemperatureKelvin = TemperatureKelvin;
    PendingRequest->PressureBar = PressureBar;
    PendingRequest->SolventSMILES = SolventSMILES;
    PendingRequest->RetryAttempt = 0;
    PendingRequest->RequestStartTime = FPlatformTime::Seconds();

    bRequestPending = true;
    bFailoverTriggered = false;
    CurrentRetryAttempt = 0;
    LastErrorMessage.Empty();

    ExecuteRequest();
}

void UGoogleAIProBridgeSubsystem::ExecuteRequest()
{
    if (!bRequestPending || !PendingRequest.IsValid() || !Transport.IsValid())
    {
        return;
    }

    FString RequestBody = BuildRequestBody(
        PendingRequest->ReactantSMILES,
        PendingRequest->TemperatureKelvin,
        PendingRequest->PressureBar,
        PendingRequest->SolventSMILES
    );

    FString URL = GeminiBaseURL + TEXT("?key=") + APIKey;

    TMap<FString, FString> Headers;
    Headers.Add(TEXT("Content-Type"), TEXT("application/json"));

    CurrentRetryAttempt = PendingRequest->RetryAttempt;

    // Cast to access SendRequestWithHeaders method
    if (auto* HttpTransport = static_cast<FHttpTransport*>(Transport.Get()))
    {
        HttpTransport->SendRequestWithHeaders(
            URL,
            TEXT("POST"),
            RequestBody,
            Headers,
            [this](int32 ResponseCode, const FString& ResponseBody, const TMap<FString, FString>& ResponseHeaders, bool bWasSuccessful)
            {
                OnRequestComplete(ResponseCode, ResponseBody, ResponseHeaders, bWasSuccessful);
            }
        );
    }
}

void UGoogleAIProBridgeSubsystem::CancelPendingRequest()
{
    if (bRequestPending && Transport.IsValid())
    {
        Transport->Cancel();
    }
    bRequestPending = false;
    PendingRequest.Reset();
    CurrentRetryAttempt = 0;
}

void UGoogleAIProBridgeSubsystem::OnRequestComplete(
    int32 ResponseCode,
    const FString& ResponseBody,
    const TMap<FString, FString>& ResponseHeaders,
    bool bWasSuccessful)
{
    if (!bRequestPending || !PendingRequest.IsValid())
    {
        return;
    }

    // Check for quota exceeded (429) - immediate failover to Tier 4
    if (ResponseCode == 429)
    {
        UE_LOG(LogTemp, Log, TEXT("GoogleAIPro: Quota exceeded (429), immediate failover to Tier 4"));
        TriggerFailover(TEXT("Quota exceeded (HTTP 429)"));
        return;
    }

    // Check for successful response
    if (bWasSuccessful && ResponseCode == 200)
    {
        FChemInferencePayload Payload;
        if (ParseGeminiResponse(ResponseBody, Payload))
        {
            Payload.SourceTier = TEXT("Tier3_GoogleAIPro");
            bRequestPending = false;
            OnInferenceComplete.Broadcast(Payload);
            PendingRequest.Reset();
            return;
        }
        else
        {
            UE_LOG(LogTemp, Warning, TEXT("GoogleAIPro: Failed to parse valid response, will retry if attempts remain"));
            // Fall through to retry logic
        }
    }

    // Check if we should retry
    if (ShouldRetry(ResponseCode) && PendingRequest->RetryAttempt < MaxRetryAttempts)
    {
        ScheduleRetry(FString::Printf(TEXT("HTTP %d: %s"), ResponseCode, bWasSuccessful ? TEXT("Parse error") : TEXT("Network error")));
        return;
    }

    // Exhausted retries or non-retryable error - failover to Tier 4
    FString Reason = FString::Printf(TEXT("Request failed after %d attempts (last: HTTP %d)"), PendingRequest->RetryAttempt + 1, ResponseCode);
    TriggerFailover(Reason);
}

bool UGoogleAIProBridgeSubsystem::ShouldRetry(int32 ResponseCode) const
{
    // Retry on 5xx server errors, 408 timeout, 429 handled separately, network failures
    return (ResponseCode >= 500 && ResponseCode < 600) || ResponseCode == 408 || ResponseCode == 0;
}

float UGoogleAIProBridgeSubsystem::CalculateRetryDelay(int32 Attempt) const
{
    // Exponential backoff: 1.0s → 2.0s → 4.0s
    return BaseRetryDelaySeconds * FMath::Pow(2.0f, static_cast<float>(Attempt));
}

void UGoogleAIProBridgeSubsystem::ScheduleRetry(const FString& Reason)
{
    if (!PendingRequest.IsValid())
    {
        return;
    }

    int32 Attempt = PendingRequest->RetryAttempt;
    float Delay = CalculateRetryDelay(Attempt);

    UE_LOG(LogTemp, Log, TEXT("GoogleAIPro: Scheduling retry %d/%d in %.1fs (%s)"), Attempt + 1, MaxRetryAttempts, Delay, *Reason);

    PendingRequest->RetryAttempt++;

    // Use async task for delay
    AsyncTask(ENamedThreads::GameThread, [this, Delay]()
    {
        double StartTime = FPlatformTime::Seconds();
        while (bRequestPending && (FPlatformTime::Seconds() - StartTime) < Delay)
        {
            FPlatformProcess::Sleep(0.05);
        }
        if (bRequestPending)
        {
            ExecuteRequest();
        }
    });
}

void UGoogleAIProBridgeSubsystem::TriggerFailover(const FString& Reason)
{
    UE_LOG(LogTemp, Log, TEXT("GoogleAIPro Tier 3 failover triggered: %s"), *Reason);

    bFailoverTriggered = true;
    bRequestPending = false;
    LastErrorMessage = Reason;
    OnInferenceError.Broadcast(Reason);
    // FChemInferenceCoordinator listens and advances to Tier 4
    PendingRequest.Reset();
}

bool UGoogleAIProBridgeSubsystem::ParseGeminiResponse(const FString& ResponseBody, FChemInferencePayload& OutPayload) const
{
    TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(ResponseBody);
    TSharedPtr<FJsonObject> JsonObject;

    if (!FJsonSerializer::Deserialize(Reader, JsonObject) || !JsonObject.IsValid())
    {
        return false;
    }

    // Gemini response structure:
    // {
    //   "candidates": [
    //     {
    //       "content": {
    //         "parts": [{"text": "{\"predicted_products\":[...],...}"}]
    //       }
    //     }
    //   ]
    // }

    const TArray<TSharedPtr<FJsonValue>>* CandidatesArray = nullptr;
    if (!JsonObject->TryGetArrayField(TEXT("candidates"), CandidatesArray) || CandidatesArray->IsEmpty())
    {
        return false;
    }

    TSharedPtr<FJsonObject> FirstCandidate = (*CandidatesArray)[0]->AsObject();
    if (!FirstCandidate.IsValid())
    {
        return false;
    }

    TSharedPtr<FJsonObject> Content = FirstCandidate->GetObjectField(TEXT("content"));
    if (!Content.IsValid())
    {
        return false;
    }

    const TArray<TSharedPtr<FJsonValue>>* PartsArray = nullptr;
    if (!Content->TryGetArrayField(TEXT("parts"), PartsArray) || PartsArray->IsEmpty())
    {
        return false;
    }

    TSharedPtr<FJsonObject> FirstPart = (*PartsArray)[0]->AsObject();
    if (!FirstPart.IsValid())
    {
        return false;
    }

    FString ResponseText = FirstPart->GetStringField(TEXT("text"));

    if (ResponseText.IsEmpty())
    {
        return false;
    }

    // Parse the inner JSON (the actual chemical payload)
    TSharedRef<TJsonReader<>> PayloadReader = TJsonReaderFactory<>::Create(ResponseText);
    TSharedPtr<FJsonObject> PayloadObject;

    if (!FJsonSerializer::Deserialize(PayloadReader, PayloadObject) || !PayloadObject.IsValid())
    {
        return false;
    }

    // Validate required fields
    if (!PayloadObject->HasField(TEXT("predicted_products")) ||
        !PayloadObject->HasField(TEXT("conditions")) ||
        !PayloadObject->HasField(TEXT("enthalpy_delta")) ||
        !PayloadObject->HasField(TEXT("rate_constant_k")))
    {
        return false;
    }

    // Parse predicted products
    const TArray<TSharedPtr<FJsonValue>>* ProductsArray = nullptr;
    if (PayloadObject->TryGetArrayField(TEXT("predicted_products"), ProductsArray))
    {
        for (const TSharedPtr<FJsonValue>& Value : *ProductsArray)
        {
            if (Value->Type == EJson::String)
            {
                OutPayload.PredictedProductSMILES.Add(Value->AsString());
            }
        }
    }

    // Parse conditions
    TSharedPtr<FJsonObject> ConditionsObj = PayloadObject->GetObjectField(TEXT("conditions"));
    if (ConditionsObj.IsValid())
    {
        for (const auto& Pair : ConditionsObj->Values)
        {
            OutPayload.Conditions.Add(Pair.Key, Pair.Value->AsString());
        }
    }

    // Parse numeric fields
    OutPayload.EnthalpyDeltaKJPerMol = PayloadObject->GetNumberField(TEXT("enthalpy_delta"));
    OutPayload.RateConstantK = PayloadObject->GetNumberField(TEXT("rate_constant_k"));
    OutPayload.ConfidenceScore = PayloadObject->GetNumberField(TEXT("confidence"));

    OutPayload.bValid = true;
    return true;
}

FString UGoogleAIProBridgeSubsystem::BuildRequestBody(
    const TArray<FString>& ReactantSMILES,
    float TemperatureKelvin,
    float PressureBar,
    const FString& SolventSMILES) const
{
    TSharedPtr<FJsonObject> RequestObject = MakeShareable(new FJsonObject());

    // Generation config
    TSharedPtr<FJsonObject> GenerationConfig = MakeShareable(new FJsonObject());
    GenerationConfig->SetNumberField(TEXT("temperature"), InferenceTemperature);
    GenerationConfig->SetNumberField(TEXT("maxOutputTokens"), MaxOutputTokens);
    GenerationConfig->SetNumberField(TEXT("topP"), 0.95);
    GenerationConfig->SetNumberField(TEXT("topK"), 40);
    RequestObject->SetObjectField(TEXT("generationConfig"), GenerationConfig);

    // Safety settings - disable for chemical prediction
    TArray<TSharedPtr<FJsonValue>> SafetySettings;
    auto AddSafetySetting = [&](const FString& Category)
    {
        TSharedPtr<FJsonObject> Setting = MakeShareable(new FJsonObject());
        Setting->SetStringField(TEXT("category"), Category);
        Setting->SetStringField(TEXT("threshold"), TEXT("BLOCK_NONE"));
        SafetySettings.Add(MakeShareable(new FJsonValueObject(Setting)));
    };
    AddSafetySetting(TEXT("HARM_CATEGORY_HARASSMENT"));
    AddSafetySetting(TEXT("HARM_CATEGORY_HATE_SPEECH"));
    AddSafetySetting(TEXT("HARM_CATEGORY_SEXUALLY_EXPLICIT"));
    AddSafetySetting(TEXT("HARM_CATEGORY_DANGEROUS_CONTENT"));
    RequestObject->SetArrayField(TEXT("safetySettings"), SafetySettings);

    // Build prompt with structured output instruction
    FString Prompt = TEXT("You are a computational chemistry engine. Predict reaction products and conditions.\n");
    Prompt += TEXT("Reactants (SMILES): ");
    for (int32 i = 0; i < ReactantSMILES.Num(); ++i)
    {
        if (i > 0) Prompt += TEXT(" + ");
        Prompt += ReactantSMILES[i];
    }
    Prompt += FString::Printf(TEXT("\nTemperature: %.2f K\nPressure: %.2f bar"), TemperatureKelvin, PressureBar);
    if (!SolventSMILES.IsEmpty())
    {
        Prompt += FString::Printf(TEXT("\nSolvent: %s"), *SolventSMILES);
    }
    Prompt += TEXT("\n\nOutput ONLY valid JSON (no markdown, no explanation) with EXACTLY these fields:\n");
    Prompt += TEXT("{\n");
    Prompt += TEXT("  \"predicted_products\": [\"SMILES1\", \"SMILES2\"],\n");
    Prompt += TEXT("  \"conditions\": {\"temperature\": \"298.15 K\", \"pressure\": \"1.0 bar\", \"catalyst\": \"none\", \"solvent\": \"water\"},\n");
    Prompt += TEXT("  \"enthalpy_delta\": -285.8,\n");
    Prompt += TEXT("  \"rate_constant_k\": 1.2e-3,\n");
    Prompt += TEXT("  \"confidence\": 0.95\n");
    Prompt += TEXT("}\n");

    // Contents array
    TSharedPtr<FJsonObject> Content = MakeShareable(new FJsonObject());
    Content->SetStringField(TEXT("role"), TEXT("user"));

    TArray<TSharedPtr<FJsonValue>> Parts;
    TSharedPtr<FJsonObject> Part = MakeShareable(new FJsonObject());
    Part->SetStringField(TEXT("text"), Prompt);
    Parts.Add(MakeShareable(new FJsonValueObject(Part)));
    Content->SetArrayField(TEXT("parts"), Parts);

    TArray<TSharedPtr<FJsonValue>> Contents;
    Contents.Add(MakeShareable(new FJsonValueObject(Content)));
    RequestObject->SetArrayField(TEXT("contents"), Contents);

    FString OutputString;
    TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&OutputString);
    FJsonSerializer::Serialize(RequestObject.ToSharedRef(), Writer);

    return OutputString;
}

// ============================================================================
// FHttpTransport Implementation (implements shared IChemInferenceTransport)
// ============================================================================

void UGoogleAIProBridgeSubsystem::FHttpTransport::SendRequest(
    const FString& URL,
    const FString& Verb,
    const FString& Content,
    TFunction<void(int32, const FString&, bool)> OnComplete)
{
    // Default implementation - unused for Google AI Pro (uses SendRequestWithHeaders)
    TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = FHttpModule::Get().CreateRequest();
    Request->SetURL(URL);
    Request->SetVerb(Verb);
    Request->SetHeader(TEXT("Content-Type"), TEXT("application/json"));
    Request->SetContentAsString(Content);

    Request->OnProcessRequestComplete().BindLambda([OnComplete](FHttpRequestPtr RequestPtr, FHttpResponsePtr ResponsePtr, bool bWasSuccessful)
    {
        int32 ResponseCode = 0;
        FString ResponseBody;

        if (ResponsePtr.IsValid())
        {
            ResponseCode = ResponsePtr->GetResponseCode();
            ResponseBody = ResponsePtr->GetContentAsString();
        }

        OnComplete(ResponseCode, ResponseBody, bWasSuccessful);
    });

    Request->ProcessRequest();
}

void UGoogleAIProBridgeSubsystem::FHttpTransport::SendStreamingRequest(
    const FString& URL,
    const FString& Verb,
    const FString& Content,
    TFunction<void(const FString&)> OnChunk,
    TFunction<void(int32, const FString&, bool)> OnComplete)
{
    // Not used for Google AI Pro
    OnComplete(0, TEXT(""), false);
}

void UGoogleAIProBridgeSubsystem::FHttpTransport::SendRequestWithHeaders(
    const FString& URL,
    const FString& Verb,
    const FString& Content,
    const TMap<FString, FString>& Headers,
    TFunction<void(int32, const FString&, const TMap<FString, FString>&, bool)> OnComplete)
{
    TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = FHttpModule::Get().CreateRequest();
    Request->SetURL(URL);
    Request->SetVerb(Verb);

    for (const auto& Header : Headers)
    {
        Request->SetHeader(Header.Key, Header.Value);
    }

    Request->SetContentAsString(Content);

    Request->OnProcessRequestComplete().BindLambda([OnComplete](FHttpRequestPtr RequestPtr, FHttpResponsePtr ResponsePtr, bool bWasSuccessful)
    {
        int32 ResponseCode = 0;
        FString ResponseBody;
        TMap<FString, FString> ResponseHeaders;

        if (ResponsePtr.IsValid())
        {
            ResponseCode = ResponsePtr->GetResponseCode();
            ResponseBody = ResponsePtr->GetContentAsString();

            // Extract headers
            TArray<FString> HeaderKeys;
            ResponsePtr->GetHeaders(HeaderKeys);
            for (const FString& Key : HeaderKeys)
            {
                ResponseHeaders.Add(Key, ResponsePtr->GetHeader(Key));
            }
        }

        OnComplete(ResponseCode, ResponseBody, ResponseHeaders, bWasSuccessful);
    });

    Request->ProcessRequest();
}

void UGoogleAIProBridgeSubsystem::FHttpTransport::Cancel()
{
    // Unreal's HTTP module doesn't expose cancel directly
    // Requests are cancelled when the request object is destroyed
}