// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "OpenWorld/OpenWorldStreamingTypes.h"
#include "OpenWorld/OpenWorldStreamingMath.h"
#include "OpenWorld/OpenWorldTransactionCoordinator.h"
#include "WorldPartitionDistrictManager.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnDistrictChangedSignature, EOpenWorldDistrictHub, NewHub);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTransitionReadinessSignature, bool, bIsReady);

/**
 * World Subsystem managing spatial World Partition district streaming,
 * Data Layer activation, and predictive preloading parameters in UE 5.4.
 */
UCLASS()
class LABCRAFT_API UWorldPartitionDistrictManager : public UWorldSubsystem
{
    GENERATED_BODY()

public:
    UWorldPartitionDistrictManager();

    // USubsystem overrides
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;

    /**
     * Initializes district streaming to a designated hub.
     */
    UFUNCTION(BlueprintCallable, Category = "Open World|Streaming")
    void InitializeDistrictStreaming(EOpenWorldDistrictHub InitialHub);

    /**
     * Switches between on-foot and vehicle streaming profiles.
     */
    UFUNCTION(BlueprintCallable, Category = "Open World|Streaming")
    void SetStreamingProfile(EOpenWorldStreamingProfile NewProfile);

    /**
     * Initiates a transition request to a target metropolitan content hub.
     */
    UFUNCTION(BlueprintCallable, Category = "Open World|Streaming")
    uint64 RequestDistrictTransition(EOpenWorldDistrictHub TargetHub);

    /**
     * Updates an individual readiness condition on the active transition.
     */
    UFUNCTION(BlueprintCallable, Category = "Open World|Streaming")
    bool UpdateDestinationReadiness(EOpenWorldReadinessFlag Flag, bool bValue);

    /**
     * Commits the active transaction once destination readiness clears.
     */
    UFUNCTION(BlueprintCallable, Category = "Open World|Streaming")
    bool CommitCurrentTransition();

    /**
     * Calculates the predictive streaming distance for the given velocity.
     */
    UFUNCTION(BlueprintCallable, Category = "Open World|Streaming")
    float CalculatePredictiveDistance(float SpeedMetersPerSec) const;

    /**
     * Queries the current active district hub.
     */
    UFUNCTION(BlueprintPure, Category = "Open World|Streaming")
    EOpenWorldDistrictHub GetCurrentDistrictHub() const { return CurrentHub; }

    /**
     * Queries the current streaming profile.
     */
    UFUNCTION(BlueprintPure, Category = "Open World|Streaming")
    EOpenWorldStreamingProfile GetCurrentProfile() const { return CurrentProfile; }

    /**
     * Queries the active transaction generation ID.
     */
    UFUNCTION(BlueprintPure, Category = "Open World|Streaming")
    uint64 GetActiveGenerationID() const { return Coordinator.GetCurrentGenerationID(); }

    /**
     * Checks if the active transition is fully ready for commit.
     */
    UFUNCTION(BlueprintPure, Category = "Open World|Streaming")
    bool IsTransitionReady() const { return Coordinator.IsDestinationReady(Coordinator.GetCurrentGenerationID()); }

public:
    UPROPERTY(BlueprintAssignable, Category = "Open World|Events")
    FOnDistrictChangedSignature OnDistrictChanged;

    UPROPERTY(BlueprintAssignable, Category = "Open World|Events")
    FOnTransitionReadinessSignature OnTransitionReadinessChanged;

protected:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Open World|State")
    EOpenWorldDistrictHub CurrentHub;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Open World|State")
    EOpenWorldStreamingProfile CurrentProfile;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Open World|Tuning")
    FOpenWorldStreamingTuning ActiveTuning;

    FOpenWorldTransactionCoordinator Coordinator;
};
