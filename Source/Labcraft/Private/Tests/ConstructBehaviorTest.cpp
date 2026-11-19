// Copyright (c) 2026 Mert Gövse. All Rights Reserved.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Constructs/ConstructBehaviorTypes.h"
#include "Constructs/ConstructBehaviorComponent.h"

#if WITH_DEV_AUTOMATION_TESTS

// =============================================================================
// Story 009-2 Test 1: 15-Meter Perception Radius Boundary Gating
// =============================================================================
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FConstructHazardPerceptionRadiusTest,
    "Labcraft.Constructs.AI.PerceptionRadius",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FConstructHazardPerceptionRadiusTest::RunTest(const FString& Parameters)
{
    FConstructHazardScanner Scanner;
    Scanner.PerceptionRadiusMeters = 15.0f;

    const FVector ConstructLoc(0.0f, 0.0f, 0.0f);

    TArray<FConstructPerceivedHazard> WorldHazards;

    // Hazard 1: Inside radius (8.0m)
    FConstructPerceivedHazard NearHazard;
    NearHazard.HazardId = FName("AcidSpill_Near");
    NearHazard.Category = EHazardCategory::CorrosiveSpill;
    NearHazard.Location = FVector(800.0f, 0.0f, 0.0f); // 8.0 meters (cm)
    WorldHazards.Add(NearHazard);

    // Hazard 2: Exactly on radius boundary (15.0m)
    FConstructPerceivedHazard BoundaryHazard;
    BoundaryHazard.HazardId = FName("ThermalRunaway_Boundary");
    BoundaryHazard.Category = EHazardCategory::ThermalRunaway;
    BoundaryHazard.Location = FVector(0.0f, 1500.0f, 0.0f); // 15.0 meters
    WorldHazards.Add(BoundaryHazard);

    // Hazard 3: Outside radius (22.0m)
    FConstructPerceivedHazard FarHazard;
    FarHazard.HazardId = FName("ToxicPlume_Far");
    FarHazard.Category = EHazardCategory::ToxicPlume;
    FarHazard.Location = FVector(0.0f, 0.0f, 2200.0f); // 22.0 meters
    WorldHazards.Add(FarHazard);

    TArray<FConstructPerceivedHazard> Perceived;
    Scanner.ScanHazards(ConstructLoc, WorldHazards, Perceived);

    TestEqual(TEXT("Perceived hazards count should be 2"), Perceived.Num(), 2);

    bool bHasNear = false;
    bool bHasBoundary = false;
    bool bHasFar = false;

    for (const FConstructPerceivedHazard& H : Perceived)
    {
        if (H.HazardId == FName("AcidSpill_Near")) bHasNear = true;
        if (H.HazardId == FName("ThermalRunaway_Boundary")) bHasBoundary = true;
        if (H.HazardId == FName("ToxicPlume_Far")) bHasFar = true;
    }

    TestTrue(TEXT("Near hazard was perceived"), bHasNear);
    TestTrue(TEXT("Boundary hazard was perceived"), bHasBoundary);
    TestFalse(TEXT("Far hazard outside 15m was excluded"), bHasFar);

    return true;
}

// =============================================================================
// Story 009-2 Test 2: Deterministic Hazard Triage Priority Sorting
// =============================================================================
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FConstructHazardTriagePrioritySortingTest,
    "Labcraft.Constructs.AI.TriagePrioritySorting",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FConstructHazardTriagePrioritySortingTest::RunTest(const FString& Parameters)
{
    FConstructHazardScanner Scanner;
    Scanner.PerceptionRadiusMeters = 15.0f;

    const FVector ConstructLoc(0.0f, 0.0f, 0.0f);

    TArray<FConstructPerceivedHazard> WorldHazards;

    // Hazard A: Corrosive Spill at 10.0m (Weight = 100.0, Priority = 100.0 / 10.0 = 10.0)
    FConstructPerceivedHazard HazardA;
    HazardA.HazardId = FName("Spill_10m");
    HazardA.Category = EHazardCategory::CorrosiveSpill;
    HazardA.Location = FVector(1000.0f, 0.0f, 0.0f);
    WorldHazards.Add(HazardA);

    // Hazard B: Broken Glass at 2.0m (Weight = 40.0, Priority = 40.0 / 2.0 = 20.0)
    FConstructPerceivedHazard HazardB;
    HazardB.HazardId = FName("Glass_2m");
    HazardB.Category = EHazardCategory::BrokenGlass;
    HazardB.Location = FVector(200.0f, 0.0f, 0.0f);
    WorldHazards.Add(HazardB);

    // Hazard C: Thermal Runaway at 3.0m (Weight = 80.0, Priority = 80.0 / 3.0 = 26.67)
    FConstructPerceivedHazard HazardC;
    HazardC.HazardId = FName("Runaway_3m");
    HazardC.Category = EHazardCategory::ThermalRunaway;
    HazardC.Location = FVector(300.0f, 0.0f, 0.0f);
    WorldHazards.Add(HazardC);

    // Hazard D: Corrosive Spill at 2.0m (Weight = 100.0, Priority = 100.0 / 2.0 = 50.0)
    FConstructPerceivedHazard HazardD;
    HazardD.HazardId = FName("Spill_2m");
    HazardD.Category = EHazardCategory::CorrosiveSpill;
    HazardD.Location = FVector(0.0f, 200.0f, 0.0f);
    WorldHazards.Add(HazardD);

    TArray<FConstructPerceivedHazard> Perceived;
    Scanner.ScanHazards(ConstructLoc, WorldHazards, Perceived);

    TestEqual(TEXT("All 4 hazards within 15m perceived"), Perceived.Num(), 4);

    // Verify sorted descending order: D (50.0) > C (26.67) > B (20.0) > A (10.0)
    TestEqual(TEXT("Top priority hazard is Spill_2m"), Perceived[0].HazardId, FName("Spill_2m"));
    TestEqual(TEXT("Second priority is Runaway_3m"), Perceived[1].HazardId, FName("Runaway_3m"));
    TestEqual(TEXT("Third priority is Glass_2m"), Perceived[2].HazardId, FName("Glass_2m"));
    TestEqual(TEXT("Fourth priority is Spill_10m"), Perceived[3].HazardId, FName("Spill_10m"));

    // Verify SelectHighestPriorityHazard returns top item
    FConstructTriageDecision Decision;
    const bool bHasTarget = Scanner.SelectHighestPriorityHazard(Perceived, Decision);
    TestTrue(TEXT("Highest priority selection succeeded"), bHasTarget);
    TestEqual(TEXT("Triage target matches top priority"), Decision.TargetHazardId, FName("Spill_2m"));
    TestEqual(TEXT("Action dispatched is DispenseNeutralizer"), Decision.ActionType, ERemediationActionType::DispenseNeutralizer);

    return true;
}

// =============================================================================
// Story 009-2 Test 3: Tactical Radial Wheel Preemption & Override
// =============================================================================
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FConstructTacticalCommandPreemptionTest,
    "Labcraft.Constructs.AI.TacticalPreemption",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FConstructTacticalCommandPreemptionTest::RunTest(const FString& Parameters)
{
    FConstructTriageArbiter Arbiter;
    Arbiter.Initialize();

    TestEqual(TEXT("Default mode is AutonomousAssist"), Arbiter.GetAutonomyMode(), EConstructAutonomyMode::AutonomousAssist);

    // Setup an active autonomous remediation task
    FConstructTriageDecision AmbientTask;
    AmbientTask.TargetHazardId = FName("FloorAcidSpill");
    AmbientTask.ActionType = ERemediationActionType::DispenseNeutralizer;
    AmbientTask.AssignedPriority = 50.0f;
    AmbientTask.bIsTacticalOverride = false;
    Arbiter.SetActiveTriageDecision(AmbientTask);

    TestTrue(TEXT("Construct is currently remediating ambient hazard"), Arbiter.IsExecutingRemediation());

    // Issue tactical command from radial wheel: FollowAndGuard
    const bool bPreempted = Arbiter.IssueTacticalCommand(EConstructCommandOrder::FollowAndGuard);
    TestTrue(TEXT("Tactical command successfully preempted ambient task"), bPreempted);
    TestEqual(TEXT("Control mode switched to CommandDirect"), Arbiter.GetAutonomyMode(), EConstructAutonomyMode::CommandDirect);
    TestEqual(TEXT("Active command is FollowAndGuard"), Arbiter.GetActiveCommand(), EConstructCommandOrder::FollowAndGuard);
    TestFalse(TEXT("Ambient remediation was aborted"), Arbiter.IsExecutingRemediation());

    // Releasing tactical command restores AutonomousAssist
    Arbiter.ReleaseTacticalCommand();
    TestEqual(TEXT("Mode returned to AutonomousAssist"), Arbiter.GetAutonomyMode(), EConstructAutonomyMode::AutonomousAssist);
    TestEqual(TEXT("Command order reset"), Arbiter.GetActiveCommand(), EConstructCommandOrder::FollowAndGuard);

    return true;
}

// =============================================================================
// Story 009-2 Test 4: Remediation Action Mapping Integrity
// =============================================================================
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FConstructRemediationActionDispatchTest,
    "Labcraft.Constructs.AI.RemediationActionDispatch",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FConstructRemediationActionDispatchTest::RunTest(const FString& Parameters)
{
    TestEqual(TEXT("CorrosiveSpill maps to DispenseNeutralizer"),
        FConstructHazardScanner::GetActionForCategory(EHazardCategory::CorrosiveSpill),
        ERemediationActionType::DispenseNeutralizer);

    TestEqual(TEXT("ThermalRunaway maps to ApplyCryogenicCooling"),
        FConstructHazardScanner::GetActionForCategory(EHazardCategory::ThermalRunaway),
        ERemediationActionType::ApplyCryogenicCooling);

    TestEqual(TEXT("ToxicPlume maps to ActivateVaporScrubber"),
        FConstructHazardScanner::GetActionForCategory(EHazardCategory::ToxicPlume),
        ERemediationActionType::ActivateVaporScrubber);

    TestEqual(TEXT("BrokenGlass maps to CollectSharpsDebris"),
        FConstructHazardScanner::GetActionForCategory(EHazardCategory::BrokenGlass),
        ERemediationActionType::CollectSharpsDebris);

    return true;
}

// =============================================================================
// Story 009-2 Test 5: UConstructBehaviorComponent Full Lifecycle Integration
// =============================================================================
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FConstructBehaviorComponentLifecycleTest,
    "Labcraft.Constructs.AI.ComponentLifecycle",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FConstructBehaviorComponentLifecycleTest::RunTest(const FString& Parameters)
{
    UConstructBehaviorComponent* Comp = NewObject<UConstructBehaviorComponent>();
    TestNotNull(TEXT("ConstructBehaviorComponent instantiated"), Comp);

    TestEqual(TEXT("Initial autonomy mode is AutonomousAssist"),
        Comp->GetAutonomyMode(),
        EConstructAutonomyMode::AutonomousAssist);

    // Setup perceived hazards list
    TArray<FConstructPerceivedHazard> WorldHazards;
    FConstructPerceivedHazard Spill;
    Spill.HazardId = FName("TestSpill");
    Spill.Category = EHazardCategory::CorrosiveSpill;
    Spill.Location = FVector(500.0f, 0.0f, 0.0f);
    WorldHazards.Add(Spill);

    TArray<FConstructPerceivedHazard> Perceived;
    Comp->ScanEnvironmentalHazards(WorldHazards, Perceived);
    TestEqual(TEXT("Perceived hazard count is 1"), Perceived.Num(), 1);

    FConstructTriageDecision Decision;
    const bool bDispatched = Comp->EvaluateAndDispatchTriage(Perceived, Decision);
    TestTrue(TEXT("Remediation triage dispatched"), bDispatched);
    TestTrue(TEXT("Component marks hazard remediation in progress"), Comp->IsRemediatingHazard());
    TestEqual(TEXT("Decision action matches DispenseNeutralizer"), Decision.ActionType, ERemediationActionType::DispenseNeutralizer);

    // Issue tactical order
    const bool bPreempted = Comp->IssueTacticalCommand(EConstructCommandOrder::OffensivePerimeter);
    TestTrue(TEXT("Tactical order preemption accepted"), bPreempted);
    TestEqual(TEXT("Autonomy mode is now CommandDirect"), Comp->GetAutonomyMode(), EConstructAutonomyMode::CommandDirect);
    TestEqual(TEXT("Active command is OffensivePerimeter"), Comp->GetActiveCommand(), EConstructCommandOrder::OffensivePerimeter);
    TestFalse(TEXT("Remediation aborted under command mode"), Comp->IsRemediatingHazard());

    // Ambient triage evaluation should be rejected while under player tactical order
    FConstructTriageDecision BlockedDecision;
    const bool bBlocked = Comp->EvaluateAndDispatchTriage(Perceived, BlockedDecision);
    TestFalse(TEXT("Ambient triage rejected during CommandDirect mode"), bBlocked);
    TestTrue(TEXT("Blocked decision flags tactical override"), BlockedDecision.bIsTacticalOverride);

    // Release command order
    Comp->ReleaseTacticalCommand();
    TestEqual(TEXT("Returned to AutonomousAssist"), Comp->GetAutonomyMode(), EConstructAutonomyMode::AutonomousAssist);

    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
