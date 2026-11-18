// Copyright Epic Games, Inc. All Rights Reserved.

#include "Analytical/NMRSpectrometerModel.h"
#include "Database/ChemicalDatabase.h"

double FNMRSpectrometerModel::CalculateEffectiveSNR(double BaseSNR, int32 ScanCount)
{
	const int32 ValidScans = FMath::Max(1, ScanCount);
	return BaseSNR * FMath::Sqrt(static_cast<double>(ValidScans));
}

double FNMRSpectrometerModel::CalculateLinewidthHz(double ShimQuality)
{
	// Nominal optimal resolution is 0.50 Hz.
	// Degraded shimming (0.0) broadens field distribution up to 3.50 Hz.
	const double ClampedQuality = FMath::Clamp(ShimQuality, 0.0, 1.0);
	return 0.50 + (3.0 * (1.0 - ClampedQuality));
}

TArray<FNMR1HPeak> FNMRSpectrometerModel::Predict1HPeaks(const FString& CompoundId)
{
	TArray<FNMR1HPeak> Peaks;
	const FString CleanId = CompoundId.TrimStartAndEnd().ToLower();

	// 1. Ethyl Acetate (CH3-COO-CH2-CH3)
	if (CleanId.Contains(TEXT("ethyl acetate")) || CleanId.Contains(TEXT("ethylacetate")) || CleanId.Equals(TEXT("8857")) || CleanId.Equals(TEXT("c4h8o2")))
	{
		// -CH2- quartet adjacent to ester oxygen (delta ~ 4.12 ppm, J = 7.1 Hz, 2H)
		Peaks.Add(FNMR1HPeak(4.12, 2.0, ENMRMultiplicity::Quartet, 7.1, 3, TEXT("Ester -CH2-")));

		// Acetate methyl singlet (delta ~ 2.05 ppm, 3H)
		Peaks.Add(FNMR1HPeak(2.05, 3.0, ENMRMultiplicity::Singlet, 0.0, 0, TEXT("Acetate -CH3")));

		// Ethyl methyl triplet (delta ~ 1.26 ppm, J = 7.1 Hz, 3H)
		Peaks.Add(FNMR1HPeak(1.26, 3.0, ENMRMultiplicity::Triplet, 7.1, 2, TEXT("Ethyl -CH3")));

		return Peaks;
	}

	// 2. Aspirin / Acetylsalicylic Acid (C9H8O4)
	if (CleanId.Contains(TEXT("aspirin")) || CleanId.Contains(TEXT("acetylsalicylic")) || CleanId.Equals(TEXT("2244")) || CleanId.Equals(TEXT("c9h8o4")))
	{
		// Carboxylic acid -COOH (delta ~ 11.20 ppm, 1H broad)
		Peaks.Add(FNMR1HPeak(11.20, 1.0, ENMRMultiplicity::BroadSinglet, 0.0, 0, TEXT("Carboxylic -COOH")));

		// Aromatic C6-H ortho to carboxyl (delta ~ 8.12 ppm, d, J = 7.9 Hz, 1H)
		Peaks.Add(FNMR1HPeak(8.12, 1.0, ENMRMultiplicity::Doublet, 7.9, 1, TEXT("Aromatic C6-H")));

		// Aromatic C4-H para to acetoxy (delta ~ 7.62 ppm, t, J = 7.7 Hz, 1H)
		Peaks.Add(FNMR1HPeak(7.62, 1.0, ENMRMultiplicity::Triplet, 7.7, 2, TEXT("Aromatic C4-H")));

		// Aromatic C5-H meta to acetoxy (delta ~ 7.34 ppm, t, J = 7.6 Hz, 1H)
		Peaks.Add(FNMR1HPeak(7.34, 1.0, ENMRMultiplicity::Triplet, 7.6, 2, TEXT("Aromatic C5-H")));

		// Aromatic C3-H ortho to acetoxy (delta ~ 7.13 ppm, d, J = 8.1 Hz, 1H)
		Peaks.Add(FNMR1HPeak(7.13, 1.0, ENMRMultiplicity::Doublet, 8.1, 1, TEXT("Aromatic C3-H")));

		// Acetyl -CH3 singlet (delta ~ 2.35 ppm, 3H)
		Peaks.Add(FNMR1HPeak(2.35, 3.0, ENMRMultiplicity::Singlet, 0.0, 0, TEXT("Acetyl -CH3")));

		return Peaks;
	}

	// 3. Ethanol (CH3-CH2-OH)
	if (CleanId.Contains(TEXT("ethanol")) || CleanId.Equals(TEXT("702")) || CleanId.Equals(TEXT("c2h6o")))
	{
		// -CH2- quartet (delta ~ 3.69 ppm, J = 7.0 Hz, 2H)
		Peaks.Add(FNMR1HPeak(3.69, 2.0, ENMRMultiplicity::Quartet, 7.0, 3, TEXT("-CH2-")));

		// -OH broad singlet (delta ~ 2.60 ppm, 1H)
		Peaks.Add(FNMR1HPeak(2.60, 1.0, ENMRMultiplicity::BroadSinglet, 0.0, 0, TEXT("-OH")));

		// -CH3 triplet (delta ~ 1.22 ppm, J = 7.0 Hz, 3H)
		Peaks.Add(FNMR1HPeak(1.22, 3.0, ENMRMultiplicity::Triplet, 7.0, 2, TEXT("-CH3")));

		return Peaks;
	}

	// 4. Acetone (CH3-CO-CH3)
	if (CleanId.Contains(TEXT("acetone")) || CleanId.Equals(TEXT("180")) || CleanId.Equals(TEXT("c3h6o")))
	{
		Peaks.Add(FNMR1HPeak(2.17, 6.0, ENMRMultiplicity::Singlet, 0.0, 0, TEXT("Methyl -CH3 (symmetric)")));
		return Peaks;
	}

	// 5. Toluene (C6H5-CH3)
	if (CleanId.Contains(TEXT("toluene")) || CleanId.Equals(TEXT("1140")) || CleanId.Equals(TEXT("c7h8")))
	{
		Peaks.Add(FNMR1HPeak(7.20, 5.0, ENMRMultiplicity::Multiplet, 7.5, 2, TEXT("Aromatic Protons")));
		Peaks.Add(FNMR1HPeak(2.36, 3.0, ENMRMultiplicity::Singlet, 0.0, 0, TEXT("Benzylic -CH3")));
		return Peaks;
	}

	// Generic fallback from Chemical Database if available
	const FChemicalReactivityRecord* Record = FChemicalDatabase::Get().FindCompound(CompoundId);
	if (Record)
	{
		if (Record->CanonicalSMILES.Contains(TEXT("c1ccccc1")) || Record->CanonicalSMILES.Contains(TEXT("C1=CC=CC=C1")))
		{
			Peaks.Add(FNMR1HPeak(7.30, 4.0, ENMRMultiplicity::Multiplet, 7.5, 2, TEXT("Aromatic Ring Protons")));
		}
		if (Record->CanonicalSMILES.Contains(TEXT("C(=O)O")))
		{
			Peaks.Add(FNMR1HPeak(11.0, 1.0, ENMRMultiplicity::BroadSinglet, 0.0, 0, TEXT("Carboxyl Proton")));
		}
		Peaks.Add(FNMR1HPeak(1.30, 3.0, ENMRMultiplicity::Singlet, 0.0, 0, TEXT("Aliphatic Protons")));
	}
	else
	{
		// Default generic resonance signal
		Peaks.Add(FNMR1HPeak(1.50, 1.0, ENMRMultiplicity::Singlet, 0.0, 0, TEXT("Generic Proton")));
	}

	return Peaks;
}

TArray<FNMR13CPeak> FNMRSpectrometerModel::Predict13CPeaks(const FString& CompoundId)
{
	TArray<FNMR13CPeak> Peaks;
	const FString CleanId = CompoundId.TrimStartAndEnd().ToLower();

	// 1. Ethyl Acetate
	if (CleanId.Contains(TEXT("ethyl acetate")) || CleanId.Contains(TEXT("ethylacetate")) || CleanId.Equals(TEXT("8857")) || CleanId.Equals(TEXT("c4h8o2")))
	{
		Peaks.Add(FNMR13CPeak(171.2, TEXT("C=O (Ester Carbonyl)"), 0));
		Peaks.Add(FNMR13CPeak(60.5, TEXT("CH2 (Ester Methylene)"), 2));
		Peaks.Add(FNMR13CPeak(20.8, TEXT("CH3 (Acetate Methyl)"), 3));
		Peaks.Add(FNMR13CPeak(14.2, TEXT("CH3 (Ethyl Methyl)"), 3));
		return Peaks;
	}

	// 2. Aspirin
	if (CleanId.Contains(TEXT("aspirin")) || CleanId.Contains(TEXT("acetylsalicylic")) || CleanId.Equals(TEXT("2244")) || CleanId.Equals(TEXT("c9h8o4")))
	{
		Peaks.Add(FNMR13CPeak(170.0, TEXT("C=O (Carboxyl)"), 0));
		Peaks.Add(FNMR13CPeak(169.5, TEXT("C=O (Ester)"), 0));
		Peaks.Add(FNMR13CPeak(151.2, TEXT("C_Quat (Aromatic C2-O)"), 0));
		Peaks.Add(FNMR13CPeak(134.8, TEXT("CH (Aromatic C4)"), 1));
		Peaks.Add(FNMR13CPeak(132.5, TEXT("CH (Aromatic C6)"), 1));
		Peaks.Add(FNMR13CPeak(126.1, TEXT("CH (Aromatic C5)"), 1));
		Peaks.Add(FNMR13CPeak(124.0, TEXT("CH (Aromatic C3)"), 1));
		Peaks.Add(FNMR13CPeak(122.2, TEXT("C_Quat (Aromatic C1-COOH)"), 0));
		Peaks.Add(FNMR13CPeak(21.0, TEXT("CH3 (Acetyl)"), 3));
		return Peaks;
	}

	// Default generic fallback
	Peaks.Add(FNMR13CPeak(30.0, TEXT("CH3"), 3));
	return Peaks;
}

TArray<FHSQCCrossPeak> FNMRSpectrometerModel::GenerateHSQCCrossPeaks(const FString& CompoundId)
{
	TArray<FHSQCCrossPeak> CrossPeaks;
	const FString CleanId = CompoundId.TrimStartAndEnd().ToLower();

	// 1. Ethyl Acetate (Correlations where attached protons > 0; quaternary carbonyl has no HSQC cross-peak!)
	if (CleanId.Contains(TEXT("ethyl acetate")) || CleanId.Contains(TEXT("ethylacetate")) || CleanId.Equals(TEXT("8857")) || CleanId.Equals(TEXT("c4h8o2")))
	{
		// Ester CH2: 1H at 4.12 ppm, 13C at 60.5 ppm. Phase = -1 for CH2 in edited HSQC.
		CrossPeaks.Add(FHSQCCrossPeak(4.12, 60.5, 1.0, -1, TEXT("Ester -CH2-")));

		// Acetate CH3: 1H at 2.05 ppm, 13C at 20.8 ppm. Phase = +1 for CH3.
		CrossPeaks.Add(FHSQCCrossPeak(2.05, 20.8, 1.0, 1, TEXT("Acetate -CH3")));

		// Ethyl CH3: 1H at 1.26 ppm, 13C at 14.2 ppm. Phase = +1 for CH3.
		CrossPeaks.Add(FHSQCCrossPeak(1.26, 14.2, 1.0, 1, TEXT("Ethyl -CH3")));

		return CrossPeaks;
	}

	// 2. Aspirin (Correlations for protonated carbons)
	if (CleanId.Contains(TEXT("aspirin")) || CleanId.Contains(TEXT("acetylsalicylic")) || CleanId.Equals(TEXT("2244")) || CleanId.Equals(TEXT("c9h8o4")))
	{
		CrossPeaks.Add(FHSQCCrossPeak(8.12, 132.5, 1.0, 1, TEXT("Aromatic C6-H")));
		CrossPeaks.Add(FHSQCCrossPeak(7.62, 134.8, 1.0, 1, TEXT("Aromatic C4-H")));
		CrossPeaks.Add(FHSQCCrossPeak(7.34, 126.1, 1.0, 1, TEXT("Aromatic C5-H")));
		CrossPeaks.Add(FHSQCCrossPeak(7.13, 124.0, 1.0, 1, TEXT("Aromatic C3-H")));
		CrossPeaks.Add(FHSQCCrossPeak(2.35, 21.0, 1.0, 1, TEXT("Acetyl -CH3")));
		return CrossPeaks;
	}

	return CrossPeaks;
}

void FNMRSpectrometerModel::Synthesize1DCurve(
	const TArray<FNMR1HPeak>& Peaks,
	int32 ScanCount,
	double ShimQuality,
	double NominalFreqMHz,
	int32 NumPoints,
	float MinPpm,
	float MaxPpm,
	TArray<float>& OutPpmAxis,
	TArray<float>& OutIntensityCurve)
{
	OutPpmAxis.SetNumUninitialized(NumPoints);
	OutIntensityCurve.SetNumZeroed(NumPoints);

	if (NumPoints <= 1)
	{
		return;
	}

	// NMR convention: High chemical shift (e.g. 14.0 ppm) on the left, TMS (0.0 ppm) on the right.
	const float PpmStep = (MaxPpm - MinPpm) / static_cast<float>(NumPoints - 1);
	for (int32 i = 0; i < NumPoints; ++i)
	{
		OutPpmAxis[i] = MaxPpm - (i * PpmStep);
	}

	// Linewidth in ppm: Gamma = nu_1/2 / FreqMHz
	const double LinewidthHz = CalculateLinewidthHz(ShimQuality);
	const double GammaPpm = LinewidthHz / NominalFreqMHz;
	const double HalfGammaSq = (GammaPpm * 0.5) * (GammaPpm * 0.5);

	// Accumulate Lorentzian signals for each peak and its multiplet components
	for (const FNMR1HPeak& Peak : Peaks)
	{
		// J-coupling frequency shift in ppm
		const double JInPpm = Peak.JCouplingHz / NominalFreqMHz;

		// Calculate multiplet sub-peak relative positions and binomial Pascal intensities
		TArray<double> SubPeakOffsets;
		TArray<double> SubPeakWeights;

		switch (Peak.Multiplicity)
		{
		case ENMRMultiplicity::Doublet:
			SubPeakOffsets = { -0.5 * JInPpm, 0.5 * JInPpm };
			SubPeakWeights = { 0.5, 0.5 };
			break;

		case ENMRMultiplicity::Triplet:
			SubPeakOffsets = { -1.0 * JInPpm, 0.0, 1.0 * JInPpm };
			SubPeakWeights = { 0.25, 0.50, 0.25 };
			break;

		case ENMRMultiplicity::Quartet:
			SubPeakOffsets = { -1.5 * JInPpm, -0.5 * JInPpm, 0.5 * JInPpm, 1.5 * JInPpm };
			SubPeakWeights = { 0.125, 0.375, 0.375, 0.125 };
			break;

		case ENMRMultiplicity::Quintet:
			SubPeakOffsets = { -2.0 * JInPpm, -1.0 * JInPpm, 0.0, 1.0 * JInPpm, 2.0 * JInPpm };
			SubPeakWeights = { 0.0625, 0.25, 0.375, 0.25, 0.0625 };
			break;

		case ENMRMultiplicity::BroadSinglet:
		case ENMRMultiplicity::Singlet:
		default:
			SubPeakOffsets = { 0.0 };
			SubPeakWeights = { 1.0 };
			break;
		}

		for (int32 s = 0; s < SubPeakOffsets.Num(); ++s)
		{
			const double SubCenterPpm = Peak.ChemicalShiftPpm + SubPeakOffsets[s];
			const double PeakAmplitude = Peak.Integral * SubPeakWeights[s];

			// Effective width for broad singlets (e.g. carboxylic or OH)
			const double EffectiveHalfGammaSq = (Peak.Multiplicity == ENMRMultiplicity::BroadSinglet)
				? (GammaPpm * 3.0) * (GammaPpm * 3.0)
				: HalfGammaSq;

			for (int32 i = 0; i < NumPoints; ++i)
			{
				const double Delta = OutPpmAxis[i] - SubCenterPpm;
				const double Lorentzian = (EffectiveHalfGammaSq) / (Delta * Delta + EffectiveHalfGammaSq);
				OutIntensityCurve[i] += static_cast<float>(PeakAmplitude * Lorentzian);
			}
		}
	}

	// Add Gaussian thermal noise floor scaling with 1 / sqrt(N)
	const double NoiseRMS = 0.08 / FMath::Sqrt(static_cast<double>(FMath::Max(1, ScanCount)));
	for (int32 i = 0; i < NumPoints; ++i)
	{
		// Deterministic pseudo-random Box-Muller generator for automation determinism
		const double U1 = FMath::Clamp(FMath::Frac(FMath::Sin(i * 12.9898 + 78.233) * 43758.5453), 1.0e-6, 0.999999);
		const double U2 = FMath::Clamp(FMath::Frac(FMath::Cos(i * 4.898 + 33.123) * 23421.631), 0.0, 1.0);
		const double Z0 = FMath::Sqrt(-2.0 * FMath::Loge(U1)) * FMath::Cos(2.0 * PI * U2);

		OutIntensityCurve[i] += static_cast<float>(Z0 * NoiseRMS);
	}
}

FNMR1DSpectrum FNMRSpectrometerModel::Simulate1DSpectrum(
	const FString& CompoundId,
	int32 ScanCount,
	double ShimQuality,
	double NominalFreqMHz,
	int32 NumPoints,
	float MinPpm,
	float MaxPpm)
{
	FNMR1DSpectrum Spectrum;
	Spectrum.CompoundId = CompoundId;
	Spectrum.NominalFrequencyMHz = NominalFreqMHz;
	Spectrum.ScanCount = ScanCount;
	Spectrum.ShimQuality = ShimQuality;
	Spectrum.LinewidthHz = CalculateLinewidthHz(ShimQuality);
	Spectrum.EffectiveSNR = CalculateEffectiveSNR(5.0, ScanCount);
	Spectrum.BaselineNoiseRMS = 0.08 / FMath::Sqrt(static_cast<double>(FMath::Max(1, ScanCount)));

	Spectrum.Peaks = Predict1HPeaks(CompoundId);

	Synthesize1DCurve(
		Spectrum.Peaks,
		ScanCount,
		ShimQuality,
		NominalFreqMHz,
		NumPoints,
		MinPpm,
		MaxPpm,
		Spectrum.PpmAxis,
		Spectrum.IntensityCurve);

	return Spectrum;
}
