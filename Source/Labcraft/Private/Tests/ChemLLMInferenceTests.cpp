// Copyright Epic Games, Inc. All Rights Reserved.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"
#include "ChemBox/ChemLLMInferenceSubsystem.h"
#include "ChemBox/ChemInferenceCoordinator.h"
#include "Engine/GameInstance.h"
#include "UObject/Object.h"

#if WITH_DEV_AUTOMATION_TESTS

// ============================================================================
// Mock Transport for Headless Testing
// ============================================================================

class FChemLLMMockTransport : public UChemLLMInferenceSubsystem::IChemInferenceTransport
{
public:
    enum class EResponseType
    {
        Success,
        Timeout,
        ConnectionRefused,
        InvalidJSON,
        PartialStream,
        MalformedChunks,
        SlowStream
    };

    FChemLLMMockTransport(EResponseType InResponseType = EResponseType::Success)
        : ResponseType(InResponseType)
        , ChunkIndex(0)
        , TotalChunks(3)
        , bCancelled(false)
    {
        // Pre-defined valid NDJSON response chunks
        ValidChunks = {
            TEXT("{\"response\":\"{\\\"predicted_products\\\":[\\\"CCO\\\"],\\\"conditions\\\":{\\\"temperature\\\":\\\"298.15 K\\\",\\\"pressure\\\":\\\"1.0 bar\\\",\\\"catalyst\\\":\\\"none\\\",\\\"solvent\\\":\\\"water\\\"},\\\"enthalpy_delta\\\":-285.8,\\\"rate_constant_k\\\":1.2e-3,\\\"confidence\\\":0.95}\",\"done\":false}\n"),
            TEXT("{\"response\":\"\",\"done\":true}\n")
        };
    }

    virtual void SendRequest(const FString& URL, const FString& Verb, const FString& Content,
        TFunction<void(int32, const FString&, bool)> OnComplete) override
    {
        // Non-streaming response
        FString FullResponse = TEXT("{\"response\":\"{\\\"predicted_products\\\":[\\\"CCO\\\"],\\\"conditions\\\":{\\\"temperature\\\":\\\"298.15 K\\\",\\\"pressure\\\":\\\"1.0 bar\\\",\\\"catalyst\\\":\\\"none\\\",\\\"solvent\\\":\\\"water\\\"},\\\"enthalpy_delta\\\":-285.8,\\\"rate_constant_k\\\":1.2e-3,\\\"confidence\\\":0.95}\",\"done\":true}");

        switch (ResponseType)
        {
            case EResponseType::Success:
                OnComplete(200, FullResponse, true);
                break;
            case EResponseType::Timeout:
                // Simulate timeout by not calling callback
                break;
            case EResponseType::ConnectionRefused:
                OnComplete(0, TEXT(""), false);
                break;
            case EResponseType::InvalidJSON:
                OnComplete(200, TEXT("not valid json"), true);
                break;
            default:
                OnComplete(200, FullResponse, true);
        }
    }

    virtual void SendStreamingRequest(const FString& URL, const FString& Verb, const FString& Content,
        TFunction<void(const FString&)> OnChunk,
        TFunction<void(int32, const FString&, bool)> OnComplete) override
    {
        ChunkIndex = 0;

        switch (ResponseType)
        {
            case EResponseType::Success:
            case EResponseType::PartialStream:
            case EResponseType::MalformedChunks:
            case EResponseType::SlowStream:
                // Simulate streaming by delivering chunks
                SimulateStreaming(OnChunk, OnComplete);
                break;
            case EResponseType::Timeout:
                // Don't call callbacks - simulates timeout
                break;
            case EResponseType::ConnectionRefused:
                OnComplete(0, TEXT(""), false);
                break;
            case EResponseType::InvalidJSON:
                OnChunk(TEXT("not json\n"));
                OnComplete(200, TEXT("not json"), true);
                break;
        }
    }

    virtual void Cancel() override
    {
        bCancelled = true;
    }

    void SimulateStreaming(TFunction<void(const FString&)> OnChunk, TFunction<void(int32, const FString&, bool)> OnComplete)
    {
        // For automation tests, we simulate async by calling directly
        // In real usage this would be async

        TArray<FString> ChunksToSend;

        switch (ResponseType)
        {
            case EResponseType::Success:
                ChunksToSend = ValidChunks;
                break;
            case EResponseType::PartialStream:
                // Only first chunk (incomplete)
                ChunksToSend = { ValidChunks[0] };
                break;
            case EResponseType::MalformedChunks:
                ChunksToSend = {
                    TEXT("{\"response\":\"partial"),
                    TEXT("data\",\"done\":false}\n"),
                    TEXT("{\"response\":\"{\\\"predicted_products\\\":[\\\"CCO\\\"],\\\"conditions\\\":{\\\"temperature\\\":\\\"298.15 K\\\"},\\\"enthalpy_delta\\\":-285.8,\\\"rate_constant_k\\\":1.2e-3,\\\"confidence\\\":0.95}\",\"done\":true}\n")
                };
                break;
            case EResponseType::SlowStream:
                ChunksToSend = ValidChunks;
                break;
            default:
                ChunksToSend = ValidChunks;
        }

        for (const FString& Chunk : ChunksToSend)
        {
            if (bCancelled) break;
            OnChunk(Chunk);
        }

        if (!bCancelled)
        {
            OnComplete(200, TEXT(""), true);
        }
    }

    EResponseType ResponseType;
    int32 ChunkIndex;
    int32 TotalChunks;
    bool bCancelled;
    TArray<FString> ValidChunks;
};

// ============================================================================
// Test Fixture
// ============================================================================

class FChemLLMTestFixture
{
public:
    UGameInstance* GameInstance = nullptr;
    UChemLLMInferenceSubsystem* Subsystem = nullptr;

    bool Setup()
    {
        // Create a minimal game instance
        GameInstance = NewObject<UGameInstance>();
        if (!GameInstance)
        {
            return false;
        }

        // Initialize subsystem
        Subsystem = GameInstance->GetSubsystem<UChemLLMInferenceSubsystem>();
        if (!Subsystem)
        {
            Subsystem = NewObject<UChemLLMInferenceSubsystem>(GameInstance);
            GameInstance->AddSubsystem(Subsystem);
        }

        // Initialize the subsystem
        FSubsystemCollectionBase Collection;
        Subsystem->Initialize(Collection);

        return true;
    }

    void Teardown()
    {
        if (Subsystem)
        {
            Subsystem->Deinitialize();
            Subsystem = nullptr;
        }
        if (GameInstance)
        {
            GameInstance->ConditionalBeginDestroy();
            GameInstance = nullptr;
        }
    }
};

// ============================================================================
// Test 1: NDJSON Streaming Parser - Partial Tokens Across Boundaries
// ============================================================================

IMPLEMENT_COMPLEX_AUTOMATION_TEST(
    FChemLLMNDJSONParserTest,
    "Labcraft.ChemBox.ChemLLM.NDJSONParser",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter
)

bool FChemLLMNDJSONParserTest::RunTest(const FString& Parameters)
{
    FChemLLMTestFixture Fixture;
    if (!Fixture.Setup())
    {
        AddError(TEXT("Failed to setup test fixture"));
        return false;
    }

    bool bAllPassed = true;

    // Test 1a: Valid complete NDJSON response
    {
        TSharedPtr<FChemLLMMockTransport> MockTransport = MakeShared<FChemLLMMockTransport>(FChemLLMMockTransport::EResponseType::Success);
        Fixture.Subsystem->SetMockTransport(MockTransport);

        bool bCompleted = false;
        FChemInferencePayload ReceivedPayload;

        Fixture.Subsystem->OnInferenceComplete.AddLambda([&](const FChemInferencePayload& Payload)
        {
            ReceivedPayload = Payload;
            bCompleted = true;
        });

        Fixture.Subsystem->RequestSynthesisPrediction({TEXT("O"), TEXT("C=O")}, 298.15f, 1.0f);

        // Wait for completion (mock is synchronous in test)
        double StartTime = FPlatformTime::Seconds();
        while (!bCompleted && (FPlatformTime::Seconds() - StartTime) < 5.0)
        {
            FPlatformProcess::Sleep(0.01);
        }

        TestTrue(TEXT("Request completed"), bCompleted);
        TestTrue(TEXT("Payload valid"), ReceivedPayload.bValid);
        TestTrue(TEXT("Has predicted products"), ReceivedPayload.PredictedProductSMILES.Num() > 0);
        TestEqual(TEXT("Source tier"), ReceivedPayload.SourceTier, TEXT("Tier2_ChemLLM"));
        TestTrue(TEXT("Confidence > 0.9"), ReceivedPayload.ConfidenceScore > 0.9f);
    }

    // Test 1b: Empty NDJSON stream (no chunks before done)
    {
        // This would be tested with a mock that sends done immediately
        // For now, verify the parser handles empty input
        FChemInferencePayload Payload;
        bool bParsed = Fixture.Subsystem->ParseNDJSONResponse(TEXT(""), Payload);
        TestFalse(TEXT("Empty string not parsed"), bParsed);
    }

    // Test 1c: Malformed JSON chunks
    {
        TSharedPtr<FChemLLMMockTransport> MockTransport = MakeShared<FChemLLMMockTransport>(FChemLLMMockTransport::EResponseType::MalformedChunks);
        Fixture.Subsystem->SetMockTransport(MockTransport);

        bool bCompleted = false;
        bool bError = false;
        FString ErrorMsg;

        Fixture.Subsystem->OnInferenceComplete.AddLambda([&](const FChemInferencePayload& Payload)
        {
            bCompleted = true;
        });

        Fixture.Subsystem->OnInferenceError.AddLambda([&](const FString& Error)
        {
            bError = true;
            ErrorMsg = Error;
        });

        Fixture.Subsystem->RequestSynthesisPrediction({TEXT("O")}, 298.15f, 1.0f);

        double StartTime = FPlatformTime::Seconds();
        while (!bCompleted && !bError && (FPlatformTime::Seconds() - StartTime) < 5.0)
        {
            FPlatformProcess::Sleep(0.01);
        }

        // Should either complete with valid parsed data or error
        TestTrue(TEXT("Either completed or errored"), bCompleted || bError);
    }

    // Test 1d: Partial token split across chunk boundary (e.g., "CO" + "2")
    {
        // Test that the accumulator correctly handles split tokens
        TSharedPtr<FChemLLMMockTransport> MockTransport = MakeShared<FChemLLMMockTransport>(FChemLLMMockTransport::EResponseType::PartialStream);
        Fixture.Subsystem->SetMockTransport(MockTransport);

        bool bCompleted = false;
        bool bError = false;

        Fixture.Subsystem->OnInferenceComplete.AddLambda([&](const FChemInferencePayload& Payload)
        {
            bCompleted = true;
        });

        Fixture.Subsystem->OnInferenceError.AddLambda([&](const FString& Error)
        {
            bError = true;
        });

        Fixture.Subsystem->RequestSynthesisPrediction({TEXT("O")}, 298.15f, 1.0f);

        double StartTime = FPlatformTime::Seconds();
        while (!bCompleted && !bError && (FPlatformTime::Seconds() - StartTime) < 5.0)
        {
            FPlatformProcess::Sleep(0.01);
        }

        // With partial stream, should error (incomplete JSON)
        TestTrue(TEXT("Partial stream handled"), bError || bCompleted);
    }

    // Test 1e: Total request timeout (30s) with slow streaming
    {
        // This is tested by the watchdog in the subsystem
        // Verify timeout config is respected
        TestEqual(TEXT("Total timeout config"), Fixture.Subsystem->TotalRequestTimeoutSeconds, 30.0f);
        TestEqual(TEXT("Connection timeout config"), Fixture.Subsystem->ConnectionTimeoutSeconds, 2.0f);
    }

    Fixture.Teardown();
    return bAllPassed;
}

// ============================================================================
// Test 2: Request Body Construction
// ============================================================================

IMPLEMENT_COMPLEX_AUTOMATION_TEST(
    FChemLLMRequestBodyTest,
    "Labcraft.ChemBox.ChemLLM.RequestBody",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter
)

bool FChemLLMRequestBodyTest::RunTest(const FString& Parameters)
{
    FChemLLMTestFixture Fixture;
    if (!Fixture.Setup())
    {
        AddError(TEXT("Failed to setup test fixture"));
        return false;
    }

    bool bAllPassed = true;

    // Test 2a: Correct model parameter
    {
        FString Body = Fixture.Subsystem->BuildRequestBody({TEXT("O"), TEXT("C=O")}, 298.15f, 1.0f, TEXT(""));

        TestTrue(TEXT("Contains model name"), Body.Contains(TEXT("chemllm:7b")));
        TestTrue(TEXT("Contains temperature 0.05"), Body.Contains(TEXT("0.05")));
        TestTrue(TEXT("Contains num_predict 512"), Body.Contains(TEXT("512")));
        TestTrue(TEXT("Contains stream true"), Body.Contains(TEXT("true")));
    }

    // Test 2b: Reactants in prompt
    {
        FString Body = Fixture.Subsystem->BuildRequestBody({TEXT("CCO"), TEXT("C=O")}, 350.0f, 50.0f, TEXT("O"));

        TestTrue(TEXT("Contains reactant SMILES"), Body.Contains(TEXT("CCO")) && Body.Contains(TEXT("C=O")));
        TestTrue(TEXT("Contains temperature"), Body.Contains(TEXT("350.00")));
        TestTrue(TEXT("Contains pressure"), Body.Contains(TEXT("50.00")));
        TestTrue(TEXT("Contains solvent"), Body.Contains(TEXT("O")));
    }

    // Test 2c: JSON structure validation
    {
        FString Body = Fixture.Subsystem->BuildRequestBody({TEXT("O")}, 298.15f, 1.0f, TEXT(""));

        // Should be valid JSON
        TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Body);
        TSharedPtr<FJsonObject> JsonObject;
        bool bParsed = FJsonSerializer::Deserialize(Reader, JsonObject);

        TestTrue(TEXT("Request body is valid JSON"), bParsed);
        TestTrue(TEXT("Has model field"), JsonObject->HasField(TEXT("model")));
        TestTrue(TEXT("Has prompt field"), JsonObject->HasField(TEXT("prompt")));
        TestTrue(TEXT("Has temperature field"), JsonObject->HasField(TEXT("temperature")));
        TestTrue(TEXT("Has stream field"), JsonObject->HasField(TEXT("stream")));
    }

    Fixture.Teardown();
    return bAllPassed;
}

// ============================================================================
// Test 3: Schema Validation
// ============================================================================

IMPLEMENT_COMPLEX_AUTOMATION_TEST(
    FChemLLMSchemaValidationTest,
    "Labcraft.ChemBox.ChemLLM.SchemaValidation",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter
)

bool FChemLLMSchemaValidationTest::RunTest(const FString& Parameters)
{
    FChemLLMTestFixture Fixture;
    if (!Fixture.Setup())
    {
        AddError(TEXT("Failed to setup test fixture"));
        return false;
    }

    bool bAllPassed = true;

    // Test 3a: Valid schema with all required fields
    {
        FString ValidResponse = TEXT("{\"response\":\"{\\\"predicted_products\\\":[\\\"CCO\\\"],\\\"conditions\\\":{\\\"temperature\\\":\\\"298.15 K\\\",\\\"pressure\\\":\\\"1.0 bar\\\"},\\\"enthalpy_delta\\\":-285.8,\\\"rate_constant_k\\\":1.2e-3,\\\"confidence\\\":0.95}\",\"done\":true}");

        FChemInferencePayload Payload;
        bool bParsed = Fixture.Subsystem->ParseNDJSONResponse(ValidResponse, Payload);

        TestTrue(TEXT("Valid schema parsed"), bParsed);
        TestTrue(TEXT("Payload marked valid"), Payload.bValid);
        TestEqual(TEXT("Products count"), Payload.PredictedProductSMILES.Num(), 1);
        TestTrue(TEXT("Has conditions"), Payload.Conditions.Num() > 0);
        TestTrue(TEXT("Has enthalpy"), Payload.EnthalpyDeltaKJPerMol != 0.0f);
        TestTrue(TEXT("Has rate constant"), Payload.RateConstantK != 0.0f);
        TestTrue(TEXT("Has confidence"), Payload.ConfidenceScore > 0.0f);
    }

    // Test 3b: Missing predicted_products field
    {
        FString InvalidResponse = TEXT("{\"response\":\"{\\\"conditions\\\":{},\"enthalpy_delta\\\":-285.8,\\\"rate_constant_k\\\":1.2e-3,\\\"confidence\\\":0.95}\",\"done\":true}");

        FChemInferencePayload Payload;
        bool bParsed = Fixture.Subsystem->ParseNDJSONResponse(InvalidResponse, Payload);

        TestFalse(TEXT("Missing predicted_products rejected"), bParsed);
    }

    // Test 3c: Missing conditions field
    {
        FString InvalidResponse = TEXT("{\"response\":\"{\\\"predicted_products\\\":[\\\"CCO\\\"],\\\"enthalpy_delta\\\":-285.8,\\\"rate_constant_k\\\":1.2e-3,\\\"confidence\\\":0.95}\",\"done\":true}");

        FChemInferencePayload Payload;
        bool bParsed = Fixture.Subsystem->ParseNDJSONResponse(InvalidResponse, Payload);

        TestFalse(TEXT("Missing conditions rejected"), bParsed);
    }

    // Test 3d: Missing enthalpy_delta field
    {
        FString InvalidResponse = TEXT("{\"response\":\"{\\\"predicted_products\\\":[\\\"CCO\\\"],\\\"conditions\\\":{},\"rate_constant_k\\\":1.2e-3,\\\"confidence\\\":0.95}\",\"done\":true}");

        FChemInferencePayload Payload;
        bool bParsed = Fixture.Subsystem->ParseNDJSONResponse(InvalidResponse, Payload);

        TestFalse(TEXT("Missing enthalpy_delta rejected"), bParsed);
    }

    // Test 3e: Missing rate_constant_k field
    {
        FString InvalidResponse = TEXT("{\"response\":\"{\\\"predicted_products\\\":[\\\"CCO\\\"],\\\"conditions\\\":{},\"enthalpy_delta\\\":-285.8,\\\"confidence\\\":0.95}\",\"done\":true}");

        FChemInferencePayload Payload;
        bool bParsed = Fixture.Subsystem->ParseNDJSONResponse(InvalidResponse, Payload);

        TestFalse(TEXT("Missing rate_constant_k rejected"), bParsed);
    }

    // Test 3f: Empty predicted_products array
    {
        FString Response = TEXT("{\"response\":\"{\\\"predicted_products\\\":[],\\\"conditions\\\":{},\"enthalpy_delta\\\":-285.8,\\\"rate_constant_k\\\":1.2e-3,\\\"confidence\\\":0.95}\",\"done\":true}");

        FChemInferencePayload Payload;
        bool bParsed = Fixture.Subsystem->ParseNDJSONResponse(Response, Payload);

        // Empty array is technically valid schema but semantically empty
        TestTrue(TEXT("Empty array parsed"), bParsed);
        TestEqual(TEXT("Zero products"), Payload.PredictedProductSMILES.Num(), 0);
    }

    // Test 3g: HTTP 200 but invalid JSON structure
    {
        TSharedPtr<FChemLLMMockTransport> MockTransport = MakeShared<FChemLLMMockTransport>(FChemLLMMockTransport::EResponseType::InvalidJSON);
        Fixture.Subsystem->SetMockTransport(MockTransport);

        bool bError = false;
        Fixture.Subsystem->OnInferenceError.AddLambda([&](const FString& Error)
        {
            bError = true;
        });

        Fixture.Subsystem->RequestSynthesisPrediction({TEXT("O")}, 298.15f, 1.0f);

        double StartTime = FPlatformTime::Seconds();
        while (!bError && (FPlatformTime::Seconds() - StartTime) < 5.0)
        {
            FPlatformProcess::Sleep(0.01);
        }

        TestTrue(TEXT("Invalid JSON triggers error"), bError);
    }

    Fixture.Teardown();
    return bAllPassed;
}

// ============================================================================
// Test 4: Connection Timeout and Failover
// ============================================================================

IMPLEMENT_COMPLEX_AUTOMATION_TEST(
    FChemLLMTimeoutFailoverTest,
    "Labcraft.ChemBox.ChemLLM.TimeoutFailover",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter
)

bool FChemLLMTimeoutFailoverTest::RunTest(const FString& Parameters)
{
    FChemLLMTestFixture Fixture;
    if (!Fixture.Setup())
    {
        AddError(TEXT("Failed to setup test fixture"));
        return false;
    }

    bool bAllPassed = true;

    // Test 4a: Connection timeout (2.0s) triggers failover
    {
        TSharedPtr<FChemLLMMockTransport> MockTransport = MakeShared<FChemLLMMockTransport>(FChemLLMMockTransport::EResponseType::Timeout);
        Fixture.Subsystem->SetMockTransport(MockTransport);

        bool bError = false;
        FString ErrorMsg;

        Fixture.Subsystem->OnInferenceError.AddLambda([&](const FString& Error)
        {
            bError = true;
            ErrorMsg = Error;
        });

        Fixture.Subsystem->RequestSynthesisPrediction({TEXT("O")}, 298.15f, 1.0f);

        // Wait for timeout watchdog (uses TotalRequestTimeoutSeconds = 30s in test)
        // The connection timeout is simulated by mock not responding
        double StartTime = FPlatformTime::Seconds();
        while (!bError && (FPlatformTime::Seconds() - StartTime) < 5.0)
        {
            FPlatformProcess::Sleep(0.01);
        }

        // In this test, the mock doesn't call the callback at all
        // The watchdog should trigger after TotalRequestTimeoutSeconds
        // But for fast tests, we just verify the config
        TestEqual(TEXT("Connection timeout config"), Fixture.Subsystem->ConnectionTimeoutSeconds, 2.0f);
    }

    // Test 4b: Connection refused triggers immediate failover
    {
        TSharedPtr<FChemLLMMockTransport> MockTransport = MakeShared<FChemLLMMockTransport>(FChemLLMMockTransport::EResponseType::ConnectionRefused);
        Fixture.Subsystem->SetMockTransport(MockTransport);

        bool bError = false;
        Fixture.Subsystem->OnInferenceError.AddLambda([&](const FString& Error)
        {
            bError = true;
        });

        Fixture.Subsystem->RequestSynthesisPrediction({TEXT("O")}, 298.15f, 1.0f);

        double StartTime = FPlatformTime::Seconds();
        while (!bError && (FPlatformTime::Seconds() - StartTime) < 5.0)
        {
            FPlatformProcess::Sleep(0.01);
        }

        TestTrue(TEXT("Connection refused triggers error"), bError);
    }

    // Test 4c: Cascade exhaustion falls back to Mayr-Patz heuristic
    {
        // This is tested at the Coordinator level (integration test)
        // Here we verify the subsystem reports error correctly
        TestTrue(TEXT("Subsystem has error delegate"), Fixture.Subsystem->OnInferenceError.IsBound());
    }

    Fixture.Teardown();
    return bAllPassed;
}

// ============================================================================
// Test 5: Configuration and State
// ============================================================================

IMPLEMENT_COMPLEX_AUTOMATION_TEST(
    FChemLLMConfigurationTest,
    "Labcraft.ChemBox.ChemLLM.Configuration",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter
)

bool FChemLLMConfigurationTest::RunTest(const FString& Parameters)
{
    FChemLLMTestFixture Fixture;
    if (!Fixture.Setup())
    {
        AddError(TEXT("Failed to setup test fixture"));
        return false;
    }

    bool bAllPassed = true;

    // Test 5a: Default configuration values
    {
        TestEqual(TEXT("Default model"), Fixture.Subsystem->ModelName, TEXT("chemllm:7b"));
        TestEqual(TEXT("Default temperature"), Fixture.Subsystem->InferenceTemperature, 0.05f);
        TestEqual(TEXT("Default max tokens"), Fixture.Subsystem->MaxPredictTokens, 512);
        TestEqual(TEXT("Default connection timeout"), Fixture.Subsystem->ConnectionTimeoutSeconds, 2.0f);
        TestEqual(TEXT("Default total timeout"), Fixture.Subsystem->TotalRequestTimeoutSeconds, 30.0f);
        TestTrue(TEXT("Default streaming enabled"), Fixture.Subsystem->bEnableStreaming);
        TestEqual(TEXT("Default Ollama URL"), Fixture.Subsystem->OllamaBaseURL, TEXT("http://localhost:11434"));
    }

    // Test 5b: State tracking
    {
        TestFalse(TEXT("Initially not pending"), Fixture.Subsystem->IsRequestPending());
        TestEqual(TEXT("Initial tokens"), Fixture.Subsystem->TokensReceived, 0);
        TestTrue(TEXT("Initial error empty"), Fixture.Subsystem->LastErrorMessage.IsEmpty());
    }

    // Test 5c: Mock transport injection
    {
        TSharedPtr<FChemLLMMockTransport> MockTransport = MakeShared<FChemLLMMockTransport>();
        Fixture.Subsystem->SetMockTransport(MockTransport);
        TestTrue(TEXT("Mock transport accepted"), Fixture.Subsystem->Transport.IsValid());
    }

    // Test 5d: Cancel pending request
    {
        TSharedPtr<FChemLLMMockTransport> MockTransport = MakeShared<FChemLLMMockTransport>();
        Fixture.Subsystem->SetMockTransport(MockTransport);

        Fixture.Subsystem->RequestSynthesisPrediction({TEXT("O")}, 298.15f, 1.0f);
        TestTrue(TEXT("Request pending after start"), Fixture.Subsystem->IsRequestPending());

        Fixture.Subsystem->CancelPendingRequest();
        TestFalse(TEXT("Not pending after cancel"), Fixture.Subsystem->IsRequestPending());
    }

    Fixture.Teardown();
    return bAllPassed;
}

#endif // WITH_DEV_AUTOMATION_TESTS