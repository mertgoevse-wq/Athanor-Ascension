// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "OpenWorld/OpenWorldStreamingTypes.h"

/**
 * Pure C++ transaction coordinator for open-world streaming transitions.
 * Enforces monotonic generation fencing and 5-point destination readiness.
 */
class LABCRAFT_API FOpenWorldTransactionCoordinator
{
public:
    FOpenWorldTransactionCoordinator();

    /**
     * Initiates a new streaming transaction, incrementing the GenerationID and retaining source cells.
     */
    uint64 BeginTransaction(EOpenWorldDistrictHub DestinationHub, const TArray<FName>& CurrentCells);

    /**
     * Updates an individual readiness condition. Fails if GenerationID is stale.
     */
    bool UpdateReadiness(uint64 InGenerationID, EOpenWorldReadinessFlag Flag, bool bValue);

    /**
     * Checks if all 5 destination readiness conditions are met for the active transaction.
     */
    bool IsDestinationReady(uint64 InGenerationID) const;

    /**
     * Commits the destination transaction and releases retained source cells.
     */
    bool CommitTransaction(uint64 InGenerationID);

    /**
     * Returns true if the provided GenerationID matches the current active generation.
     */
    bool IsGenerationValid(uint64 InGenerationID) const;

    /**
     * Returns true if source recovery cells are currently retained in memory.
     */
    bool AreSourceCellsRetained() const;

    /**
     * Accessors for state tracking and debugging.
     */
    uint64 GetCurrentGenerationID() const { return CurrentGenerationID; }
    EOpenWorldDistrictHub GetDestinationHub() const { return ActiveDestinationHub; }
    const TArray<FName>& GetRetainedSourceCells() const { return RetainedSourceCells; }
    uint8 GetReadinessMask() const { return ActiveTransaction.ReadinessMask; }

private:
    uint64 CurrentGenerationID;
    EOpenWorldDistrictHub ActiveDestinationHub;
    FOpenWorldTransactionState ActiveTransaction;
    TArray<FName> RetainedSourceCells;
};
