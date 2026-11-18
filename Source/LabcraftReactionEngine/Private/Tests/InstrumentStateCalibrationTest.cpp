// Copyright Epic Games, Inc. All Rights Reserved.

#include "Misc/AutomationTest.h"
#include "Analytical/AnalyticalInstrumentTypes.h"
#include "Analytical/AnalyticalInstrumentState.h"
#include "Analytical/SamplePreparationValidator.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * TC-ANALYTICAL-001-A: Instrument state machine lifecycle transitions and emergency interruption recovery.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAnalyticalInstrumentLifecycleTest, "Labcraft.AnalyticalInstruments.State.LifecycleAndTransitions",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FAnalyticalInstrumentLifecycleTest::RunTest(const FString& Parameters)
{
	FInstrumentConfig Config;
	Config.Family = EInstrumentFamily::H1_NMR;
	FAnalyticalInstrumentStateMachine StateMachine(Config);

	// 1. Initial state is Idle
	TestEqual(TEXT("Initial state is Idle"), StateMachine.GetCurrentState(), EInstrumentState::Idle);

	// 2. Precondition: Cannot measure from Idle without a sample
	FString Error;
	bool bStartedNoSample = StateMachine.StartMeasurement(5.0, Error);
	TestFalse(TEXT("Cannot start measurement without loaded sample"), bStartedNoSample);

	// 3. Load valid sample
	FAnalyticalSample Sample;
	Sample.SampleId = TEXT("Sample_Aspirin_01");
	Sample.CompoundId = TEXT("Aspirin");
	Sample.Solvent = TEXT("CDCl3");
	Sample.ContainerType = EContainerType::NMR_Tube_5mm;
	Sample.VolumeMl = 0.6;

	bool bLoaded = StateMachine.LoadSample(Sample, Error);
	TestTrue(TEXT("Sample loaded successfully"), bLoaded);
	TestEqual(TEXT("State is now SampleLoaded"), StateMachine.GetCurrentState(), EInstrumentState::SampleLoaded);
	TestTrue(TEXT("Sample is stored in chamber"), StateMachine.HasLoadedSample());

	// 4. Start measurement
	bool bStarted = StateMachine.StartMeasurement(2.0, Error);
	TestTrue(TEXT("Measurement started successfully"), bStarted);
	TestEqual(TEXT("State is Measuring"), StateMachine.GetCurrentState(), EInstrumentState::Measuring);

	// 5. Advance measurement clock halfway (1.0s) -> remains Measuring
	StateMachine.TickMeasurement(1.0);
	TestEqual(TEXT("Remains Measuring mid-acquisition"), StateMachine.GetCurrentState(), EInstrumentState::Measuring);

	// 6. Advance measurement clock to completion (additional 1.0s) -> transitions to Processing
	StateMachine.TickMeasurement(1.0);
	TestEqual(TEXT("Transitions to Processing after measurement time completes"), StateMachine.GetCurrentState(), EInstrumentState::Processing);

	// 7. Complete processing -> returns to SampleLoaded
	bool bProcessed = StateMachine.CompleteProcessing(Error);
	TestTrue(TEXT("Data processing completed"), bProcessed);
	TestEqual(TEXT("Returns to SampleLoaded with sample intact"), StateMachine.GetCurrentState(), EInstrumentState::SampleLoaded);

	// 8. Eject sample -> returns to Idle
	FAnalyticalSample EjectedSample;
	bool bEjected = StateMachine.EjectSample(EjectedSample, Error);
	TestTrue(TEXT("Sample ejected successfully"), bEjected);
	TestEqual(TEXT("Ejected sample matches loaded ID"), EjectedSample.SampleId, FString(TEXT("Sample_Aspirin_01")));
	TestEqual(TEXT("Returns to Idle after eject"), StateMachine.GetCurrentState(), EInstrumentState::Idle);

	// 9. Interruption test: Load sample, begin measuring, and trigger emergency stop
	StateMachine.LoadSample(Sample, Error);
	StateMachine.StartMeasurement(5.0, Error);
	StateMachine.Interrupt(TEXT("Power Supply Interruption"));
	TestEqual(TEXT("Interrupted state is ErrorInterrupted"), StateMachine.GetCurrentState(), EInstrumentState::ErrorInterrupted);
	TestTrue(TEXT("Sample preserved during interruption"), StateMachine.HasLoadedSample());

	// Ejecting from ErrorInterrupted recovers instrument to Idle
	StateMachine.EjectSample(EjectedSample, Error);
	TestEqual(TEXT("Eject recovers instrument from ErrorInterrupted to Idle"), StateMachine.GetCurrentState(), EInstrumentState::Idle);

	return true;
}

/**
 * TC-ANALYTICAL-001-B: Linear baseline drift accumulation and calibration expiration lockout.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAnalyticalInstrumentCalibrationDriftTest, "Labcraft.AnalyticalInstruments.State.CalibrationDriftAndLockout",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FAnalyticalInstrumentCalibrationDriftTest::RunTest(const FString& Parameters)
{
	FInstrumentConfig Config;
	Config.Family = EInstrumentFamily::UV_Vis;
	Config.Calibration.InitialDrift = 0.0;
	Config.Calibration.DriftPerHourPercent = 0.5; // 0.5% per hour
	Config.Calibration.MaxAllowedDriftPercent = 5.0; // 5.0% threshold

	FAnalyticalInstrumentStateMachine StateMachine(Config);

	// Initial calibration drift is 0.0%
	TestNearlyEqual(TEXT("Initial drift is 0.0%"), StateMachine.GetCalibration().GetEffectiveDriftPercent(), 0.0, 1.0e-5);
	TestFalse(TEXT("Initially not expired"), StateMachine.GetCalibration().IsExpired());

	// Advance time by 8 hours -> 8 * 0.5% = 4.0% drift (still within 5% threshold)
	StateMachine.AdvanceSimulationTimeHours(8.0);
	TestNearlyEqual(TEXT("Drift after 8h is 4.0%"), StateMachine.GetCalibration().GetEffectiveDriftPercent(), 4.0, 1.0e-5);
	TestFalse(TEXT("Not expired at 4.0%"), StateMachine.GetCalibration().IsExpired());

	// Advance time by another 4 hours (12 hours total) -> 12 * 0.5% = 6.0% drift (exceeds 5%)
	StateMachine.AdvanceSimulationTimeHours(4.0);
	TestNearlyEqual(TEXT("Drift after 12h is 6.0%"), StateMachine.GetCalibration().GetEffectiveDriftPercent(), 6.0, 1.0e-5);
	TestTrue(TEXT("Calibration is expired at 6.0%"), StateMachine.GetCalibration().IsExpired());

	// Attempting to measure while expired is blocked
	FAnalyticalSample Sample;
	Sample.SampleId = TEXT("Sample_UV_01");
	Sample.ContainerType = EContainerType::Quartz_Cuvette_1cm;
	Sample.VolumeMl = 1.0;

	FString Error;
	StateMachine.LoadSample(Sample, Error);
	bool bStartedExpired = StateMachine.StartMeasurement(2.0, Error);
	TestFalse(TEXT("Measurement blocked when calibration expired"), bStartedExpired);

	// Creative Mode bypasses the lockout
	StateMachine.SetCreativeMode(true);
	bool bStartedCreative = StateMachine.StartMeasurement(2.0, Error);
	TestTrue(TEXT("Creative Mode allows measurement despite expired calibration"), bStartedCreative);
	StateMachine.TickMeasurement(2.0);
	StateMachine.CompleteProcessing(Error);
	StateMachine.SetCreativeMode(false);

	// Recalibrate with standard -> resets drift and allows normal measurement
	StateMachine.StartCalibration(TEXT("Holmium Oxide Standard"), Error);
	StateMachine.CompleteCalibration(TEXT("Lead Chemist"), TEXT("Holmium Oxide Standard"));

	TestNearlyEqual(TEXT("Drift reset to 0.0% after recalibration"), StateMachine.GetCalibration().GetEffectiveDriftPercent(), 0.0, 1.0e-5);
	TestFalse(TEXT("Calibration no longer expired"), StateMachine.GetCalibration().IsExpired());

	bool bStartedFresh = StateMachine.StartMeasurement(2.0, Error);
	TestTrue(TEXT("Measurement succeeds after recalibration"), bStartedFresh);

	return true;
}

/**
 * TC-ANALYTICAL-001-C: Physical sample preparation validation, container checks, volume thresholds, and solvent deuteration.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAnalyticalSamplePreparationValidationTest, "Labcraft.AnalyticalInstruments.State.SamplePreparationValidation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FAnalyticalSamplePreparationValidationTest::RunTest(const FString& Parameters)
{
	FString ErrorMsg;

	// Case 1: NMR volume below threshold (0.3 mL < 0.5 mL)
	{
		FAnalyticalSample Sample;
		Sample.ContainerType = EContainerType::NMR_Tube_5mm;
		Sample.Solvent = TEXT("CDCl3");
		Sample.VolumeMl = 0.3; // Below 0.5 mL

		EMatrixCompatibility Result = FSamplePreparationValidator::ValidateSample(Sample, EInstrumentFamily::H1_NMR, ErrorMsg);
		TestEqual(TEXT("Insufficient volume fails with VolumeBelowMinimum"), Result, EMatrixCompatibility::VolumeBelowMinimum);
	}

	// Case 2: NMR with non-deuterated solvent (CHCl3 instead of CDCl3)
	{
		FAnalyticalSample Sample;
		Sample.ContainerType = EContainerType::NMR_Tube_5mm;
		Sample.Solvent = TEXT("CHCl3"); // Non-deuterated
		Sample.VolumeMl = 0.6;

		EMatrixCompatibility Result = FSamplePreparationValidator::ValidateSample(Sample, EInstrumentFamily::H1_NMR, ErrorMsg);
		TestEqual(TEXT("Non-deuterated solvent fails with NonDeuteratedSolvent"), Result, EMatrixCompatibility::NonDeuteratedSolvent);
	}

	// Case 3: Container mismatch (Cuvette loaded into NMR spectrometer)
	{
		FAnalyticalSample Sample;
		Sample.ContainerType = EContainerType::Quartz_Cuvette_1cm;
		Sample.Solvent = TEXT("CDCl3");
		Sample.VolumeMl = 0.6;

		EMatrixCompatibility Result = FSamplePreparationValidator::ValidateSample(Sample, EInstrumentFamily::H1_NMR, ErrorMsg);
		TestEqual(TEXT("Wrong container fails with ContainerMismatch"), Result, EMatrixCompatibility::ContainerMismatch);
	}

	// Case 4: Perfectly prepared NMR sample
	{
		FAnalyticalSample Sample;
		Sample.ContainerType = EContainerType::NMR_Tube_5mm;
		Sample.Solvent = TEXT("DMSO-d6");
		Sample.VolumeMl = 0.65;

		EMatrixCompatibility Result = FSamplePreparationValidator::ValidateSample(Sample, EInstrumentFamily::H1_NMR, ErrorMsg);
		TestEqual(TEXT("Valid NMR sample passes validation"), Result, EMatrixCompatibility::Compatible);
	}

	// Case 5: UV-Vis with optically absorbing solvent below cutoff (Acetone at 254 nm)
	{
		FAnalyticalSample Sample;
		Sample.ContainerType = EContainerType::Quartz_Cuvette_1cm;
		Sample.Solvent = TEXT("Acetone");
		Sample.VolumeMl = 1.0;

		EMatrixCompatibility Result = FSamplePreparationValidator::ValidateSample(Sample, EInstrumentFamily::UV_Vis, ErrorMsg);
		TestEqual(TEXT("Acetone UV cutoff violation flags IncompatibleMatrix"), Result, EMatrixCompatibility::IncompatibleMatrix);
	}

	return true;
}

/**
 * TC-ANALYTICAL-001-D: Wear-and-tear degradation curve and 50-run maintenance interlock.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAnalyticalInstrumentMaintenanceWearTest, "Labcraft.AnalyticalInstruments.State.MaintenanceWearDegradation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FAnalyticalInstrumentMaintenanceWearTest::RunTest(const FString& Parameters)
{
	FInstrumentConfig Config;
	Config.Family = EInstrumentFamily::H1_NMR;
	FAnalyticalInstrumentStateMachine StateMachine(Config);

	// Fresh instrument: 0 runs, SNR multiplier = 1.0
	TestNearlyEqual(TEXT("Fresh instrument has 1.0 SNR multiplier"), StateMachine.GetSNRMultiplier(), 1.0, 1.0e-5);
	TestEqual(TEXT("Measurement count is 0"), StateMachine.GetContinuousMeasurementsCount(), 0);

	FAnalyticalSample Sample;
	Sample.SampleId = TEXT("Sample_Wear");
	Sample.ContainerType = EContainerType::NMR_Tube_5mm;
	Sample.Solvent = TEXT("CDCl3");
	Sample.VolumeMl = 0.6;

	FString Error;
	StateMachine.LoadSample(Sample, Error);

	// Simulate 25 continuous runs (50% of threshold) -> 20% SNR drop (multiplier = 0.80)
	for (int32 i = 0; i < 25; ++i)
	{
		StateMachine.StartMeasurement(0.1, Error);
		StateMachine.TickMeasurement(0.1);
		StateMachine.CompleteProcessing(Error);
	}

	TestEqual(TEXT("25 measurements recorded"), StateMachine.GetContinuousMeasurementsCount(), 25);
	TestNearlyEqual(TEXT("25 runs gives 0.80 SNR multiplier"), StateMachine.GetSNRMultiplier(), 0.80, 1.0e-5);

	// Simulate remaining 25 runs (50 total) -> 40% SNR drop (multiplier = 0.60) and MaintenanceRequired interlock
	for (int32 i = 0; i < 25; ++i)
	{
		StateMachine.StartMeasurement(0.1, Error);
		StateMachine.TickMeasurement(0.1);
		StateMachine.CompleteProcessing(Error);
	}

	TestEqual(TEXT("50 measurements recorded"), StateMachine.GetContinuousMeasurementsCount(), 50);
	TestNearlyEqual(TEXT("50 runs gives 0.60 SNR multiplier"), StateMachine.GetSNRMultiplier(), 0.60, 1.0e-5);
	TestEqual(TEXT("Instrument enters MaintenanceRequired state at 50 runs"), StateMachine.GetCurrentState(), EInstrumentState::MaintenanceRequired);

	// Subsequent runs are locked
	bool bStartedWhileMaintenance = StateMachine.StartMeasurement(0.1, Error);
	TestFalse(TEXT("Cannot start measurement while MaintenanceRequired"), bStartedWhileMaintenance);

	// Performing maintenance resets wear and clears lock
	StateMachine.PerformMaintenance();
	TestEqual(TEXT("Maintenance resets counter to 0"), StateMachine.GetContinuousMeasurementsCount(), 0);
	TestNearlyEqual(TEXT("SNR multiplier restored to 1.0"), StateMachine.GetSNRMultiplier(), 1.0, 1.0e-5);
	TestEqual(TEXT("Instrument returns to SampleLoaded after maintenance"), StateMachine.GetCurrentState(), EInstrumentState::SampleLoaded);

	return true;
}

/**
 * TC-ANALYTICAL-001-E: Autosampler FIFO queueing, priority reordering, and sample decay monitoring.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAnalyticalAutosamplerQueueTest, "Labcraft.AnalyticalInstruments.State.AutosamplerQueue",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FAnalyticalAutosamplerQueueTest::RunTest(const FString& Parameters)
{
	FAutosamplerQueue Queue;

	FAnalyticalSample SampleA;
	SampleA.SampleId = TEXT("Sample_A");
	SampleA.AliquotTimestampHours = 0.0;
	SampleA.MaxQueueTimeHours = 24.0;

	FAnalyticalSample SampleB;
	SampleB.SampleId = TEXT("Sample_B");
	SampleB.AliquotTimestampHours = 1.0;
	SampleB.MaxQueueTimeHours = 24.0;

	FAnalyticalSample SampleC;
	SampleC.SampleId = TEXT("Sample_C");
	SampleC.AliquotTimestampHours = 2.0;
	SampleC.MaxQueueTimeHours = 24.0;

	// Enqueue with different priorities: Sample A (Priority 1), Sample B (Priority 10), Sample C (Priority 5)
	Queue.Enqueue(SampleA, 1, 0.0);
	Queue.Enqueue(SampleB, 10, 1.0);
	Queue.Enqueue(SampleC, 5, 2.0);

	TestEqual(TEXT("Queue contains 3 items"), Queue.Num(), 3);

	// Dequeue should pop in priority order: Sample B (10) -> Sample C (5) -> Sample A (1)
	FAnalyticalSample PoppedSample;
	Queue.Dequeue(PoppedSample);
	TestEqual(TEXT("First popped is Sample B (Priority 10)"), PoppedSample.SampleId, FString(TEXT("Sample_B")));

	Queue.Dequeue(PoppedSample);
	TestEqual(TEXT("Second popped is Sample C (Priority 5)"), PoppedSample.SampleId, FString(TEXT("Sample_C")));

	Queue.Dequeue(PoppedSample);
	TestEqual(TEXT("Third popped is Sample A (Priority 1)"), PoppedSample.SampleId, FString(TEXT("Sample_A")));

	// Test sample decay timeout
	FAnalyticalSample ReactiveSample;
	ReactiveSample.SampleId = TEXT("Reactive_Ester");
	ReactiveSample.AliquotTimestampHours = 10.0;
	ReactiveSample.MaxQueueTimeHours = 12.0; // Degrades after 12 hours
	Queue.Enqueue(ReactiveSample, 0, 10.0);

	// Check at t = 20 hours (elapsed 10h < 12h) -> not degraded
	int32 DegradedCount = Queue.CheckAndFlagDegradation(20.0);
	TestEqual(TEXT("Not degraded at t = 20h"), DegradedCount, 0);

	// Check at t = 25 hours (elapsed 15h > 12h) -> degraded
	DegradedCount = Queue.CheckAndFlagDegradation(25.0);
	TestEqual(TEXT("Degraded count is 1 at t = 25h"), DegradedCount, 1);
	TestTrue(TEXT("Sample marked as degraded"), Queue.Items[0].Sample.bIsDegraded);

	return true;
}

#endif
