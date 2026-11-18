// Copyright Epic Games, Inc. All Rights Reserved.

#include "Analytical/AnalyticalInstrumentState.h"

FAnalyticalInstrumentStateMachine::FAnalyticalInstrumentStateMachine(const FInstrumentConfig& InConfig)
	: Config(InConfig)
	, Calibration(InConfig.Calibration)
	, CurrentState(EInstrumentState::Idle)
	, PreviousState(EInstrumentState::Idle)
	, ContinuousMeasurementsCount(0)
	, MaxContinuousMeasurements(50)
	, ActiveMeasurementTimeElapsed(0.0)
	, ActiveMeasurementTimeTotal(0.0)
	, bCreativeMode(false)
{
}

double FAnalyticalInstrumentStateMachine::GetSNRMultiplier() const
{
	// At 0 runs: 1.0. At 50 runs: degrades by 40% down to 0.60
	const double WearFactor = FMath::Clamp(static_cast<double>(ContinuousMeasurementsCount) / static_cast<double>(MaxContinuousMeasurements), 0.0, 1.0);
	return 1.0 - (0.40 * WearFactor);
}

bool FAnalyticalInstrumentStateMachine::CanTransitionTo(EInstrumentState TargetState, FString& OutReason) const
{
	if (TargetState == CurrentState)
	{
		return true;
	}

	switch (CurrentState)
	{
	case EInstrumentState::Idle:
		if (TargetState == EInstrumentState::SampleLoaded)
		{
			if (!LoadedSample.IsSet())
			{
				OutReason = TEXT("Cannot enter SampleLoaded state without inserting a valid sample container.");
				return false;
			}
			return true;
		}
		if (TargetState == EInstrumentState::Calibrating)
		{
			return true;
		}
		if (TargetState == EInstrumentState::MaintenanceRequired || TargetState == EInstrumentState::ErrorInterrupted)
		{
			return true;
		}
		OutReason = TEXT("From Idle, instrument must first load a sample or begin calibration before measuring.");
		return false;

	case EInstrumentState::SampleLoaded:
		if (TargetState == EInstrumentState::Idle)
		{
			return true; // Eject sample
		}
		if (TargetState == EInstrumentState::Measuring)
		{
			if (ContinuousMeasurementsCount >= MaxContinuousMeasurements)
			{
				OutReason = TEXT("Maintenance required. Maximum measurement threshold reached (50 runs).");
				return false;
			}
			if (Calibration.IsExpired(bCreativeMode))
			{
				OutReason = TEXT("Instrument calibration expired. Drift exceeds allowed tolerance threshold.");
				return false;
			}
			return true;
		}
		if (TargetState == EInstrumentState::Calibrating)
		{
			return true;
		}
		if (TargetState == EInstrumentState::ErrorInterrupted || TargetState == EInstrumentState::CalibrationExpired)
		{
			return true;
		}
		OutReason = TEXT("Invalid transition from SampleLoaded.");
		return false;

	case EInstrumentState::Calibrating:
		if (TargetState == EInstrumentState::Idle || TargetState == EInstrumentState::SampleLoaded || TargetState == EInstrumentState::ErrorInterrupted)
		{
			return true;
		}
		OutReason = TEXT("Instrument is currently calibrating.");
		return false;

	case EInstrumentState::Measuring:
		if (TargetState == EInstrumentState::Processing || TargetState == EInstrumentState::ErrorInterrupted)
		{
			return true;
		}
		OutReason = TEXT("Instrument is currently acquiring raw measurement data.");
		return false;

	case EInstrumentState::Processing:
		if (TargetState == EInstrumentState::SampleLoaded || TargetState == EInstrumentState::MaintenanceRequired || TargetState == EInstrumentState::ErrorInterrupted)
		{
			return true;
		}
		OutReason = TEXT("Instrument is processing spectrum Fourier transforms.");
		return false;

	case EInstrumentState::CalibrationExpired:
		if (TargetState == EInstrumentState::Calibrating || TargetState == EInstrumentState::Idle || TargetState == EInstrumentState::SampleLoaded)
		{
			return true;
		}
		OutReason = TEXT("Calibration expired. Must perform recalibration standard run.");
		return false;

	case EInstrumentState::ErrorInterrupted:
		if (TargetState == EInstrumentState::Idle || TargetState == EInstrumentState::SampleLoaded || TargetState == EInstrumentState::Calibrating)
		{
			return true;
		}
		OutReason = TEXT("Instrument in Error/Interrupted state. Reset or eject sample before continuing.");
		return false;

	case EInstrumentState::MaintenanceRequired:
		if (TargetState == EInstrumentState::Idle || TargetState == EInstrumentState::SampleLoaded)
		{
			if (ContinuousMeasurementsCount >= MaxContinuousMeasurements)
			{
				OutReason = TEXT("Cannot exit MaintenanceRequired until maintenance cycle is executed.");
				return false;
			}
			return true;
		}
		OutReason = TEXT("Instrument locked in MaintenanceRequired state.");
		return false;

	default:
		break;
	}

	return false;
}

bool FAnalyticalInstrumentStateMachine::TransitionTo(EInstrumentState TargetState, FString& OutReason)
{
	if (!CanTransitionTo(TargetState, OutReason))
	{
		return false;
	}

	PreviousState = CurrentState;
	CurrentState = TargetState;
	return true;
}

bool FAnalyticalInstrumentStateMachine::LoadSample(const FAnalyticalSample& Sample, FString& OutError)
{
	if (CurrentState != EInstrumentState::Idle && CurrentState != EInstrumentState::CalibrationExpired)
	{
		OutError = TEXT("Cannot load sample: instrument chamber is not Idle.");
		return false;
	}

	LoadedSample = Sample;
	return TransitionTo(EInstrumentState::SampleLoaded, OutError);
}

bool FAnalyticalInstrumentStateMachine::EjectSample(FAnalyticalSample& OutSample, FString& OutError)
{
	if (!LoadedSample.IsSet())
	{
		OutError = TEXT("Cannot eject sample: chamber is empty.");
		return false;
	}

	if (CurrentState == EInstrumentState::Measuring || CurrentState == EInstrumentState::Processing)
	{
		OutError = TEXT("Cannot eject sample during active data acquisition or processing.");
		return false;
	}

	OutSample = LoadedSample.GetValue();
	LoadedSample.Reset();

	if (ContinuousMeasurementsCount >= MaxContinuousMeasurements)
	{
		CurrentState = EInstrumentState::MaintenanceRequired;
		return true;
	}

	if (Calibration.IsExpired(bCreativeMode))
	{
		CurrentState = EInstrumentState::CalibrationExpired;
		return true;
	}

	CurrentState = EInstrumentState::Idle;
	return true;
}

bool FAnalyticalInstrumentStateMachine::StartCalibration(const FString& StandardName, FString& OutError)
{
	if (!TransitionTo(EInstrumentState::Calibrating, OutError))
	{
		return false;
	}
	return true;
}

bool FAnalyticalInstrumentStateMachine::CompleteCalibration(const FString& CalibratedBy, const FString& StandardName)
{
	Calibration.Reset(CalibratedBy, StandardName);
	CurrentState = LoadedSample.IsSet() ? EInstrumentState::SampleLoaded : EInstrumentState::Idle;
	return true;
}

bool FAnalyticalInstrumentStateMachine::StartMeasurement(double DurationSeconds, FString& OutError)
{
	if (!LoadedSample.IsSet())
	{
		OutError = TEXT("No sample loaded in instrument chamber.");
		return false;
	}

	if (!TransitionTo(EInstrumentState::Measuring, OutError))
	{
		return false;
	}

	ActiveMeasurementTimeElapsed = 0.0;
	ActiveMeasurementTimeTotal = DurationSeconds;
	return true;
}

void FAnalyticalInstrumentStateMachine::TickMeasurement(double DeltaSeconds)
{
	if (CurrentState != EInstrumentState::Measuring)
	{
		return;
	}

	ActiveMeasurementTimeElapsed += DeltaSeconds;
	if (ActiveMeasurementTimeElapsed >= ActiveMeasurementTimeTotal)
	{
		FString Reason;
		TransitionTo(EInstrumentState::Processing, Reason);
	}
}

bool FAnalyticalInstrumentStateMachine::CompleteProcessing(FString& OutError)
{
	if (CurrentState != EInstrumentState::Processing)
	{
		OutError = TEXT("Instrument is not in Processing state.");
		return false;
	}

	ContinuousMeasurementsCount++;

	if (ContinuousMeasurementsCount >= MaxContinuousMeasurements)
	{
		CurrentState = EInstrumentState::MaintenanceRequired;
		return true;
	}

	if (Calibration.IsExpired(bCreativeMode))
	{
		CurrentState = EInstrumentState::CalibrationExpired;
		return true;
	}

	CurrentState = EInstrumentState::SampleLoaded;
	return true;
}

bool FAnalyticalInstrumentStateMachine::Interrupt(const FString& Reason)
{
	PreviousState = CurrentState;
	CurrentState = EInstrumentState::ErrorInterrupted;
	LastInterruptReason = Reason;
	// Notice: LoadedSample is intentionally retained so no player materials are destroyed
	return true;
}

bool FAnalyticalInstrumentStateMachine::PerformMaintenance()
{
	ContinuousMeasurementsCount = 0;
	CurrentState = LoadedSample.IsSet() ? EInstrumentState::SampleLoaded : EInstrumentState::Idle;
	return true;
}

void FAnalyticalInstrumentStateMachine::AdvanceSimulationTimeHours(double DeltaHours)
{
	Calibration.HoursSinceCalibration += DeltaHours;

	if (Calibration.IsExpired(bCreativeMode) && CurrentState == EInstrumentState::Idle)
	{
		CurrentState = EInstrumentState::CalibrationExpired;
	}
}
