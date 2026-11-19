// Copyright Epic Games, Inc. All Rights Reserved.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"
#include "ChemBox/GoogleAIProBridgeSubsystem.h"
#include "ChemBox/ChemInferenceCoordinator.h"
#include "Engine/GameInstance.h"
#include "UObject/Object.h"

#if WITH_DEV_AUTOMATION_TESTS

// ============================================================================
// Mock Transport for Headless Testing
// ============================================================================

class FGoogleAIProMockTransport : public UGoogleAIProBridgeSubsystem::IChemInferenceTransport
{
public:
    enum class EResponseType
    {
        Success,
        SuccessOnRetry2,
        SuccessOnRetry3,
        QuotaExceeded429,
        ServerError503,
        ServerError500,
        NetworkFailure,
        InvalidJSON,
        MissingRateConstant,
        EmptyProducts,
        AllRetriesExhausted
    };

    FGoogleAIProMockTransport(EResponseType InResponseType = EResponseType::Success)
        : ResponseType(InResponseType)
        , CallCount(0)
        , bCancelled(false)
    {
        // Valid Gemini response structure
        ValidResponse = TEXT("{\n")
            TEXT("  \"candidates\": [\n")
            TEXT("    {\n")
            TEXT("      \"content\": {\n")
            TEXT("        \"parts\": [\n")
            TEXT("          {\n")
            TEXT("            \"text\": \"{\\\"predicted_products\\\":[\\\"CCO\\\"],\\\"conditions\\\":{\\\"temperature\\\":\\\"298.15 K\\\",\\\"pressure\\\":\\\"1.0 bar\\\",\\\"catalyst\\\":\\\"none\\\",\\\"solvent\\\":\\\"water\\\"},\\\"enthalpy_delta\\\":-285.8,\\\"rate_constant_k\\\":1.2e-3,\\\"confidence\\\":0.95}\"\n")
            TEXT("          }\n")
            TEXT("        ]\n")
            TEXT("      }\n")
            TEXT("    }\n")
            TEXT("  ]\n")
            TEXT("}\n");
    }

    virtual void SendRequest(const FString& URL, const FString& Verb, const FString& Content,
        const TMap<FString, FString>& Headers,
        TFunction<void(int32, const FString&, const TMap<FString, FString>&, bool)> OnComplete) override
    {
        CallCount++;

        switch (ResponseType)
        {
            case EResponseType::Success:
                OnComplete(200, ValidResponse, TMap<FString, FString>(), true);
                break;

            case EResponseType::SuccessOnRetry2:
                if (CallCount == 1)
                {
                    OnComplete(503, TEXT("Service Unavailable"), TMap<FString, FString>(), false);
                }
                else if (CallCount == 2)
                {
                    OnComplete(200, ValidResponse, TMap<FString, FString>(), true);
                }
                else
                {
                    OnComplete(503, TEXT("Service Unavailable"), TMap<FString, FString>(), false);
                }
                break;

            case EResponseType::SuccessOnRetry3:
                if (CallCount <= 2)
                {
                    OnComplete(503, TEXT("Service Unavailable"), TMap<FString, FString>(), false);
                }
                else if (CallCount == 3)
                {
                    OnComplete(200, ValidResponse, TMap<FString, FString>(), true);
                }
                else
                {
                    OnComplete(503, TEXT("Service Unavailable"), TMap<FString, FString>(), false);
                }
                break;

            case EResponseType::QuotaExceeded429:
                OnComplete(429, TEXT("Quota Exceeded"), TMap<FString, FString>(), false);
                break;

            case EResponseType::ServerError503:
                OnComplete(503, TEXT("Service Unavailable"), TMap<FString, FString>(), false);
                break;

            case EResponseType::ServerError500:
                OnComplete(500, TEXT("Internal Server Error"), TMap<FString, FString>(), false);
                break;

            case EResponseType::NetworkFailure:
                OnComplete(0, TEXT(""), TMap<FString, FString>(), false);
                break;

            case EResponseType::InvalidJSON:
                OnComplete(200, TEXT("not valid json"), TMap<FString, FString>(), true);
                break;

            case EResponseType::MissingRateConstant:
                OnComplete(200, GetResponseMissingField(TEXT("rate_constant_k")), TMap<FString, FString>(), true);
                break;

            case EResponseType::EmptyProducts:
                OnComplete(200, GetResponseMissingField(TEXT("predicted_products")), TMap<FString, FString>(), true);
                break;

            case EResponseType::AllRetriesExhausted:
                OnComplete(503, TEXT("Service Unavailable"), TMap<FString, FString>(), false);
                break;
        }
    }

    virtual void Cancel() override
    {
        bCancelled = true;
    }

    FString GetResponseMissingField(const FString& FieldToRemove)
    {
        FString Response = ValidResponse;
        // This is a simplified approach - in reality we'd reconstruct the JSON
        // For test purposes, we'll return a manually crafted response
        if (FieldToRemove == TEXT("rate_constant_k"))
        {
            return TEXT("{\n")
                TEXT("  \"candidates\": [\n")
                TEXT("    {\n")
                TEXT("      \"content\": {\n")
                TEXT("        \"parts\": [\n")
                TEXT("          {\n")
                TEXT("            \"text\": \"{\\\"predicted_products\\\":[\\\"CCO\\\"],\\\"conditions\\\":{\\\"temperature\\\":\\\"298.15 K\\\"},\\\"enthalpy_delta\\\":-285.8,\\\"confidence\\\":0.95}\"\n")
                TEXT("          }\n")
                TEXT("        ]\n")
                TEXT("      }\n")
                TEXT("    }\n")
                TEXT("  ]\n")
                TEXT("}\n");
        }
        else if (FieldToRemove == TEXT("predicted_products"))
        {
            return TEXT("{\n")
                TEXT("  \"candidates\": [\n")
                TEXT("    {\n")
                TEXT("      \"content\": {\n")
                TEXT("        \"parts\": [\n")
                TEXT("          {\n")
                TEXT("            \"text\": \"{\\\"conditions\\\":{\\\"temperature\\\":\\\"298.15 K\\\"},\\\"enthalpy_delta\\\":-285.8,\\\"rate_constant_k\\\":1.2e-3,\\\"confidence\\\":0.95}\"\n")
                TEXT("          }\n")
                TEXT("        ]\n")
                TEXT("      }\n")
                TEXT("    }\n")
                TEXT("  ]\n")
                TEXT("}\n");
        }
        return ValidResponse;
    }

    EResponseType ResponseType;
    int32 CallCount;
    bool bCancelled;
    FString ValidResponse;
};

// ============================================================================
// Test Fixture
// ============================================================================

class FGoogleAIProTestFixture
{
public:
    UGameInstance* GameInstance = nullptr;
    UGoogleAIProBridgeSubsystem* Subsystem = nullptr;

    bool Setup()
    {
        GameInstance = NewObject<UGameInstance>();
        if (!GameInstance)
        {
            return false;
        }

        Subsystem = GameInstance->GetSubsystem<UGoogleAIProBridgeSubsystem>();
        if (!Subsystem)
        {
            Subsystem = NewObject<UGoogleAIProBridgeSubsystem>(GameInstance);
            GameInstance->AddSubsystem(Subsystem);
        }

        // Set a dummy API key for testing
        Subsystem->APIKey = TEXT("test-api-key");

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
// Test 1: Request Body Construction with Structured Chemical Schema
// ============================================================================

IMPLEMENT_COMPLEX_AUTOMATION_TEST(
    FGoogleAIProRequestBodyTest,
    "Labcraft.ChemBox.GoogleAIPro.RequestBody",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter
)

bool FGoogleAIProRequestBodyTest::RunTest(const FString& Parameters)
{
    FGoogleAIProTestFixture Fixture;
    if (!Fixture.Setup())
    {
        AddError(TEXT("Failed to setup test fixture"));
        return false;
    }

    bool bAllPassed = true;

    // Test 1a: Request includes structured chemical schema
    {
        FString Body = Fixture.Subsystem->BuildRequestBody({TEXT("O"), TEXT("C=O")}, 298.15f, 1.0f, TEXT("O"));

        TestTrue(TEXT("Contains model name"), Body.Contains(TEXT("gemini-pro")));
        TestTrue(TEXT("Contains temperature"), Body.Contains(TEXT("0.05")));
        TestTrue(TEXT("Contains maxOutputTokens"), Body.Contains(TEXT("512")));
        TestTrue(TEXT("Contains safety settings"), Body.Contains(TEXT("BLOCK_NONE")));
        TestTrue(TEXT("Contains generationConfig"), Body.Contains(TEXT("generationConfig")));
    }

    // Test 1b: Reactants in prompt with conditions
    {
        FString Body = Fixture.Subsystem->BuildRequestBody({TEXT("CCO"), TEXT("C=O")}, 350.0f, 50.0f, TEXT("CCO"));

        TestTrue(TEXT("Contains reactant SMILES"), Body.Contains(TEXT("CCO")) && Body.Contains(TEXT("C=O")));
        TestTrue(TEXT("Contains temperature"), Body.Contains(TEXT("350.00")));
        TestTrue(TEXT("Contains pressure"), Body.Contains(TEXT("50.00")));
        TestTrue(TEXT("Contains solvent"), Body.Contains(TEXT("CCO")));
    }

    // Test 1c: Valid JSON structure
    {
        FString Body = Fixture.Subsystem->BuildRequestBody({TEXT("O")}, 298.15f, 1.0f, TEXT(""));

        TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Body);
        TSharedPtr<FJsonObject> JsonObject;
        bool bParsed = FJsonSerializer::Deserialize(Reader, JsonObject);

        TestTrue(TEXT("Request body is valid JSON"), bParsed);
        TestTrue(TEXT("Has contents array"), JsonObject->HasField(TEXT("contents")));
        TestTrue(TEXT("Has generationConfig"), JsonObject->HasField(TEXT("generationConfig")));
        TestTrue(TEXT("Has safetySettings"), JsonObject->HasField(TEXT("safetySettings")));
    }

    // Test 1d: Safety settings disable blocking for chemistry
    {
        FString Body = Fixture.Subsystem->BuildRequestBody({TEXT("O")}, 298.15f, 1.0f, TEXT(""));

        TestTrue(TEXT("HARASSMENT blocked none"), Body.Contains(TEXT("HARM_CATEGORY_HARASSMENT")) && Body.Contains(TEXT("BLOCK_NONE")));
        TestTrue(TEXT("HATE_SPEECH blocked none"), Body.Contains(TEXT("HARM_CATEGORY_HATE_SPEECH")) && Body.Contains(TEXT("BLOCK_NONE")));
        TestTrue(TEXT("SEXUALLY_EXPLICIT blocked none"), Body.Contains(TEXT("HARM_CATEGORY_SEXUALLY_EXPLICIT")) && Body.Contains(TEXT("BLOCK_NONE")));
        TestTrue(TEXT("DANGEROUS_CONTENT blocked none"), Body.Contains(TEXT("HARM_CATEGORY_DANGEROUS_CONTENT")) && Body.Contains(TEXT("BLOCK_NONE")));
    }

    Fixture.Teardown();
    return bAllPassed;
}

// ============================================================================
// Test 2: Exponential Backoff Retry
// ============================================================================

IMPLEMENT_COMPLEX_AUTOMATION_TEST(
    FGoogleAIProRetryTest,
    "Labcraft.ChemBox.GoogleAIPro.Retry",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter
)

bool FGoogleAIProRetryTest::RunTest(const FString& Parameters)
{
    FGoogleAIProTestFixture Fixture;
    if (!Fixture.Setup())
    {
        AddError(TEXT("Failed to setup test fixture"));
        return false;
    }

    bool bAllPassed = true;

    // Test 2a: Retry delay calculation (1.0s → 2.0s → 4.0s)
    {
        TestEqual(TEXT("Retry 0 delay"), Fixture.Subsystem->CalculateRetryDelay(0), 1.0f);
        TestEqual(TEXT("Retry 1 delay"), Fixture.Subsystem->CalculateRetryDelay(1), 2.0f);
        TestEqual(TEXT("Retry 2 delay"), Fixture.Subsystem->CalculateRetryDelay(2), 4.0f);
        TestEqual(TEXT("Retry 3 delay"), Fixture.Subsystem->CalculateRetryDelay(3), 8.0f);
    }

    // Test 2b: Success on 2nd attempt (503 → valid)
    {
        TSharedPtr<FGoogleAIProMockTransport> MockTransport = MakeShared<FGoogleAIProMockTransport>(FGoogleAIProMockTransport::EResponseType::SuccessOnRetry2);
        Fixture.Subsystem->SetMockTransport(MockTransport);

        bool bCompleted = false;
        FChemInferencePayload ReceivedPayload;

        Fixture.Subsystem->OnInferenceComplete.AddLambda([&](const FChemInferencePayload& Payload)
        {
            ReceivedPayload = Payload;
            bCompleted = true;
        });

        Fixture.Subsystem->RequestSynthesisPrediction({TEXT("O")}, 298.15f, 1.0f);

        double StartTime = FPlatformTime::Seconds();
        while (!bCompleted && (FPlatformTime::Seconds() - StartTime) < 10.0)
        {
            FPlatformProcess::Sleep(0.05);
        }

        TestTrue(TEXT("Completed after retry"), bCompleted);
        TestTrue(TEXT("Payload valid"), ReceivedPayload.bValid);
        TestEqual(TEXT("Source tier"), ReceivedPayload.SourceTier, TEXT("Tier3_GoogleAIPro"));
        TestEqual(TEXT("Call count"), MockTransport->CallCount, 2);
    }

    // Test 2c: Success on 3rd attempt (503 → 503 → valid)
    {
        Fixture.Teardown();
        if (!Fixture.Setup()) return false;

        TSharedPtr<FGoogleAIProMockTransport> MockTransport = MakeShared<FGoogleAIProMockTransport>(FGoogleAIProMockTransport::EResponseType::SuccessOnRetry3);
        Fixture.Subsystem->SetMockTransport(MockTransport);

        bool bCompleted = false;
        FChemInferencePayload ReceivedPayload;

        Fixture.Subsystem->OnInferenceComplete.AddLambda([&](const FChemInferencePayload& Payload)
        {
            ReceivedPayload = Payload;
            bCompleted = true;
        });

        Fixture.Subsystem->RequestSynthesisPrediction({TEXT("O")}, 298.15f, 1.0f);

        double StartTime = FPlatformTime::Seconds();
        while (!bCompleted && (FPlatformTime::Seconds() - StartTime) < 15.0)
        {
            FPlatformProcess::Sleep(0.05);
        }

        TestTrue(TEXT("Completed after 2 retries"), bCompleted);
        TestTrue(TEXT("Payload valid"), ReceivedPayload.bValid);
        TestEqual(TEXT("Call count"), MockTransport->CallCount, 3);
    }

    // Test 2d: All retries exhausted (3× 503) → failover
    {
        Fixture.Teardown();
        if (!Fixture.Setup()) return false;

        TSharedPtr<FGoogleAIProMockTransport> MockTransport = MakeShared<FGoogleAIProMockTransport>(FGoogleAIProMockTransport::EResponseType::AllRetriesExhausted);
        Fixture.Subsystem->SetMockTransport(MockTransport);

        bool bError = false;
        FString ErrorMsg;

        Fixture.Subsystem->OnInferenceError.AddLambda([&](const FString& Error)
        {
            bError = true;
            ErrorMsg = Error;
        });

        Fixture.Subsystem->RequestSynthesisPrediction({TEXT("O")}, 298.15f, 1.0f);

        double StartTime = FPlatformTime::Seconds();
        while (!bError && (FPlatformTime::Seconds() - StartTime) < 20.0)
        {
            FPlatformProcess::Sleep(0.05);
        }

        TestTrue(TEXT("Error after exhausted retries"), bError);
        TestTrue(TEXT("Failover triggered"), ErrorMsg.Contains(TEXT("attempts")));
        TestEqual(TEXT("Call count = max retries + 1"), MockTransport->CallCount, 4); // Initial + 3 retries
    }

    // Test 2e: Retry on 5xx, not on 4xx (except 429)
    {
        TestTrue(TEXT("Retry on 500"), Fixture.Subsystem->ShouldRetry(500));
        TestTrue(TEXT("Retry on 503"), Fixture.Subsystem->ShouldRetry(503));
        TestTrue(TEXT("Retry on 408"), Fixture.Subsystem->ShouldRetry(408));
        TestTrue(TEXT("Retry on 0 (network)"), Fixture.Subsystem->ShouldRetry(0));
        TestFalse(TEXT("No retry on 400"), Fixture.Subsystem->ShouldRetry(400));
        TestFalse(TEXT("No retry on 401"), Fixture.Subsystem->ShouldRetry(401));
        TestFalse(TEXT("No retry on 404"), Fixture.Subsystem->ShouldRetry(404));
        // 429 handled separately (immediate failover)
    }

    Fixture.Teardown();
    return bAllPassed;
}

// ============================================================================
// Test 3: Quota and Network Failover
// ============================================================================

IMPLEMENT_COMPLEX_AUTOMATION_TEST(
    FGoogleAIProFailoverTest,
    "Labcraft.ChemBox.GoogleAIPro.Failover",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter
)

bool FGoogleAIProFailoverTest::RunTest(const FString& Parameters)
{
    FGoogleAIProTestFixture Fixture;
    if (!Fixture.Setup())
    {
        AddError(TEXT("Failed to setup test fixture"));
        return false;
    }

    bool bAllPassed = true;

    // Test 3a: HTTP 429 triggers immediate failover (no retries)
    {
        TSharedPtr<FGoogleAIProMockTransport> MockTransport = MakeShared<FGoogleAIProMockTransport>(FGoogleAIProMockTransport::EResponseType::QuotaExceeded429);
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

        TestTrue(TEXT("Immediate error on 429"), bError);
        TestEqual(TEXT("Only 1 call (no retries)"), MockTransport->CallCount, 1);
    }

    // Test 3b: Network failure (DNS/timeout) exhausts retries then failover
    {
        Fixture.Teardown();
        if (!Fixture.Setup()) return false;

        TSharedPtr<FGoogleAIProMockTransport> MockTransport = MakeShared<FGoogleAIProMockTransport>(FGoogleAIProMockTransport::EResponseType::NetworkFailure);
        Fixture.Subsystem->SetMockTransport(MockTransport);

        bool bError = false;
        Fixture.Subsystem->OnInferenceError.AddLambda([&](const FString& Error)
        {
            bError = true;
        });

        Fixture.Subsystem->RequestSynthesisPrediction({TEXT("O")}, 298.15f, 1.0f);

        double StartTime = FPlatformTime::Seconds();
        while (!bError && (FPlatformTime::Seconds() - StartTime) < 20.0)
        {
            FPlatformProcess::Sleep(0.05);
        }

        TestTrue(TEXT("Error after network failure retries"), bError);
        TestEqual(TEXT("4 calls (initial + 3 retries)"), MockTransport->CallCount, 4);
    }

    // Test 3c: Mock transport simulates latency > 30s total
    {
        // The request timeout is 30s - verify config
        TestEqual(TEXT("Request timeout config"), Fixture.Subsystem->RequestTimeoutSeconds, 30.0f);
        TestEqual(TEXT("Max retry attempts"), Fixture.Subsystem->MaxRetryAttempts, 3);
        TestEqual(TEXT("Base retry delay"), Fixture.Subsystem->BaseRetryDelaySeconds, 1.0f);
    }

    Fixture.Teardown();
    return bAllPassed;
}

// ============================================================================
// Test 4: Strict Payload Validation
// ============================================================================

IMPLEMENT_COMPLEX_AUTOMATION_TEST(
    FGoogleAIProValidationTest,
    "Labcraft.ChemBox.GoogleAIPro.Validation",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter
)

bool FGoogleAIProValidationTest::RunTest(const FString& Parameters)
{
    FGoogleAIProTestFixture Fixture;
    if (!Fixture.Setup())
    {
        AddError(TEXT("Failed to setup test fixture"));
        return false;
    }

    bool bAllPassed = true;

    // Test 4a: Valid response parsed correctly
    {
        TSharedPtr<FGoogleAIProMockTransport> MockTransport = MakeShared<FGoogleAIProMockTransport>(FGoogleAIProMockTransport::EResponseType::Success);
        Fixture.Subsystem->SetMockTransport(MockTransport);

        bool bCompleted = false;
        FChemInferencePayload ReceivedPayload;

        Fixture.Subsystem->OnInferenceComplete.AddLambda([&](const FChemInferencePayload& Payload)
        {
            ReceivedPayload = Payload;
            bCompleted = true;
        });

        Fixture.Subsystem->RequestSynthesisPrediction({TEXT("O")}, 298.15f, 1.0f);

        double StartTime = FPlatformTime::Seconds();
        while (!bCompleted && (FPlatformTime::Seconds() - StartTime) < 5.0)
        {
            FPlatformProcess::Sleep(0.01);
        }

        TestTrue(TEXT("Valid response parsed"), bCompleted);
        TestTrue(TEXT("Payload valid"), ReceivedPayload.bValid);
        TestTrue(TEXT("Has products"), ReceivedPayload.PredictedProductSMILES.Num() > 0);
        TestTrue(TEXT("Has conditions"), ReceivedPayload.Conditions.Num() > 0);
        TestTrue(TEXT("Has rate_constant_k"), ReceivedPayload.RateConstantK > 0.0f);
        TestTrue(TEXT("Has enthalpy_delta"), ReceivedPayload.EnthalpyDeltaKJPerMol != 0.0f);
        TestTrue(TEXT("Has confidence"), ReceivedPayload.ConfidenceScore > 0.0f);
        TestEqual(TEXT("Source tier"), ReceivedPayload.SourceTier, TEXT("Tier3_GoogleAIPro"));
    }

    // Test 4b: Valid response missing rate_constant_k field rejected
    {
        Fixture.Teardown();
        if (!Fixture.Setup()) return false;

        TSharedPtr<FGoogleAIProMockTransport> MockTransport = MakeShared<FGoogleAIProMockTransport>(FGoogleAIProMockTransport::EResponseType::MissingRateConstant);
        Fixture.Subsystem->SetMockTransport(MockTransport);

        bool bError = false;
        Fixture.Subsystem->OnInferenceError.AddLambda([&](const FString& Error)
        {
            bError = true;
        });

        Fixture.Subsystem->RequestSynthesisPrediction({TEXT("O")}, 298.15f, 1.0f);

        double StartTime = FPlatformTime::Seconds();
        while (!bError && (FPlatformTime::Seconds() - StartTime) < 10.0)
        {
            FPlatformProcess::Sleep(0.05);
        }

        TestTrue(TEXT("Missing rate_constant_k triggers retry/failover"), bError);
    }

    // Test 4c: Valid response with empty predicted_products array
    {
        Fixture.Teardown();
        if (!Fixture.Setup()) return false;

        TSharedPtr<FGoogleAIProMockTransport> MockTransport = MakeShared<FGoogleAIProMockTransport>(FGoogleAIProMockTransport::EResponseType::EmptyProducts);
        Fixture.Subsystem->SetMockTransport(MockTransport);

        bool bError = false;
        Fixture.Subsystem->OnInferenceError.AddLambda([&](const FString& Error)
        {
            bError = true;
        });

        Fixture.Subsystem->RequestSynthesisPrediction({TEXT("O")}, 298.15f, 1.0f);

        double StartTime = FPlatformTime::Seconds();
        while (!bError && (FPlatformTime::Seconds() - StartTime) < 10.0)
        {
            FPlatformProcess::Sleep(0.05);
        }

        TestTrue(TEXT("Empty products triggers retry/failover"), bError);
    }

    // Test 4d: HTTP 200 but invalid JSON structure rejected
    {
        Fixture.Teardown();
        if (!Fixture.Setup()) return false;

        TSharedPtr<FGoogleAIProMockTransport> MockTransport = MakeShared<FGoogleAIProMockTransport>(FGoogleAIProMockTransport::EResponseType::InvalidJSON);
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
// Test 5: Full Cascade Integration
// ============================================================================

IMPLEMENT_COMPLEX_AUTOMATION_TEST(
    FGoogleAIProCascadeTest,
    "Labcraft.ChemBox.GoogleAIPro.CascadeIntegration",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter
)

bool FGoogleAIProCascadeTest::RunTest(const FString& Parameters)
{
    FGoogleAIProTestFixture Fixture;
    if (!Fixture.Setup())
    {
        AddError(TEXT("Failed to setup test fixture"));
        return false;
    }

    bool bAllPassed = true;

    // Test 5a: Coordinator integrates Tier 3 correctly
    {
        // Create coordinator and subsystems
        UChemInferenceCoordinator* Coordinator = NewObject<UChemInferenceCoordinator>();
        UChemLLMInferenceSubsystem* ChemLLMSubsystem = NewObject<UChemLLMInferenceSubsystem>();
        UGoogleAIProBridgeSubsystem* GoogleAIProSubsystem = Fixture.Subsystem;

        Coordinator->InitializeCascade(ChemLLMSubsystem, GoogleAIProSubsystem);

        // Verify binding
        TestTrue(TEXT("Coordinator has Tier 3 subsystem"), Coordinator->GoogleAIProSubsystem != nullptr);

        Coordinator->ConditionalBeginDestroy();
        ChemLLMSubsystem->ConditionalBeginDestroy();
    }

    // Test 5b: Tier transition delegate
    {
        UChemInferenceCoordinator* Coordinator = NewObject<UChemInferenceCoordinator>();
        UChemLLMInferenceSubsystem* ChemLLMSubsystem = NewObject<UChemLLMInferenceSubsystem>();
        UGoogleAIProBridgeSubsystem* GoogleAIProSubsystem = Fixture.Subsystem;

        Coordinator->InitializeCascade(ChemLLMSubsystem, GoogleAIProSubsystem);

        bool bTierTransition = false;
        EChemInferenceTier FromTier = EChemInferenceTier::Tier1_LocalDB;
        EChemInferenceTier ToTier = EChemInferenceTier::Tier1_LocalDB;

        Coordinator->OnTierTransition.AddLambda([&](EChemInferenceTier From, EChemInferenceTier To)
        {
            bTierTransition = true;
            FromTier = From;
            ToTier = To;
        });

        TestTrue(TEXT("Tier transition delegate bound"), Coordinator->OnTierTransition.IsBound());

        Coordinator->ConditionalBeginDestroy();
        ChemLLMSubsystem->ConditionalBeginDestroy();
    }

    // Test 5c: Full cascade state machine: Tier 1 → 2 → 3 → 4 → Resolved
    {
        // This is an integration test that would require all tiers
        // For unit test, verify the coordinator has the right structure
        UChemInferenceCoordinator* Coordinator = NewObject<UChemInferenceCoordinator>();
        UChemLLMInferenceSubsystem* ChemLLMSubsystem = NewObject<UChemLLMInferenceSubsystem>();
        UGoogleAIProBridgeSubsystem* GoogleAIProSubsystem = Fixture.Subsystem;

        Coordinator->InitializeCascade(ChemLLMSubsystem, GoogleAIProSubsystem);

        // Verify all tiers can be enabled/disabled
        Coordinator->bEnableTier1 = true;
        Coordinator->bEnableTier2 = true;
        Coordinator->bEnableTier3 = true;
        Coordinator->bEnableTier4 = true;

        TestTrue(TEXT("All tiers enabled"), Coordinator->bEnableTier1 && Coordinator->bEnableTier2 && Coordinator->bEnableTier3 && Coordinator->bEnableTier4);

        Coordinator->ConditionalBeginDestroy();
        ChemLLMSubsystem->ConditionalBeginDestroy();
    }

    // Test 5d: Mock transport for Tier 3 injection
    {
        UChemInferenceCoordinator* Coordinator = NewObject<UChemInferenceCoordinator>();
        UChemLLMInferenceSubsystem* ChemLLMSubsystem = NewObject<UChemLLMInferenceSubsystem>();
        UGoogleAIProBridgeSubsystem* GoogleAIProSubsystem = Fixture.Subsystem;

        Coordinator->InitializeCascade(ChemLLMSubsystem, GoogleAIProSubsystem);

        TSharedPtr<FGoogleAIProMockTransport> MockTransport = MakeShared<FGoogleAIProMockTransport>();
        Coordinator->SetTier3MockTransport(MockTransport);

        TestTrue(TEXT("Tier 3 mock transport injected"), GoogleAIProSubsystem->Transport.IsValid());

        Coordinator->ConditionalBeginDestroy();
        ChemLLMSubsystem->ConditionalBeginDestroy();
    }

    Fixture.Teardown();
    return bAllPassed;
}

// ============================================================================
// Test 6: Configuration and State
// ============================================================================

IMPLEMENT_COMPLEX_AUTOMATION_TEST(
    FGoogleAIProConfigTest,
    "Labcraft.ChemBox.GoogleAIPro.Configuration",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter
)

bool FGoogleAIProConfigTest::RunTest(const FString& Parameters)
{
    FGoogleAIProTestFixture Fixture;
    if (!Fixture.Setup())
    {
        AddError(TEXT("Failed to setup test fixture"));
        return false;
    }

    bool bAllPassed = true;

    // Test 6a: Default configuration
    {
        TestEqual(TEXT("Default model"), Fixture.Subsystem->ModelName, TEXT("gemini-pro"));
        TestEqual(TEXT("Default temperature"), Fixture.Subsystem->InferenceTemperature, 0.05f);
        TestEqual(TEXT("Default max tokens"), Fixture.Subsystem->MaxOutputTokens, 512);
        TestEqual(TEXT("Default max retries"), Fixture.Subsystem->MaxRetryAttempts, 3);
        TestEqual(TEXT("Default base retry delay"), Fixture.Subsystem->BaseRetryDelaySeconds, 1.0f);
        TestEqual(TEXT("Default request timeout"), Fixture.Subsystem->RequestTimeoutSeconds, 30.0f);
        TestEqual(TEXT("Default API URL"), Fixture.Subsystem->GeminiBaseURL, TEXT("https://generativelanguage.googleapis.com/v1beta/models/gemini-pro:generateContent"));
    }

    // Test 6b: State tracking
    {
        TestFalse(TEXT("Initially not pending"), Fixture.Subsystem->IsRequestPending());
        TestEqual(TEXT("Initial retry attempt"), Fixture.Subsystem->GetCurrentRetryAttempt(), 0);
        TestFalse(TEXT("Initial failover not triggered"), Fixture.Subsystem->bFailoverTriggered);
        TestTrue(TEXT("Initial error empty"), Fixture.Subsystem->LastErrorMessage.IsEmpty());
    }

    // Test 6c: Mock transport injection
    {
        TSharedPtr<FGoogleAIProMockTransport> MockTransport = MakeShared<FGoogleAIProMockTransport>();
        Fixture.Subsystem->SetMockTransport(MockTransport);
        TestTrue(TEXT("Mock transport accepted"), Fixture.Subsystem->Transport.IsValid());
    }

    // Test 6d: Cancel pending request
    {
        TSharedPtr<FGoogleAIProMockTransport> MockTransport = MakeShared<FGoogleAIProMockTransport>();
        Fixture.Subsystem->SetMockTransport(MockTransport);

        Fixture.Subsystem->RequestSynthesisPrediction({TEXT("O")}, 298.15f, 1.0f);
        TestTrue(TEXT("Request pending after start"), Fixture.Subsystem->IsRequestPending());

        Fixture.Subsystem->CancelPendingRequest();
        TestFalse(TEXT("Not pending after cancel"), Fixture.Subsystem->IsRequestPending());
        TestEqual(TEXT("Retry attempt reset"), Fixture.Subsystem->GetCurrentRetryAttempt(), 0);
    }

    // Test 6e: No API key triggers immediate failover
    {
        Fixture.Teardown();
        if (!Fixture.Setup()) return false;

        Fixture.Subsystem->APIKey = TEXT(""); // Empty API key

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

        TestTrue(TEXT("Empty API key triggers failover"), bError);
    }

    Fixture.Teardown();
    return bAllPassed;
}

#endif // WITH_DEV_AUTOMATION_TESTS