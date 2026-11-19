// Copyright (c) 2026 Mert Gövse. All Rights Reserved.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Constructs/ConstructFabricationTypes.h"
#include "Constructs/ConstructFabricationSubsystem.h"

#if WITH_DEV_AUTOMATION_TESTS

// =============================================================================
// Story 009-1 Test 1: 4-Stage Construct Fabrication DAG & State Machine
// =============================================================================
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FConstructFabricationStageProgressionTest,
    "Labcraft.Constructs.Fabrication.StageProgression",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FConstructFabricationStageProgressionTest::RunTest(const FString& Parameters)
{
    FConstructAssemblyPipeline Pipeline;
    Pipeline.Initialize(EAnimaConstructClass::VitreousGlasswareCarrier);

    TestEqual(TEXT("Initial stage is Unstarted"), Pipeline.GetCurrentStage(), EConstructFabricationStage::Unstarted);

    // Stage 1: Chemical Substrate Synthesis (PEDOT:PSS, Quartz, MOF)
    FString ErrorMsg;
    const bool bStage1 = Pipeline.AdvanceToSubstrateSynthesis(0.90f, ErrorMsg);
    TestTrue(TEXT("Stage 1 Substrates accepted"), bStage1);
    TestEqual(TEXT("Current stage is SubstrateSynthesis"), Pipeline.GetCurrentStage(), EConstructFabricationStage::SubstrateSynthesis);

    // Stage 2: Structural Apparatus Chassis Assembly (ASTM 24/40 Jointed Borosilicate)
    const bool bStage2 = Pipeline.AdvanceToChassisAssembly(0.95f, FName("ASTM_24_40_TaperJoint"), ErrorMsg);
    TestTrue(TEXT("Stage 2 Chassis accepted"), bStage2);
    TestEqual(TEXT("Current stage is ChassisAssembly"), Pipeline.GetCurrentStage(), EConstructFabricationStage::ChassisAssembly);

    // Stage 3: Spagyric Anima Matrix Infusion (Distilled Primes)
    const bool bStage3 = Pipeline.AdvanceToAnimaInfusion(0.85f, ErrorMsg);
    TestTrue(TEXT("Stage 3 Anima Infusion accepted"), bStage3);
    TestEqual(TEXT("Current stage is AnimaInfusion"), Pipeline.GetCurrentStage(), EConstructFabricationStage::AnimaInfusion);

    // Stage 4: Spectrophotometric Alignment & Calibration (R_A >= 0.85, 2.5 bar seal)
    const bool bStage4 = Pipeline.AdvanceToOpticalCalibration(0.92f, 2.5f, ErrorMsg);
    TestTrue(TEXT("Stage 4 Optical Calibration accepted"), bStage4);
    TestEqual(TEXT("Current stage is OpticalCalibration"), Pipeline.GetCurrentStage(), EConstructFabricationStage::OpticalCalibration);

    // Finalize
    FConstructSpecification OutputConstruct;
    const bool bFinalized = Pipeline.FinalizeAssembly(OutputConstruct, ErrorMsg);
    TestTrue(TEXT("Fabrication successfully finalized"), bFinalized);
    TestEqual(TEXT("Current stage is Completed"), Pipeline.GetCurrentStage(), EConstructFabricationStage::Completed);
    TestEqual(TEXT("Output construct class matches target"), OutputConstruct.ConstructClass, EAnimaConstructClass::VitreousGlasswareCarrier);
    TestTrue(TEXT("Output construct has valid ID"), !OutputConstruct.ConstructId.IsNone());

    return true;
}

// =============================================================================
// Story 009-1 Test 2: Assembly Rollback Safety & Component Recovery
// =============================================================================
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FConstructFabricationRollbackSafetyTest,
    "Labcraft.Constructs.Fabrication.RollbackSafety",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FConstructFabricationRollbackSafetyTest::RunTest(const FString& Parameters)
{
    FConstructAssemblyPipeline Pipeline;
    Pipeline.Initialize(EAnimaConstructClass::CryoNixieCondenser);

    FString ErrorMsg;
    Pipeline.AdvanceToSubstrateSynthesis(0.80f, ErrorMsg);
    Pipeline.AdvanceToChassisAssembly(0.88f, FName("ASTM_24_40_TaperJoint"), ErrorMsg);

    TestEqual(TEXT("Pipeline currently at ChassisAssembly"), Pipeline.GetCurrentStage(), EConstructFabricationStage::ChassisAssembly);

    TArray<FName> RecoveredComponents;
    FString AbortReason;
    const bool bAborted = Pipeline.AbortAssembly(RecoveredComponents, AbortReason);

    TestTrue(TEXT("Abort succeeded cleanly"), bAborted);
    TestEqual(TEXT("Pipeline marked Aborted"), Pipeline.GetCurrentStage(), EConstructFabricationStage::Aborted);
    TestTrue(TEXT("Recoverable structural components returned"), RecoveredComponents.Num() > 0);
    TestTrue(TEXT("Chassis component recovered"), RecoveredComponents.Contains(FName("ASTM_24_40_TaperJoint")));

    return true;
}

// =============================================================================
// Story 009-1 Test 3: Missing Prerequisite & Poor Calibration Rejection
// =============================================================================
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FConstructFabricationMissingPrerequisiteTest,
    "Labcraft.Constructs.Fabrication.MissingPrerequisites",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FConstructFabricationMissingPrerequisiteTest::RunTest(const FString& Parameters)
{
    FConstructAssemblyPipeline Pipeline;
    Pipeline.Initialize(EAnimaConstructClass::GalvanicClockworkGolem);

    FString ErrorMsg;

    // Reject invalid substrate purity (<= 0.0)
    const bool bBadSubstrate = Pipeline.AdvanceToSubstrateSynthesis(-0.5f, ErrorMsg);
    TestFalse(TEXT("Negative substrate quality rejected"), bBadSubstrate);
    TestTrue(TEXT("Error reported for substrate"), !ErrorMsg.IsEmpty());

    // Advance legitimately through substrates, chassis, anima
    Pipeline.AdvanceToSubstrateSynthesis(0.75f, ErrorMsg);
    Pipeline.AdvanceToChassisAssembly(0.80f, FName("ASTM_24_40_TaperJoint"), ErrorMsg);
    Pipeline.AdvanceToAnimaInfusion(0.70f, ErrorMsg);

    // Reject optical calibration below minimum resonance threshold (R_A < 0.85)
    const bool bBadResonance = Pipeline.AdvanceToOpticalCalibration(0.62f, 2.0f, ErrorMsg);
    TestFalse(TEXT("Resonance R_A < 0.85 rejected during calibration"), bBadResonance);
    TestTrue(TEXT("Calibration error message describes resonance defect"), ErrorMsg.Contains(TEXT("Resonance")));

    return true;
}

// =============================================================================
// Story 009-1 Test 4: Quality & Efficiency Metric Scaling Formula
// =============================================================================
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FConstructFabricationQualityScalingTest,
    "Labcraft.Constructs.Fabrication.QualityScaling",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FConstructFabricationQualityScalingTest::RunTest(const FString& Parameters)
{
    FConstructAssemblyPipeline Pipeline;
    Pipeline.Initialize(EAnimaConstructClass::PyrosolSalamander);

    FString ErrorMsg;
    const float Q_sub = 0.88f;
    const float Q_chassis = 0.92f;
    const float Q_anima = 0.84f;
    const float R_calib = 0.96f;

    Pipeline.AdvanceToSubstrateSynthesis(Q_sub, ErrorMsg);
    Pipeline.AdvanceToChassisAssembly(Q_chassis, FName("ASTM_24_40_TaperJoint"), ErrorMsg);
    Pipeline.AdvanceToAnimaInfusion(Q_anima, ErrorMsg);
    Pipeline.AdvanceToOpticalCalibration(R_calib, 3.0f, ErrorMsg);

    FConstructSpecification OutputConstruct;
    Pipeline.FinalizeAssembly(OutputConstruct, ErrorMsg);

    // Expected composite quality: (0.88 + 0.92 + 0.84 + 0.96) / 4.0 = 3.60 / 4.0 = 0.90
    const float ExpectedQuality = 0.25f * (Q_sub + Q_chassis + Q_anima + R_calib);
    TestNearlyEqual(TEXT("Calculated construct quality matches weighted formula"), OutputConstruct.ConstructQuality, ExpectedQuality, 0.001f);
    TestNearlyEqual(TEXT("Vibration dampening scales with quality"), OutputConstruct.VibrationDampeningFactor, ExpectedQuality, 0.05f);

    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
