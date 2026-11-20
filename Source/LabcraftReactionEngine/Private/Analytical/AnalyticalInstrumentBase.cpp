// Copyright Epic Games, Inc. All Rights Reserved.

#include "Analytical/AnalyticalInstrumentBase.h"
#include "Analytical/AnalyticalInstrumentTypes.h"
#include "Thermodynamics/ThermodynamicTypes.h"
#include "Database/ChemicalDatabase.h"
#include "Thermodynamics/SpectralHeuristics.h"
#include "Thermodynamics/AnalyticalTypes.h"

FAnalyticalInstrumentBase::FAnalyticalInstrumentBase(const FInstrumentConfig& InConfig)
	: Config(InConfig)
	, Calibration(InConfig.Calibration)
{
}

bool FAnalyticalInstrumentBase::MeetsSkillRequirement(EInstrumentTier PlayerSkillTier) const
{
	return (int32)PlayerSkillTier >= (int32)Config.RequiredSkillTier;
}

void FAnalyticalInstrumentBase::AdvanceCalibrationHours(double Hours)
{
	Calibration.HoursSinceCalibration += Hours;
}

void FAnalyticalInstrumentBase::Recalibrate(const FString& CalibratedBy, const FString& Standard)
{
	Calibration.CalibratedBy = CalibratedBy;
	Calibration.CalibrationStandard = Standard;
	Calibration.HoursSinceCalibration = 0.0;
	Calibration.InitialDrift = 0.5; // Reset to factory default drift
}

FBlueprintChemicalSpectrumData GenerateSpectrumForInstrument(
	EInstrumentFamily Family,
	const FString& CompoundId,
	double FieldFrequencyMHz,
	const FString& Solvent)
{
	ESpectrumType SpectrumType = ESpectrumType::H1_NMR;

	switch (Family)
	{
	case EInstrumentFamily::UV_Vis:
		SpectrumType = ESpectrumType::UV_Vis;
		break;
	case EInstrumentFamily::FTIR:
		SpectrumType = ESpectrumType::FTIR;
		break;
	case EInstrumentFamily::H1_NMR:
		SpectrumType = ESpectrumType::H1_NMR;
		break;
	case EInstrumentFamily::C13_NMR:
		SpectrumType = ESpectrumType::C13_NMR;
		break;
	case EInstrumentFamily::GC_MS:
		SpectrumType = ESpectrumType::EI_MS;
		break;
	case EInstrumentFamily::LC_MS:
		SpectrumType = ESpectrumType::ESI_MS;
		break;
	case EInstrumentFamily::Raman:
		SpectrumType = ESpectrumType::Raman;
		break;
	default:
		// Fallback to 1H-NMR if family unsupported
		break;
	}

	FChemicalSpectrumData PlainSpectrum;
	switch (SpectrumType)
	{
	case ESpectrumType::UV_Vis:
		PlainSpectrum = FSpectralHeuristics::GenerateUVVisSpectrum(CompoundId, FieldFrequencyMHz, Solvent);
		break;
	case ESpectrumType::FTIR:
		PlainSpectrum = FSpectralHeuristics::GenerateFTIRSpectrum(CompoundId, FieldFrequencyMHz, Solvent);
		break;
	case ESpectrumType::H1_NMR:
		PlainSpectrum = FSpectralHeuristics::GenerateH1NMRSpectrum(CompoundId, FieldFrequencyMHz, Solvent);
		break;
	case ESpectrumType::C13_NMR:
		PlainSpectrum = FSpectralHeuristics::GenerateC13NMRSpectrum(CompoundId, FieldFrequencyMHz, Solvent);
		break;
	case ESpectrumType::EI_MS:
		PlainSpectrum = FSpectralHeuristics::GenerateEIMSSpectrum(CompoundId, FieldFrequencyMHz, Solvent);
		break;
	case ESpectrumType::ESI_MS:
		PlainSpectrum = FSpectralHeuristics::GenerateESIMSSpectrum(CompoundId, FieldFrequencyMHz, Solvent);
		break;
	case ESpectrumType::Raman:
		PlainSpectrum = FSpectralHeuristics::GenerateRamanSpectrum(CompoundId, FieldFrequencyMHz, Solvent);
		break;
	default:
		PlainSpectrum = FSpectralHeuristics::GenerateH1NMRSpectrum(CompoundId, FieldFrequencyMHz, Solvent);
		break;
	}

	return PlainSpectrum.ToBlueprintType();
}