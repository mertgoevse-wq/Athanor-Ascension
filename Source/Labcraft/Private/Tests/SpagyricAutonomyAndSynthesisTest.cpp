// Copyright (c) 2026 Mert Gövse. All Rights Reserved.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Spagyric/SpagyricSummoningTypes.h"
#include "Spagyric/SpagyricSummoningSubsystem.h"

#if WITH_DEV_AUTOMATION_TESTS

// =============================================================================
// Test 1: Dual Autonomy Mode State Transitions & Strict Command Adherence
// =============================================================================
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpagyricAutonomyDualModeTest,
    "Labcraft.Spagyric.AutonomyDualModeEvaluation",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSpagyricAutonomyDualModeTest::RunTest(const FString& Parameters)
{
    USpagyricSummoningSubsystem* Subsystem = NewObject<USpagyricSummoningSubsystem>();
    Subsystem->Initialize(FSubsystemCollectionBase());

    // Prepare and summon an initial Vitreous Glassware Carrier
    FAnimaMatrixFlask Flask;
    Flask.MatrixGuid = FGuid::NewGuid();
    Flask.TargetClass = EAnimaConstructClass::VitreousGlasswareCarrier;
    Flask.CurrentResonance = 500.0f;
    Flask.MaxResonance = 500.0f;
    Flask.BaseUpkeepPerSecond = 0.5f;
    Flask.bIsSealed = true;

    FGuid ConstructGuid;
    bool bSummoned = Subsystem->RegisterSummonedConstruct(Flask, 10, false, ConstructGuid);
    TestTrue(TEXT("Construct successfully registered"), bSummoned);

    // Verify initial default mode is AutonomousAssist
    EConstructAutonomyMode InitialMode;
    TestTrue(TEXT("Get initial autonomy mode"), Subsystem->GetConstructAutonomyMode(ConstructGuid, InitialMode));
    TestEqual(TEXT("Default mode is AutonomousAssist"), InitialMode, EConstructAutonomyMode::AutonomousAssist);

    // In AutonomousAssist: Exotherm hazard active -> triggers ExtinguishExotherm
    EAmbientAssistTask AssignedTask;
    bool bAssistedExotherm = Subsystem->EvaluateAmbientLaboratoryAssistance(ConstructGuid, false, true, false, AssignedTask);
    TestTrue(TEXT("Autonomous assist reacts to exotherm"), bAssistedExotherm);
    TestEqual(TEXT("Assigned task is ExtinguishExotherm"), AssignedTask, EAmbientAssistTask::ExtinguishExotherm);

    // In AutonomousAssist: Toxic vapor hazard active -> triggers RegulateAtmosphere
    bool bAssistedToxic = Subsystem->EvaluateAmbientLaboratoryAssistance(ConstructGuid, false, false, true, AssignedTask);
    TestTrue(TEXT("Autonomous assist reacts to toxic vapor"), bAssistedToxic);
    TestEqual(TEXT("Assigned task is RegulateAtmosphere"), AssignedTask, EAmbientAssistTask::RegulateAtmosphere);

    // In AutonomousAssist: Surface spill hazard active -> triggers NeutralizeSpill
    bool bAssistedSpill = Subsystem->EvaluateAmbientLaboratoryAssistance(ConstructGuid, true, false, false, AssignedTask);
    TestTrue(TEXT("Autonomous assist reacts to chemical spill"), bAssistedSpill);
    TestEqual(TEXT("Assigned task is NeutralizeSpill"), AssignedTask, EAmbientAssistTask::NeutralizeSpill);

    // Switch construct to CommandDirect mode
    bool bModeSwitched = Subsystem->SetConstructAutonomyMode(ConstructGuid, EConstructAutonomyMode::CommandDirect);
    TestTrue(TEXT("Switched to CommandDirect mode"), bModeSwitched);

    EConstructAutonomyMode CurrentMode;
    Subsystem->GetConstructAutonomyMode(ConstructGuid, CurrentMode);
    TestEqual(TEXT("Active mode is now CommandDirect"), CurrentMode, EConstructAutonomyMode::CommandDirect);

    // In CommandDirect mode: Active hazards MUST BE IGNORED to strictly obey radial wheel orders
    bool bDirectOrderAdhered = Subsystem->EvaluateAmbientLaboratoryAssistance(ConstructGuid, true, true, true, AssignedTask);
    TestFalse(TEXT("CommandDirect mode suppresses autonomous ambient intervention"), bDirectOrderAdhered);
    TestEqual(TEXT("Assigned task remains IdleWatch"), AssignedTask, EAmbientAssistTask::IdleWatch);

    return true;
}

// =============================================================================
// Test 2: Multi-Stage Scientific Chemical Synthesis & Apparatus Assembly
// =============================================================================
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpagyricMultiStageSynthesisTest,
    "Labcraft.Spagyric.MultiStageSynthesisProgression",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSpagyricMultiStageSynthesisTest::RunTest(const FString& Parameters)
{
    USpagyricSummoningSubsystem* Subsystem = NewObject<USpagyricSummoningSubsystem>();
    Subsystem->Initialize(FSubsystemCollectionBase());

    // Begin assembly of Vitreous Glassware Carrier
    FGuid AssemblyGuid;
    bool bStarted = Subsystem->BeginConstructAssembly(EAnimaConstructClass::VitreousGlasswareCarrier, AssemblyGuid);
    TestTrue(TEXT("Assembly session started"), bStarted);

    FConstructAssemblyProgress Progress;
    TestTrue(TEXT("Progress queried"), Subsystem->GetAssemblyProgress(AssemblyGuid, Progress));
    TestEqual(TEXT("Initial stage is SubstrateChemicalSynthesis"), Progress.CurrentStage, EConstructSynthesisStage::SubstrateChemicalSynthesis);

    // Stage 1: Attempt to supply incorrect/incomplete chemical substrates
    FString ErrorMsg;
    TArray<FName> IncompleteSubstrates = { FName("ConductivePolyanilinePolymer") }; // Missing PiezoelectricQuartzResonator
    bool bSubstrateFailed = Subsystem->SupplyChemicalSubstrates(AssemblyGuid, IncompleteSubstrates, ErrorMsg);
    TestFalse(TEXT("Incomplete substrates should fail"), bSubstrateFailed);
    TestTrue(TEXT("Error message returned"), ErrorMsg.Len() > 0);

    // Supply full valid synthetic substrates
    TArray<FName> CompleteSubstrates = {
        FName("ConductivePolyanilinePolymer"),
        FName("PiezoelectricQuartzResonator")
    };
    bool bSubstrateSuccess = Subsystem->SupplyChemicalSubstrates(AssemblyGuid, CompleteSubstrates, ErrorMsg);
    TestTrue(TEXT("Valid substrates accepted"), bSubstrateSuccess);

    Subsystem->GetAssemblyProgress(AssemblyGuid, Progress);
    TestEqual(TEXT("Advanced to StructuralApparatusAssembly stage"), Progress.CurrentStage, EConstructSynthesisStage::StructuralApparatusAssembly);
    TestTrue(TEXT("Substrates marked supplied"), Progress.bHasSubstratesSupplied);

    // Stage 2: Supply apparatus hardware components
    TArray<FName> CompleteApparatus = {
        FName("BorosilicateChassis_24_40"),
        FName("PrecisionPTFESolenoidValve"),
        FName("QuartzReactionCuvette")
    };
    bool bApparatusSuccess = Subsystem->AssembleApparatusComponents(AssemblyGuid, CompleteApparatus, ErrorMsg);
    TestTrue(TEXT("Apparatus assembly accepted"), bApparatusSuccess);

    Subsystem->GetAssemblyProgress(AssemblyGuid, Progress);
    TestEqual(TEXT("Advanced to SpagyricAnimaInfusion stage"), Progress.CurrentStage, EConstructSynthesisStage::SpagyricAnimaInfusion);
    TestTrue(TEXT("Apparatus marked assembled"), Progress.bHasApparatusAssembled);

    // Stage 3: Infuse sealed Anima Matrix Flask
    FAnimaMatrixFlask MismatchedFlask;
    MismatchedFlask.TargetClass = EAnimaConstructClass::PyrosolSalamander; // Mismatched class!
    MismatchedFlask.bIsSealed = true;
    MismatchedFlask.CurrentResonance = 1200.0f;
    MismatchedFlask.MaxResonance = 1200.0f;

    bool bInfusionMismatch = Subsystem->InfuseSpagyricAnima(AssemblyGuid, MismatchedFlask, ErrorMsg);
    TestFalse(TEXT("Mismatched class infusion rejected"), bInfusionMismatch);

    FAnimaMatrixFlask ValidFlask;
    ValidFlask.TargetClass = EAnimaConstructClass::VitreousGlasswareCarrier;
    ValidFlask.bIsSealed = true;
    ValidFlask.CurrentResonance = 500.0f;
    ValidFlask.MaxResonance = 500.0f;

    bool bInfusionSuccess = Subsystem->InfuseSpagyricAnima(AssemblyGuid, ValidFlask, ErrorMsg);
    TestTrue(TEXT("Valid matrix infusion accepted"), bInfusionSuccess);

    Subsystem->GetAssemblyProgress(AssemblyGuid, Progress);
    TestEqual(TEXT("Advanced to WorkbenchCalibration stage"), Progress.CurrentStage, EConstructSynthesisStage::WorkbenchCalibration);
    TestTrue(TEXT("Anima marked infused"), Progress.bHasAnimaInfused);

    // Stage 4: Spectrophotometric calibration & activation
    bool bComplete = false;
    // Work 5.0 seconds (needs 10.0s for Glassware Carrier)
    bool bCalibPartial = Subsystem->CalibrateAndCompleteAssembly(AssemblyGuid, 5.0f, bComplete, ErrorMsg);
    TestFalse(TEXT("Partial calibration does not complete"), bCalibPartial);
    TestFalse(TEXT("bComplete is false"), bComplete);

    // Work remaining duration (10.0 seconds total)
    bool bCalibFull = Subsystem->CalibrateAndCompleteAssembly(AssemblyGuid, 10.0f, bComplete, ErrorMsg);
    TestTrue(TEXT("Full calibration succeeds"), bCalibFull);
    TestTrue(TEXT("Construct is complete"), bComplete);

    Subsystem->GetAssemblyProgress(AssemblyGuid, Progress);
    TestEqual(TEXT("Stage is Complete"), Progress.CurrentStage, EConstructSynthesisStage::Complete);
    TestEqual(TEXT("Stage progress is 1.0"), Progress.StageProgressNormalized, 1.0f);

    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
