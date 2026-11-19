// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#include "OpenWorld/WorldPartitionDistrictManager.h"
#include "OpenWorld/OpenWorldStreamingMath.h"

UWorldPartitionDistrictManager::UWorldPartitionDistrictManager()
    : CurrentHub(EOpenWorldDistrictHub::RoyalSanctuary)
    , CurrentProfile(EOpenWorldStreamingProfile::OnFoot)
{
    ActiveTuning = FOpenWorldStreamingTuning::MakeOnFootTuning();
}

void UWorldPartitionDistrictManager::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    InitializeDistrictStreaming(EOpenWorldDistrictHub::RoyalSanctuary);
}

void UWorldPartitionDistrictManager::Deinitialize()
{
    Super::Deinitialize();
}

void UWorldPartitionDistrictManager::InitializeDistrictStreaming(EOpenWorldDistrictHub InitialHub)
{
    CurrentHub = InitialHub;
    SetStreamingProfile(EOpenWorldStreamingProfile::OnFoot);

    if (OnDistrictChanged.IsBound())
    {
        OnDistrictChanged.Broadcast(CurrentHub);
    }
}

void UWorldPartitionDistrictManager::SetStreamingProfile(EOpenWorldStreamingProfile NewProfile)
{
    CurrentProfile = NewProfile;
    ActiveTuning = FOpenWorldStreamingMath::GetTuningForProfile(NewProfile);
}

uint64 UWorldPartitionDistrictManager::RequestDistrictTransition(EOpenWorldDistrictHub TargetHub)
{
    TArray<FName> DummySourceCells;
    DummySourceCells.Add(FOpenWorldStreamingMath::GetHubDataLayerName(CurrentHub));

    const uint64 GenID = Coordinator.BeginTransaction(TargetHub, DummySourceCells);

    if (OnTransitionReadinessChanged.IsBound())
    {
        OnTransitionReadinessChanged.Broadcast(false);
    }

    return GenID;
}

bool UWorldPartitionDistrictManager::UpdateDestinationReadiness(EOpenWorldReadinessFlag Flag, bool bValue)
{
    const uint64 ActiveGenID = Coordinator.GetCurrentGenerationID();
    const bool bSuccess = Coordinator.UpdateReadiness(ActiveGenID, Flag, bValue);

    const bool bReady = Coordinator.IsDestinationReady(ActiveGenID);
    if (OnTransitionReadinessChanged.IsBound())
    {
        OnTransitionReadinessChanged.Broadcast(bReady);
    }

    return bSuccess;
}

bool UWorldPartitionDistrictManager::CommitCurrentTransition()
{
    const uint64 ActiveGenID = Coordinator.GetCurrentGenerationID();
    if (!Coordinator.IsDestinationReady(ActiveGenID))
    {
        return false;
    }

    const bool bSuccess = Coordinator.CommitTransaction(ActiveGenID);
    if (bSuccess)
    {
        CurrentHub = Coordinator.GetDestinationHub();
        if (OnDistrictChanged.IsBound())
        {
            OnDistrictChanged.Broadcast(CurrentHub);
        }
    }

    return bSuccess;
}

float UWorldPartitionDistrictManager::CalculatePredictiveDistance(float SpeedMetersPerSec) const
{
    return FOpenWorldStreamingMath::CalculateStreamingDistance(ActiveTuning, SpeedMetersPerSec);
}
