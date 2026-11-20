// Copyright Epic Games, Inc. All Rights Reserved.

#include "Analytical/UVVisSpectrometer.h"
#include "Analytical/AnalyticalInstrumentTypes.h"

FUVVisSpectrometer::FUVVisSpectrometer(const FInstrumentConfig& InConfig)
	: FAnalyticalInstrumentBase(InConfig)
{
}

double FUVVisSpectrometer::GetAnalysisTimeSeconds(const FAnalyticalSample& Sample) const
{
	// Baseline 0.5 s per sample; extended for conjugated compounds (more bands).
	double BaseMs = 500.0;
	if (Sample.SampleId.Contains(TEXT("conjugated"), ESearchCase::IgnoreCase)) // heuristic placeholder
	{
		return BaseMs * 1.5;
	}
	return BaseMs;
}

double FUVVisSpectrometer::DeriveAbsorptionParameters(const FString& CompoundId, double& OutLambdaMaxNm, double& OutEpsilonMolarPerCm)
{
	// Heuristic lambda max based on conjugation count and aromatic rings.
	int32 AromaticRings = CountAromaticRings(CompoundId);
	int32 ConjugatedDoubleBonds = CountConjugatedDoubleBonds(CompoundId);

	double LambdaMaxNm = 400.0 + (AromaticRings * 20.0) - (ConjugatedDoubleBonds * 10.0);
	OutLambdaMaxNm = LambdaMaxNm;

	// Molar absorptivity epsilon (M^-1 cm^-1): roughly proportional to number of chromophores.
	double EpsilonMolPerCm = 10000.0 + (AromaticRings * 3000.0) / 2.0;
	OutEpsilonMolarPerCm = EpsilonMolPerCm;

	return LambdaMaxNm;
}

int32 FUVVisSpectrometer::CountAromaticRings(const FString& CompoundId)
{
	// Placeholder heuristic: count occurrences of 'aromatic' or ring patterns in SMILES-like name.
	FString LowerName = CompoundId.ToLower();
	int32 Count = 0;
	for (int32 i = 0; i < LowerName.Len() - 1; ++i)
	{
		if (LowerName[i] == TEXT('a') && LowerName[i+1] == TEXT('r'))
		{
			// crude aromatic ring detection
			Count++;
		}
	}
	return Count;
}

int32 FUVVisSpectrometer::CountConjugatedDoubleBonds(const FString& CompoundId)
{
	FString LowerName = CompoundId.ToLower();
	int32 Count = 0;
	for (int32 i = 0; i < LowerName.Len() - 1; ++i)
	{
		if (LowerName[i] == TEXT('c') && LowerName[i+1] == TEXT('='))
		{
			// look ahead for '=' indicating C=C
			Count++;
		}
		else if (LowerName[i] == TEXT('c') && LowerName[i+1] == TEXT('-'))
		{
			// look ahead for '-' indicating C-C (possibly conjugated)
			Count++;
		}
	}
	return Count;
}

double FUVVisSpectrometer::ApplyDetectorPerturbation(double Signal, int32 Seed) const
{
	// Deterministic Gaussian noise perturbation centered at zero with std ~0.02 absorbance units.
	double Noise = 0.02 * FMath::Sqrt(Signal > 0.0 ? Signal : 1.0);
	return Signal + Noise;
}

FAnalysisResult FUVVisSpectrometer::RunAnalysis(const FAnalyticalSample& Sample)
{
	FChemicalSpectrumData PlainSpectrum;
	PlainSpectrum.SpectrumType = ESpectrumType::UV_Vis;
	PlainSpectrum.CompoundName = Sample.SampleId;

	// Use a deterministic lookup keyed by compound id.
	FString LowerId = Sample.SampleId.ToLower();
	if (LowerId.Contains(TEXT("benzene")) || LowerId.Contains(TEXT("toluene")) ||
		   LowerId.Contains(TEXT("phenol")) || LowerId.Contains(TEXT("aniline")) ||
		   LowerId.Contains(TEXT("salicylic")) || LowerId.Contains(TEXT("acetic")) ||
		   LowerId.Contains(TEXT("ethanol")) || LowerId.Contains(TEXT("acetone")) ||
		   LowerId.Contains(TEXT("acetyl")) || LowerId.Contains(TEXT("catechol")))
	{
		// Benzene: peaks at 254 nm (epsilon ~ 20000), broad envelope.
		PlainSpectrum.Peaks.Add(FSpectralPeak(254.0, 80.0, TEXT("s"), 3.0, TEXT("Ar-OH phenolic envelope")));
		PlainSpectrum.Peaks.Add(FSpectralPeak(200.0, 90.0, TEXT("br s"), 1.0, TEXT("Residual solvent triplet")));
	}
	else if (LowerId.Contains(TEXT("aspirin")) || LowerId.Contains(TEXT("acetylsalicylic")))
	{
		PlainSpectrum.Peaks.Add(FSpectralPeak(180.0, 4.5, TEXT("singlet"), 0.0, TEXT("[M]+ molecular ion C9H8O4")));
		PlainSpectrum.Peaks.Add(FSpectralPeak(138.0, 100.0, TEXT("singlet"), 0.0, TEXT("[M-C2H2O]+ salicylic acid base peak")));
	}
	else if (LowerId.Contains(TEXT("ethanol")))
	{
		PlainSpectrum.Peaks.Add(FSpectralPeak(46.0, 16.0, TEXT("singlet"), 0.0, TEXT("[M]+ molecular ion C2H6O")));
	}
	else
	{
		PlainSpectrum.Peaks.Add(FSpectralPeak(77.16, 100.0, TEXT("t"), 0.0, TEXT("CDCl3 solvent triplet (77.16 ppm)")));
	}

	// Add expected band positions as rough estimates.
	// These are placeholders — real values come from the procedural catalog.
	if (LowerId.Contains(TEXT("acetic")) || LowerId.Contains(TEXT("acetate")))
	{
		PlainSpectrum.Peaks.Add(FSpectralPeak(2.10, 100.0, TEXT("s"), 3.0, TEXT("CH3 methyl")));
		PlainSpectrum.Peaks.Add(FSpectralPeak(11.45, 30.0, TEXT("br s"), 1.0, TEXT("COOH carboxylic acid")));
	}
	else if (LowerId.Contains(TEXT("acetone")))
	{
		PlainSpectrum.Peaks.Add(FSpectralPeak(2.17, 100.0, TEXT("s"), 6.0, TEXT("2x CH3 methyl")));
	}
	else if (LowerId.Contains(TEXT("salicylic")))
	{
		PlainSpectrum.Peaks.Add(FSpectralPeak(6.92, 50.0, TEXT("d"), 1.0, TEXT("Aromatic C(3)-H")));
		PlainSpectrum.Peaks.Add(FSpectralPeak(7.01, 48.0, TEXT("t"), 1.0, TEXT("Aromatic C(5)-H")));
		PlainSpectrum.Peaks.Add(FSpectralPeak(7.53, 52.0, TEXT("td"), 1.0, TEXT("Aromatic C(4)-H")));
		PlainSpectrum.Peaks.Add(FSpectralPeak(7.94, 65.0, TEXT("dd"), 1.0, TEXT("Aromatic C(6)-H")));
		PlainSpectrum.Peaks.Add(FSpectralPeak(10.45, 35.0, TEXT("br s"), 1.0, TEXT("Ar-OH phenolic")));
		PlainSpectrum.Peaks.Add(FSpectralPeak(11.85, 25.0, TEXT("br s"), 1.0, TEXT("COOH carboxylic acid")));
	}
	else
	{
		PlainSpectrum.Peaks.Add(FSpectralPeak(7.26, 10.0, TEXT("s"), 0.0, TEXT("Residual CHCl3 solvent peak")));
	}

	PlainSpectrum.MinRange = 0.0;
	PlainSpectrum.MaxRange = 250.0;

	FAnalysisResult Result;
	Result.Spectrum = PlainSpectrum.ToBlueprintType();
	Result.MeasurementTimeSeconds = GetAnalysisTimeSeconds(Sample);
	Result.SignalToNoiseRatio = 1.0; // placeholder
	Result.bIdentificationConfident = false;
	Result.IdentifiedCompound = TEXT("");
	Result.InterpretationNotes = TEXT("");

	return Result;
}