// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "OpenWorld/OpenWorldStreamingTypes.h"
#include "OpenWorld/OpenWorldStreamingMath.h"
#include "OpenWorld/OpenWorldTransactionCoordinator.h"
#include "OpenWorld/WorldPartitionDistrictManager.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * Story 005-1 Test 1: On-foot predictive streaming distance calculation.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FOpenWorldFootStreamingDistanceTest,
    "Labcraft.OpenWorld.Streaming.FootStreamingDistance",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FOpenWorldFootStreamingDistanceTest::RunTest(const FString& Parameters)
{
    FOpenWorldStreamingTuning FootTuning = FOpenWorldStreamingTuning::MakeOnFootTuning();

    // v = 0.0 m/s -> Base distance 300m
    float D0 = FOpenWorldStreamingMath::CalculateStreamingDistance(FootTuning, 0.0f);
    TestNearlyEqual(TEXT("Zero velocity yields base distance (300m)"), D0, 300.0f, 0.01f);

    // v = 50.0 m/s -> 300 + 50 * 4 = 500m
    float D50 = FOpenWorldStreamingMath::CalculateStreamingDistance(FootTuning, 50.0f);
    TestNearlyEqual(TEXT("50 m/s velocity yields 500m"), D50, 500.0f, 0.01f);

    // v = 100.0 m/s -> 300 + 100 * 4 = 700m, clamped to MaxDistance 600m
    float D100 = FOpenWorldStreamingMath::CalculateStreamingDistance(FootTuning, 100.0f);
    TestNearlyEqual(TEXT("100 m/s velocity clamps to max distance (600m)"), D100, 600.0f, 0.01f);

    return true;
}

/**
 * Story 005-1 Test 2: Vehicle sector cone predictive streaming distance and shape.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FOpenWorldVehicleSectorStreamingTest,
    "Labcraft.OpenWorld.Streaming.VehicleSectorStreaming",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FOpenWorldVehicleSectorStreamingTest::RunTest(const FString& Parameters)
{
    FOpenWorldStreamingTuning VehicleTuning = FOpenWorldStreamingTuning::MakeVehicleTuning();

    // v = 100.0 m/s -> 600 + 100 * 8 = 1400m
    float D100 = FOpenWorldStreamingMath::CalculateStreamingDistance(VehicleTuning, 100.0f);
    TestNearlyEqual(TEXT("100 m/s vehicle velocity yields 1400m"), D100, 1400.0f, 0.01f);

    TestEqual(TEXT("Vehicle tuning uses 90 degree sector cone"), VehicleTuning.SectorAngleDegrees, 90.0f);

    // Spatial sector test: forward vector (1, 0, 0), source at origin
    FVector SourceLoc = FVector::ZeroVector;
    FVector ForwardDir = FVector(1.0f, 0.0f, 0.0f);

    // Target straight ahead within range (500m) -> inside sector
    FVector InsideTarget(500.0f, 0.0f, 0.0f);
    bool bInside = FOpenWorldStreamingMath::IsPositionInSector(
        SourceLoc, ForwardDir, VehicleTuning.SectorAngleDegrees, D100, InsideTarget);
    TestTrue(TEXT("Straight-ahead target is inside sector"), bInside);

    // Target behind (x = -100m) -> outside sector
    FVector BehindTarget(-100.0f, 0.0f, 0.0f);
    bool bBehind = FOpenWorldStreamingMath::IsPositionInSector(
        SourceLoc, ForwardDir, VehicleTuning.SectorAngleDegrees, D100, BehindTarget);
    TestFalse(TEXT("Behind target is outside sector"), bBehind);

    // Target beyond max distance (1600m ahead) -> outside sector
    FVector FarTarget(1600.0f, 0.0f, 0.0f);
    bool bFar = FOpenWorldStreamingMath::IsPositionInSector(
        SourceLoc, ForwardDir, VehicleTuning.SectorAngleDegrees, D100, FarTarget);
    TestFalse(TEXT("Target beyond streaming distance is outside sector"), bFar);

    return true;
}

/**
 * Story 005-1 Test 3: Composite 5-point destination readiness gate.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FOpenWorldCompositeReadinessGateTest,
    "Labcraft.OpenWorld.Streaming.CompositeReadinessGate",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FOpenWorldCompositeReadinessGateTest::RunTest(const FString& Parameters)
{
    FOpenWorldTransactionCoordinator Coordinator;

    TArray<FName> SourceCells = { FName(TEXT("Cell_Sanctuary_A")), FName(TEXT("Cell_Sanctuary_B")) };
    uint64 GenID = Coordinator.BeginTransaction(EOpenWorldDistrictHub::ArtisanHarbor, SourceCells);

    TestFalse(TEXT("Initially not ready"), Coordinator.IsDestinationReady(GenID));
    TestTrue(TEXT("Source cells retained initially"), Coordinator.AreSourceCellsRetained());

    // Flag 1: WP Cells Activated
    Coordinator.UpdateReadiness(GenID, EOpenWorldReadinessFlag::WPCellsActivated, true);
    TestFalse(TEXT("Not ready with 1 flag"), Coordinator.IsDestinationReady(GenID));

    // Flag 2: Sublevel Visible
    Coordinator.UpdateReadiness(GenID, EOpenWorldReadinessFlag::SublevelVisible, true);
    TestFalse(TEXT("Not ready with 2 flags"), Coordinator.IsDestinationReady(GenID));

    // Flag 3: Chaos Physics Collision
    Coordinator.UpdateReadiness(GenID, EOpenWorldReadinessFlag::ChaosCollisionReady, true);
    TestFalse(TEXT("Not ready with 3 flags"), Coordinator.IsDestinationReady(GenID));

    // Flag 4: NavMesh Valid
    Coordinator.UpdateReadiness(GenID, EOpenWorldReadinessFlag::NavMeshValid, true);
    TestFalse(TEXT("Not ready with 4 flags"), Coordinator.IsDestinationReady(GenID));

    // Flag 5: Subsystems Rebound
    Coordinator.UpdateReadiness(GenID, EOpenWorldReadinessFlag::SubsystemsRebound, true);
    TestTrue(TEXT("All 5 conditions fulfilled -> Destination Ready!"), Coordinator.IsDestinationReady(GenID));

    // Commit transaction
    bool bCommitted = Coordinator.CommitTransaction(GenID);
    TestTrue(TEXT("Commit succeeds when ready"), bCommitted);
    TestFalse(TEXT("Source cells released after commit"), Coordinator.AreSourceCellsRetained());

    return true;
}

/**
 * Story 005-1 Test 4: Monotonic generation fencing rejecting stale async callbacks.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FOpenWorldGenerationFencingTest,
    "Labcraft.OpenWorld.Streaming.GenerationFencing",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FOpenWorldGenerationFencingTest::RunTest(const FString& Parameters)
{
    FOpenWorldTransactionCoordinator Coordinator;

    TArray<FName> CellsA = { FName(TEXT("Cell_A1")) };
    uint64 Gen1 = Coordinator.BeginTransaction(EOpenWorldDistrictHub::RoyalSanctuary, CellsA);
    TestEqual(TEXT("First GenID is 1"), Gen1, 1ULL);

    // Player reverses direction, starting new transaction
    TArray<FName> CellsB = { FName(TEXT("Cell_B1")) };
    uint64 Gen2 = Coordinator.BeginTransaction(EOpenWorldDistrictHub::UndercroftSlums, CellsB);
    TestEqual(TEXT("Second GenID is 2"), Gen2, 2ULL);

    // Stale callback from Gen1 arrives
    bool bUpdatedStale = Coordinator.UpdateReadiness(Gen1, EOpenWorldReadinessFlag::WPCellsActivated, true);
    TestFalse(TEXT("Stale Gen1 update rejected"), bUpdatedStale);

    bool bReadyStale = Coordinator.IsDestinationReady(Gen1);
    TestFalse(TEXT("Stale Gen1 query returns false"), bReadyStale);

    bool bCommitStale = Coordinator.CommitTransaction(Gen1);
    TestFalse(TEXT("Stale Gen1 commit rejected"), bCommitStale);

    // Valid Gen2 updates
    TestTrue(TEXT("Gen2 is valid generation"), Coordinator.IsGenerationValid(Gen2));

    return true;
}

/**
 * Story 005-1 Subsystem Test: UWorldPartitionDistrictManager transition flow.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FOpenWorldDistrictManagerTransitionTest,
    "Labcraft.OpenWorld.Streaming.DistrictManagerTransition",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FOpenWorldDistrictManagerTransitionTest::RunTest(const FString& Parameters)
{
    UWorldPartitionDistrictManager* Manager = NewObject<UWorldPartitionDistrictManager>();
    TestNotNull(TEXT("District Manager created successfully"), Manager);

    Manager->InitializeDistrictStreaming(EOpenWorldDistrictHub::RoyalSanctuary);
    TestEqual(TEXT("Initial hub is Royal Sanctuary"), Manager->GetCurrentDistrictHub(), EOpenWorldDistrictHub::RoyalSanctuary);

    // Profile switching
    Manager->SetStreamingProfile(EOpenWorldStreamingProfile::Vehicle);
    TestEqual(TEXT("Switched to vehicle profile"), Manager->GetCurrentProfile(), EOpenWorldStreamingProfile::Vehicle);

    float Dist50 = Manager->CalculatePredictiveDistance(50.0f);
    // Vehicle tuning: 600 + 50 * 8 = 1000m
    TestNearlyEqual(TEXT("Vehicle predictive distance at 50 m/s is 1000m"), Dist50, 1000.0f, 0.01f);

    // Request transition to Artisan Harbor
    uint64 GenID = Manager->RequestDistrictTransition(EOpenWorldDistrictHub::ArtisanHarbor);
    TestTrue(TEXT("Valid transaction generation ID"), GenID > 0);
    TestFalse(TEXT("Transition not ready initially"), Manager->IsTransitionReady());

    // Step through 5 readiness conditions
    Manager->UpdateDestinationReadiness(EOpenWorldReadinessFlag::WPCellsActivated, true);
    Manager->UpdateDestinationReadiness(EOpenWorldReadinessFlag::SublevelVisible, true);
    Manager->UpdateDestinationReadiness(EOpenWorldReadinessFlag::ChaosCollisionReady, true);
    Manager->UpdateDestinationReadiness(EOpenWorldReadinessFlag::NavMeshValid, true);
    Manager->UpdateDestinationReadiness(EOpenWorldReadinessFlag::SubsystemsRebound, true);

    TestTrue(TEXT("Transition ready after 5 conditions"), Manager->IsTransitionReady());

    // Commit transition
    bool bCommitted = Manager->CommitCurrentTransition();
    TestTrue(TEXT("Transition commit succeeds"), bCommitted);
    TestEqual(TEXT("Current hub updated to Artisan Harbor"), Manager->GetCurrentDistrictHub(), EOpenWorldDistrictHub::ArtisanHarbor);

    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
