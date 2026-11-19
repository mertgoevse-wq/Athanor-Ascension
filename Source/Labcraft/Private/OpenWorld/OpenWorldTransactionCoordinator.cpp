// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#include "OpenWorld/OpenWorldTransactionCoordinator.h"

FOpenWorldTransactionCoordinator::FOpenWorldTransactionCoordinator()
    : CurrentGenerationID(0)
    , ActiveDestinationHub(EOpenWorldDistrictHub::RoyalSanctuary)
{
}

uint64 FOpenWorldTransactionCoordinator::BeginTransaction(
    EOpenWorldDistrictHub DestinationHub,
    const TArray<FName>& CurrentCells)
{
    CurrentGenerationID++;

    ActiveDestinationHub = DestinationHub;
    ActiveTransaction.GenerationID = CurrentGenerationID;
    ActiveTransaction.ReadinessMask = static_cast<uint8>(EOpenWorldReadinessFlag::None);
    ActiveTransaction.bIsCommitted = false;

    RetainedSourceCells = CurrentCells;

    return CurrentGenerationID;
}

bool FOpenWorldTransactionCoordinator::UpdateReadiness(
    uint64 InGenerationID,
    EOpenWorldReadinessFlag Flag,
    bool bValue)
{
    if (!IsGenerationValid(InGenerationID))
    {
        return false;
    }

    const uint8 FlagMask = static_cast<uint8>(Flag);
    if (bValue)
    {
        ActiveTransaction.ReadinessMask |= FlagMask;
    }
    else
    {
        ActiveTransaction.ReadinessMask &= ~FlagMask;
    }

    return true;
}

bool FOpenWorldTransactionCoordinator::IsDestinationReady(uint64 InGenerationID) const
{
    if (!IsGenerationValid(InGenerationID))
    {
        return false;
    }

    const uint8 TargetMask = static_cast<uint8>(EOpenWorldReadinessFlag::AllReady);
    return (ActiveTransaction.ReadinessMask & TargetMask) == TargetMask;
}

bool FOpenWorldTransactionCoordinator::CommitTransaction(uint64 InGenerationID)
{
    if (!IsGenerationValid(InGenerationID))
    {
        return false;
    }

    if (!IsDestinationReady(InGenerationID))
    {
        return false;
    }

    ActiveTransaction.bIsCommitted = true;
    RetainedSourceCells.Empty();

    return true;
}

bool FOpenWorldTransactionCoordinator::IsGenerationValid(uint64 InGenerationID) const
{
    return InGenerationID != 0 && InGenerationID == CurrentGenerationID;
}

bool FOpenWorldTransactionCoordinator::AreSourceCellsRetained() const
{
    return RetainedSourceCells.Num() > 0 && !ActiveTransaction.bIsCommitted;
}
