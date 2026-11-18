// Copyright Epic Games, Inc. All Rights Reserved.

#include "Analytical/SamplePreparationValidator.h"

bool FSamplePreparationValidator::IsSolventDeuterated(const FString& Solvent)
{
	const FString CleanSolvent = Solvent.TrimStartAndEnd();
	return CleanSolvent.Equals(TEXT("CDCl3"), ESearchCase::IgnoreCase) ||
	       CleanSolvent.Equals(TEXT("DMSO-d6"), ESearchCase::IgnoreCase) ||
	       CleanSolvent.Equals(TEXT("CD3OD"), ESearchCase::IgnoreCase) ||
	       CleanSolvent.Equals(TEXT("D2O"), ESearchCase::IgnoreCase) ||
	       CleanSolvent.Equals(TEXT("CD3CN"), ESearchCase::IgnoreCase) ||
	       CleanSolvent.Equals(TEXT("C6D6"), ESearchCase::IgnoreCase) ||
	       CleanSolvent.Equals(TEXT("Acetone-d6"), ESearchCase::IgnoreCase) ||
	       CleanSolvent.Equals(TEXT("Toluene-d8"), ESearchCase::IgnoreCase) ||
	       CleanSolvent.Equals(TEXT("THF-d8"), ESearchCase::IgnoreCase);
}

bool FSamplePreparationValidator::IsContainerCompatible(EContainerType Container, EInstrumentFamily Family)
{
	switch (Family)
	{
	case EInstrumentFamily::H1_NMR:
	case EInstrumentFamily::C13_NMR:
		return Container == EContainerType::NMR_Tube_5mm || Container == EContainerType::NMR_Tube_10mm;

	case EInstrumentFamily::UV_Vis:
		return Container == EContainerType::Quartz_Cuvette_1cm || Container == EContainerType::Glass_Cuvette_1cm;

	case EInstrumentFamily::FTIR:
	case EInstrumentFamily::Raman:
		return Container == EContainerType::Quartz_Cuvette_1cm || Container == EContainerType::Glass_Cuvette_1cm;

	case EInstrumentFamily::GC_MS:
		return Container == EContainerType::GC_Vial_Septum;

	case EInstrumentFamily::LC_MS:
	case EInstrumentFamily::HPLC:
		return Container == EContainerType::HPLC_Vial || Container == EContainerType::GC_Vial_Septum;

	case EInstrumentFamily::XRD_Powder:
	case EInstrumentFamily::ICP_MS:
		return true;

	default:
		return false;
	}
}

double FSamplePreparationValidator::GetMinimumVolumeMl(EInstrumentFamily Family)
{
	switch (Family)
	{
	case EInstrumentFamily::H1_NMR:
	case EInstrumentFamily::C13_NMR:
		return 0.50; // 5mm tube standard fill depth

	case EInstrumentFamily::UV_Vis:
		return 0.80; // Standard 1cm cuvette optical beam height

	case EInstrumentFamily::GC_MS:
	case EInstrumentFamily::HPLC:
	case EInstrumentFamily::LC_MS:
		return 0.10; // Autosampler needle reach

	default:
		return 0.05;
	}
}

bool FSamplePreparationValidator::IsSolventOpticallyTransparent(const FString& Solvent, double WavelengthNm)
{
	const FString CleanSolvent = Solvent.TrimStartAndEnd().ToLower();

	// Acetone cutoff ~330 nm
	if (CleanSolvent.Contains(TEXT("acetone")) && WavelengthNm < 330.0)
	{
		return false;
	}
	// Chloroform cutoff ~245 nm
	if (CleanSolvent.Contains(TEXT("chloroform")) && WavelengthNm < 245.0)
	{
		return false;
	}
	// Toluene cutoff ~285 nm
	if (CleanSolvent.Contains(TEXT("toluene")) && WavelengthNm < 285.0)
	{
		return false;
	}

	return true;
}

EMatrixCompatibility FSamplePreparationValidator::ValidateSample(
	const FAnalyticalSample& Sample,
	EInstrumentFamily Family,
	FString& OutErrorMessage)
{
	// 1. Container verification
	if (!IsContainerCompatible(Sample.ContainerType, Family))
	{
		OutErrorMessage = FString::Printf(TEXT("Container mismatch: Instrument requires a dedicated container standard."));
		return EMatrixCompatibility::ContainerMismatch;
	}

	// 2. Minimum volume verification
	const double MinVolume = GetMinimumVolumeMl(Family);
	if (Sample.VolumeMl < MinVolume)
	{
		OutErrorMessage = FString::Printf(TEXT("Volume below minimum threshold: Sample has %.2f mL; %.2f mL required."), Sample.VolumeMl, MinVolume);
		return EMatrixCompatibility::VolumeBelowMinimum;
	}

	// 3. NMR Deuterated solvent verification
	if (Family == EInstrumentFamily::H1_NMR || Family == EInstrumentFamily::C13_NMR)
	{
		if (!IsSolventDeuterated(Sample.Solvent))
		{
			OutErrorMessage = FString::Printf(TEXT("Non-deuterated solvent detected (%s): Superconducting spectrometer requires deuterated solvent for frequency lock."), *Sample.Solvent);
			return EMatrixCompatibility::NonDeuteratedSolvent;
		}
	}

	// 4. Optical solvent UV-cutoff verification
	if (Family == EInstrumentFamily::UV_Vis)
	{
		if (!IsSolventOpticallyTransparent(Sample.Solvent, 254.0))
		{
			OutErrorMessage = FString::Printf(TEXT("Solvent optical absorbance cutoff violation: %s absorbs strongly at target wavelength."), *Sample.Solvent);
			return EMatrixCompatibility::IncompatibleMatrix;
		}
	}

	OutErrorMessage = TEXT("Sample preparation validated. Ready for acquisition.");
	return EMatrixCompatibility::Compatible;
}
