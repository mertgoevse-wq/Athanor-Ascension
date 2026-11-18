// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Analytical/AnalyticalInstrumentTypes.h"

/**
 * State machine managing lifecycle, calibration drift, preconditions, and maintenance degradation.
 */
class LABCRAFTREACTIONENGINE_API FAnalyticalInstrumentStateMachine
{
public:
	FAnalyticalInstrumentStateMachine(const FInstrumentConfig& InConfig = FInstrumentConfig());

	/**
	 * Returns current operating state.
	 */
	EInstrumentState GetCurrentState() const { return CurrentState; }

	/**
	 * Returns true if a sample is currently inside the chamber.
	 */
	bool HasLoadedSample() const { return LoadedSample.IsSet(); }

	/**
	 * Returns copy of currently loaded sample if present.
	 */
	const TOptional<FAnalyticalSample>& GetLoadedSample() const { return LoadedSample; }

	/**
	 * Returns mutable calibration state.
	 */
	FInstrumentCalibration& GetCalibration() { return Calibration; }
	const FInstrumentCalibration& GetCalibration() const { return Calibration; }

	/**
	 * Sets creative mode override (bypasses calibration lockouts).
	 */
	void SetCreativeMode(bool bEnable) { bCreativeMode = bEnable; }
	bool IsCreativeMode() const { return bCreativeMode; }

	/**
	 * Returns effective SNR multiplier based on wear and tear (1.0 down to 0.6).
	 */
	double GetSNRMultiplier() const;

	/**
	 * Returns continuous measurement counter.
	 */
	int32 GetContinuousMeasurementsCount() const { return ContinuousMeasurementsCount; }

	/**
	 * Checks if transition to target state is legally permissible.
	 */
	bool CanTransitionTo(EInstrumentState TargetState, FString& OutReason) const;

	/**
	 * Executes a state transition if valid.
	 */
	bool TransitionTo(EInstrumentState TargetState, FString& OutReason);

	/**
	 * Loads a sample into the instrument chamber (transitions Idle -> SampleLoaded).
	 */
	bool LoadSample(const FAnalyticalSample& Sample, FString& OutError);

	/**
	 * Ejects the loaded sample (transitions SampleLoaded/ErrorInterrupted -> Idle).
	 */
	bool EjectSample(FAnalyticalSample& OutSample, FString& OutError);

	/**
	 * Begins calibration routine (transitions Idle or SampleLoaded -> Calibrating).
	 */
	bool StartCalibration(const FString& StandardName, FString& OutError);

	/**
	 * Completes calibration, resetting drift to zero (transitions Calibrating -> Idle).
	 */
	bool CompleteCalibration(const FString& CalibratedBy, const FString& StandardName);

	/**
	 * Starts analytical measurement run (transitions SampleLoaded -> Measuring).
	 */
	bool StartMeasurement(double DurationSeconds, FString& OutError);

	/**
	 * Advances measurement clock. If duration is reached, transitions Measuring -> Processing.
	 */
	void TickMeasurement(double DeltaSeconds);

	/**
	 * Completes data processing (transitions Processing -> SampleLoaded).
	 */
	bool CompleteProcessing(FString& OutError);

	/**
	 * Triggers emergency stop or power interruption (transitions active state -> ErrorInterrupted).
	 * Loaded sample is preserved in the chamber.
	 */
	bool Interrupt(const FString& Reason);

	/**
	 * Performs routine maintenance, resetting the continuous measurement wear counter.
	 */
	bool PerformMaintenance();

	/**
	 * Advances ambient simulation time, accumulating baseline drift.
	 */
	void AdvanceSimulationTimeHours(double DeltaHours);

private:
	FInstrumentConfig Config;
	FInstrumentCalibration Calibration;
	EInstrumentState CurrentState;
	EInstrumentState PreviousState;

	TOptional<FAnalyticalSample> LoadedSample;

	int32 ContinuousMeasurementsCount;
	int32 MaxContinuousMeasurements;

	double ActiveMeasurementTimeElapsed;
	double ActiveMeasurementTimeTotal;

	bool bCreativeMode;
	FString LastInterruptReason;
};
