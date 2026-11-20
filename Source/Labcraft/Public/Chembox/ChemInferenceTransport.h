// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "ChemInferenceTransport.generated.h"

/**
 * Interface for chemical inference transport (HTTP, mock, etc.)
 * Used by all AI inference tiers for headless testing via dependency injection.
 * This is a UInterface so it can be used in UFUNCTION parameters for Blueprint compatibility.
 */
UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UChemInferenceTransport : public UInterface
{
    GENERATED_BODY()
};

/**
 * IChemInferenceTransport - Pure C++ interface for transport implementations.
 * Implement this interface for real HTTP transport, mock transport, etc.
 * Note: Must be named IChemInferenceTransport (with I prefix) to match UChemInferenceTransport.
 */
class LABCRAFT_API IChemInferenceTransport
{
    GENERATED_BODY()

public:
    /**
     * Send a synchronous HTTP request
     * @param URL - Target URL
     * @param Verb - HTTP verb (GET, POST, etc.)
     * @param Content - Request body
     * @param OnComplete - Callback with response code, body, and success flag
     */
    virtual void SendRequest(const FString& URL, const FString& Verb, const FString& Content,
        TFunction<void(int32, const FString&, bool)> OnComplete) = 0;

    /**
     * Send a streaming HTTP request (for NDJSON responses)
     * @param URL - Target URL
     * @param Verb - HTTP verb
     * @param Content - Request body
     * @param OnChunk - Called for each streaming chunk
     * @param OnComplete - Called when stream completes
     */
    virtual void SendStreamingRequest(const FString& URL, const FString& Verb, const FString& Content,
        TFunction<void(const FString&)> OnChunk, TFunction<void(int32, const FString&, bool)> OnComplete) = 0;

    /**
     * Send a request with custom headers (for Google AI Pro)
     * @param URL - Target URL
     * @param Verb - HTTP verb
     * @param Content - Request body
     * @param Headers - Custom headers
     * @param OnComplete - Callback with response code, body, headers, and success flag
     */
    virtual void SendRequestWithHeaders(const FString& URL, const FString& Verb, const FString& Content,
        const TMap<FString, FString>& Headers,
        TFunction<void(int32, const FString&, const TMap<FString, FString>&, bool)> OnComplete) = 0;

    /** Cancel any in-flight request */
    virtual void Cancel() = 0;
};