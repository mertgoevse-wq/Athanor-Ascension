// Copyright Epic Games, Inc. All Rights Reserved.

#include "ChemBox/ChemLLMInferenceSubsystem.h"
#include "HttpModule.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Async/Async.h"
#include "Misc/DateTime.h"

struct FChemLLMPendingRequest
{
    TArray<FString> ReactantSMILES;
    float TemperatureKelvin = 0.0f;
    float PressureBar = 0.0f;
    FString SolventSMILES;
    double StartTime = 0.0;
    int32 TokensReceived = 0;
    FString AccumulatedBuffer;
};

void UChemLLMInferenceSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);

    // Create default HTTP transport
    DefaultTransport = MakeUnique<FHttpTransport>();
    Transport = DefaultTransport.Get();
}

void UChemLLMInferenceSubsystem::Deinitialize()
{
    CancelPendingRequest();
    Transport.Reset();
    DefaultTransport.Reset();
    Super::Deinitialize();
}

void UChemLLMInferenceSubsystem::SetMockTransport(TSharedPtr<IChemInferenceTransport> MockTransport)
{
    Transport = MockTransport;
}

void UChemLLMInferenceSubsystem::RequestSynthesisPrediction(
    const TArray<FString>& ReactantSMILES,
    float TemperatureKelvin,
    float PressureBar,
    const FString& SolventSMILES)
{
    if (bRequestPending)
    {
        UE_LOG(LogTemp, Warning, TEXT("ChemLLM: Request already pending, ignoring new request"));
        return;
    }

    if (ReactantSMILES.IsEmpty())
    {
        OnInferenceError.Broadcast(TEXT("No reactants provided"));
        return;
    }

    if (!Transport.IsValid())
    {
        OnInferenceError.Broadcast(TEXT("No transport available (HTTP module not loaded)"));
        return;
    }

    // Create pending request state
    PendingRequest = MakeUnique<FChemLLMPendingRequest>();
    PendingRequest->ReactantSMILES = ReactantSMILES;
    PendingRequest->TemperatureKelvin = TemperatureKelvin;
    PendingRequest->PressureBar = PressureBar;
    PendingRequest->SolventSMILES = SolventSMILES;
    PendingRequest->StartTime = FPlatformTime::Seconds();
    PendingRequest->TokensReceived = 0;
    PendingRequest->AccumulatedBuffer.Empty();

    bRequestPending = true;
    LastErrorMessage.Empty();
    TokensReceived = 0;

    // Build request
    FString RequestBody = BuildRequestBody(ReactantSMILES, TemperatureKelvin, PressureBar, SolventSMILES);
    FString URL = OllamaBaseURL + TEXT("/api/generate");

    if (bEnableStreaming)
    {
        // Streaming NDJSON request
        Transport->SendStreamingRequest(
            URL,
            TEXT("POST"),
            RequestBody,
            [this](const FString& Chunk) { OnStreamChunk(Chunk); },
            [this](int32 ResponseCode, const FString& ResponseBody, bool bWasSuccessful) { OnStreamComplete(ResponseCode, ResponseBody, bWasSuccessful); }
        );
    }
    else
    {
        // Non-streaming request
        Transport->SendRequest(
            URL,
            TEXT("POST"),
            RequestBody,
            [this](int32 ResponseCode, const FString& ResponseBody, bool bWasSuccessful) { OnRequestComplete(ResponseCode, ResponseBody, bWasSuccessful); }
        );
    }

    // Set up total timeout watchdog
    AsyncTask(ENamedThreads::GameThread, [this]()
    {
        double StartTime = PendingRequest.IsValid() ? PendingRequest->StartTime : 0.0;
        while (bRequestPending && (FPlatformTime::Seconds() - StartTime) < TotalRequestTimeoutSeconds)
        {
            FPlatformProcess::Sleep(0.1);
        }
        if (bRequestPending)
        {
            // Timeout - trigger failover
            TriggerFailover(FString::Printf(TEXT("Total request timeout after %.1f seconds"), TotalRequestTimeoutSeconds));
        }
    });
}

void UChemLLMInferenceSubsystem::CancelPendingRequest()
{
    if (bRequestPending && Transport.IsValid())
    {
        Transport->Cancel();
    }
    bRequestPending = false;
    PendingRequest.Reset();
}

void UChemLLMInferenceSubsystem::OnRequestComplete(int32 ResponseCode, const FString& ResponseBody, bool bWasSuccessful)
{
    if (!bRequestPending)
    {
        return; // Already cancelled or completed
    }

    bRequestPending = false;

    if (!bWasSuccessful)
    {
        FString ErrorMsg = FString::Printf(TEXT("HTTP request failed: %d"), ResponseCode);
        LastErrorMessage = ErrorMsg;
        TriggerFailover(ErrorMsg);
        return;
    }

    // Parse response
    FChemInferencePayload Payload;
    if (ParseNDJSONResponse(ResponseBody, Payload))
    {
        Payload.SourceTier = TEXT("Tier2_ChemLLM");
        OnInferenceComplete.Broadcast(Payload);
    }
    else
    {
        FString ErrorMsg = TEXT("Failed to parse ChemLLM response as valid NDJSON");
        LastErrorMessage = ErrorMsg;
        TriggerFailover(ErrorMsg);
    }

    PendingRequest.Reset();
}

void UChemLLMInferenceSubsystem::OnStreamChunk(const FString& Chunk)
{
    if (!bRequestPending || !PendingRequest.IsValid())
    {
        return;
    }

    // Accumulate chunk for NDJSON boundary handling
    PendingRequest->AccumulatedBuffer += Chunk;
    PendingRequest->TokensReceived++;
    TokensReceived = PendingRequest->TokensReceived;

    // Process complete lines (NDJSON is line-delimited)
    TArray<FString> Lines;
    PendingRequest->AccumulatedBuffer.ParseIntoArrayLines(Lines, true);

    // Keep the last (potentially incomplete) line in buffer
    if (Lines.Num() > 0)
    {
        FString LastLine = Lines[Lines.Num() - 1];
        if (!LastLine.EndsWith(TEXT("\n")) && !LastLine.IsEmpty())
        {
            // Incomplete line - keep it
            PendingRequest->AccumulatedBuffer = LastLine;
            Lines.RemoveAt(Lines.Num() - 1);
        }
        else
        {
            // All lines complete
            PendingRequest->AccumulatedBuffer.Empty();
        }

        // Process complete lines
        for (const FString& Line : Lines)
        {
            if (Line.TrimStartAndEnd().IsEmpty())
            {
                continue;
            }

            FChemInferencePayload Payload;
            if (ParseNDJSONResponse(Line, Payload))
            {
                // Partial result - could broadcast incrementally if needed
                // For now, we wait for the final complete response
            }
        }
    }
}

void UChemLLMInferenceSubsystem::OnStreamComplete(int32 ResponseCode, const FString& FinalBody, bool bWasSuccessful)
{
    if (!bRequestPending)
    {
        return;
    }

    bRequestPending = false;

    if (!bWasSuccessful)
    {
        FString ErrorMsg = FString::Printf(TEXT("Streaming request failed: %d"), ResponseCode);
        LastErrorMessage = ErrorMsg;
        TriggerFailover(ErrorMsg);
        PendingRequest.Reset();
        return;
    }

    // Process any remaining buffer
    if (!PendingRequest->AccumulatedBuffer.IsEmpty())
    {
        FChemInferencePayload Payload;
        if (ParseNDJSONResponse(PendingRequest->AccumulatedBuffer, Payload))
        {
            Payload.SourceTier = TEXT("Tier2_ChemLLM");
            OnInferenceComplete.Broadcast(Payload);
            PendingRequest.Reset();
            return;
        }
    }

    // Try parsing final body
    FChemInferencePayload Payload;
    if (ParseNDJSONResponse(FinalBody, Payload))
    {
        Payload.SourceTier = TEXT("Tier2_ChemLLM");
        OnInferenceComplete.Broadcast(Payload);
    }
    else
    {
        FString ErrorMsg = TEXT("Failed to parse final streaming response");
        LastErrorMessage = ErrorMsg;
        TriggerFailover(ErrorMsg);
    }

    PendingRequest.Reset();
}

bool UChemLLMInferenceSubsystem::ParseNDJSONResponse(const FString& FullResponse, FChemInferencePayload& OutPayload) const
{
    TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(FullResponse);
    TSharedPtr<FJsonObject> JsonObject;

    if (!FJsonSerializer::Deserialize(Reader, JsonObject) || !JsonObject.IsValid())
    {
        return false;
    }

    // Check for Ollama's "done" field
    bool bDone = JsonObject->GetBoolField(TEXT("done"));

    // Extract response text (could be in "response" for streaming or "response" for non-streaming)
    FString ResponseText = JsonObject->GetStringField(TEXT("response"));

    // For streaming, the final chunk has "done": true and accumulated response
    // For non-streaming, the whole response is in "response"

    // Try to parse the response text as JSON (the actual payload)
    if (ResponseText.IsEmpty())
    {
        return false;
    }

    TSharedRef<TJsonReader<>> PayloadReader = TJsonReaderFactory<>::Create(ResponseText);
    TSharedPtr<FJsonObject> PayloadObject;

    if (!FJsonSerializer::Deserialize(PayloadReader, PayloadObject) || !PayloadObject.IsValid())
    {
        // Not JSON - might be plain text, try to extract structured data
        // For ChemLLM, we expect structured JSON output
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

    // Parse predicted products (array of SMILES strings)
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

    // Parse conditions (object with string values)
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

FString UChemLLMInferenceSubsystem::BuildRequestBody(
    const TArray<FString>& ReactantSMILES,
    float TemperatureKelvin,
    float PressureBar,
    const FString& SolventSMILES) const
{
    TSharedPtr<FJsonObject> RequestObject = MakeShareable(new FJsonObject());

    RequestObject->SetStringField(TEXT("model"), ModelName);
    RequestObject->SetNumberField(TEXT("temperature"), InferenceTemperature);
    RequestObject->SetNumberField(TEXT("num_predict"), MaxPredictTokens);
    RequestObject->SetBoolField(TEXT("stream"), bEnableStreaming);

    // Build prompt with chemical context
    FString Prompt = TEXT("Predict the reaction products for the following chemical reaction.\n");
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
    Prompt += TEXT("\n\nOutput ONLY valid JSON with these fields:\n");
    Prompt += TEXT("{\n");
    Prompt += TEXT("  \"predicted_products\": [\"SMILES1\", \"SMILES2\"],\n");
    Prompt += TEXT("  \"conditions\": {\"temperature\": \"298.15 K\", \"pressure\": \"1.0 bar\", \"catalyst\": \"none\", \"solvent\": \"water\"},\n");
    Prompt += TEXT("  \"enthalpy_delta\": -285.8,\n");
    Prompt += TEXT("  \"rate_constant_k\": 1.2e-3,\n");
    Prompt += TEXT("  \"confidence\": 0.95\n");
    Prompt += TEXT("}\n");

    RequestObject->SetStringField(TEXT("prompt"), Prompt);

    FString OutputString;
    TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&OutputString);
    FJsonSerializer::Serialize(RequestObject.ToSharedRef(), Writer);

    return OutputString;
}

void UChemLLMInferenceSubsystem::TriggerFailover(const FString& Reason)
{
    UE_LOG(LogTemp, Log, TEXT("ChemLLM Tier 2 failover triggered: %s"), *Reason);
    LastErrorMessage = Reason;
    OnInferenceError.Broadcast(Reason);
    // The cascade coordinator (FChemInferenceCoordinator) listens to OnInferenceError
    // and automatically advances to Tier 3 (Google AI Pro)
}

// ============================================================================
// FHttpTransport Implementation
// ============================================================================

void UChemLLMInferenceSubsystem::FHttpTransport::SendRequest(
    const FString& URL, const FString& Verb, const FString& Content,
    TFunction<void(int32, const FString&, bool)> OnComplete)
{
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

void UChemLLMInferenceSubsystem::FHttpTransport::SendStreamingRequest(
    const FString& URL, const FString& Verb, const FString& Content,
    TFunction<void(const FString&)> OnChunk,
    TFunction<void(int32, const FString&, bool)> OnComplete)
{
    TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = FHttpModule::Get().CreateRequest();
    Request->SetURL(URL);
    Request->SetVerb(Verb);
    Request->SetHeader(TEXT("Content-Type"), TEXT("application/json"));
    Request->SetContentAsString(Content);

    // For streaming, we need to process response as it arrives
    // Unreal's HTTP module doesn't natively support streaming callbacks,
    // so we'll simulate by polling or use a custom approach
    // For now, treat as non-streaming and parse NDJSON at completion
    // A full streaming implementation would require a custom HTTP transport

    Request->OnProcessRequestComplete().BindLambda([OnChunk, OnComplete](FHttpRequestPtr RequestPtr, FHttpResponsePtr ResponsePtr, bool bWasSuccessful)
    {
        int32 ResponseCode = 0;
        FString ResponseBody;

        if (ResponsePtr.IsValid())
        {
            ResponseCode = ResponsePtr->GetResponseCode();
            ResponseBody = ResponsePtr->GetContentAsString();
        }

        // Simulate chunk callbacks for each line
        if (bWasSuccessful && !ResponseBody.IsEmpty())
        {
            TArray<FString> Lines;
            ResponseBody.ParseIntoArrayLines(Lines, true);
            for (const FString& Line : Lines)
            {
                if (!Line.TrimStartAndEnd().IsEmpty())
                {
                    OnChunk(Line + TEXT("\n"));
                }
            }
        }

        OnComplete(ResponseCode, ResponseBody, bWasSuccessful);
    });

    Request->ProcessRequest();
}

void UChemLLMInferenceSubsystem::FHttpTransport::Cancel()
{
    // Note: Unreal's IHttpRequest doesn't have a direct Cancel method
    // In practice, we'd need to track requests and destroy them
    // This is a limitation of the default HTTP module
}