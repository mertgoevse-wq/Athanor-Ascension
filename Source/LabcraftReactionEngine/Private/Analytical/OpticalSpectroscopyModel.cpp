// Copyright Epic Games, Inc. All Rights Reserved.

#include "Analytical/OpticalSpectroscopyModel.h"

double FOpticalSpectroscopyModel::CalculateBeerLambertAbsorbance(double MolarAbsorptivity, double ConcentrationM, double PathLengthCm)
{
	return MolarAbsorptivity * ConcentrationM * PathLengthCm;
}

bool FOpticalSpectroscopyModel::IsDetectorSaturated(double Absorbance)
{
	return Absorbance > 2.50;
}

FUVVisSpectrum FOpticalSpectroscopyModel::SimulateUVVisSpectrum(
	const FString& CompoundId,
	double ConcentrationM,
	double PathLengthCm,
	int32 NumPoints)
{
	FUVVisSpectrum Spectrum;
	Spectrum.CompoundId = CompoundId;
	Spectrum.ConcentrationM = ConcentrationM;
	Spectrum.PathLengthCm = PathLengthCm;
	Spectrum.WavelengthsNm.SetNumUninitialized(NumPoints);
	Spectrum.AbsorbanceCurve.SetNumZeroed(NumPoints);

	if (NumPoints <= 1)
	{
		return Spectrum;
	}

	const float MinWavelength = 200.0f;
	const float MaxWavelength = 800.0f;
	const float StepNm = (MaxWavelength - MinWavelength) / static_cast<float>(NumPoints - 1);

	for (int32 i = 0; i < NumPoints; ++i)
	{
		Spectrum.WavelengthsNm[i] = MinWavelength + (i * StepNm);
	}

	// Determine electronic absorption bands based on analyte identity
	TArray<FUVVisBand> Bands;
	const FString CleanId = CompoundId.TrimStartAndEnd().ToLower();

	if (CleanId.Contains(TEXT("aspirin")) || CleanId.Contains(TEXT("acetylsalicylic")) || CleanId.Equals(TEXT("2244")) || CleanId.Equals(TEXT("c9h8o4")))
	{
		// Primary aromatic band (pi -> pi*) at 226 nm (epsilon ~ 8,500)
		Bands.Add(FUVVisBand(226.0, 8500.0, 16.0, TEXT("Aromatic pi -> pi*")));
		// Conjugated salicylic band (pi -> pi*) at 276 nm (epsilon ~ 1,100)
		Bands.Add(FUVVisBand(276.0, 1100.0, 22.0, TEXT("Carboxyl-conjugated pi -> pi*")));
	}
	else if (CleanId.Contains(TEXT("high_extinction_standard")) || CleanId.Contains(TEXT("standard_dye")) || CleanId.Contains(TEXT("dye")))
	{
		// High molar absorptivity test standard (epsilon = 50,000 M^-1 cm^-1 at 254 nm)
		Bands.Add(FUVVisBand(254.0, 50000.0, 25.0, TEXT("Chromophore pi -> pi*")));
	}
	else if (CleanId.Contains(TEXT("ethyl acetate")) || CleanId.Contains(TEXT("ethylacetate")) || CleanId.Equals(TEXT("8857")))
	{
		// Ester weak n -> pi* transition in deep UV (208 nm, epsilon ~ 60)
		Bands.Add(FUVVisBand(208.0, 60.0, 12.0, TEXT("Carbonyl n -> pi*")));
	}
	else
	{
		// Generic organic chromophore
		Bands.Add(FUVVisBand(254.0, 12000.0, 20.0, TEXT("Generic Chromophore")));
	}

	// Compute theoretical Beer-Lambert absorbance A(lambda) = l * sum(epsilon_i(lambda) * c)
	double MaxTheoreticalA = 0.0;
	double MaxMeasuredA = 0.0;

	for (int32 i = 0; i < NumPoints; ++i)
	{
		const double Wavelength = Spectrum.WavelengthsNm[i];
		double TotalEpsilonAtWavelength = 0.0;

		for (const FUVVisBand& Band : Bands)
		{
			const double Delta = Wavelength - Band.LambdaMaxNm;
			const double Gaussian = FMath::Exp(-(Delta * Delta) / (2.0 * Band.BandwidthNm * Band.BandwidthNm));
			TotalEpsilonAtWavelength += Band.MolarAbsorptivity * Gaussian;
		}

		const double TheoreticalA = CalculateBeerLambertAbsorbance(TotalEpsilonAtWavelength, ConcentrationM, PathLengthCm);
		if (TheoreticalA > MaxTheoreticalA)
		{
			MaxTheoreticalA = TheoreticalA;
		}

		// Photodiode linear detector saturation clamps at A = 2.50
		double MeasuredA = TheoreticalA;
		if (TheoreticalA > 2.50)
		{
			MeasuredA = 2.50; // Saturation flat-topping
			Spectrum.bIsSaturated = true;
		}

		if (MeasuredA > MaxMeasuredA)
		{
			MaxMeasuredA = MeasuredA;
		}

		// Add subtle baseline noise (~0.002 RMS)
		const double Noise = (FMath::Frac(FMath::Sin(i * 14.123) * 43758.5453) - 0.5) * 0.003;
		Spectrum.AbsorbanceCurve[i] = static_cast<float>(FMath::Max(0.0, MeasuredA + Noise));
	}

	Spectrum.TheoreticalMaxAbsorbance = MaxTheoreticalA;
	Spectrum.MeasuredPeakAbsorbance = MaxMeasuredA;

	if (Spectrum.bIsSaturated)
	{
		Spectrum.QualityFlags |= static_cast<uint8>(EOpticalQualityFlags::Saturated);
	}
	if (MaxMeasuredA < 0.05)
	{
		Spectrum.QualityFlags |= static_cast<uint8>(EOpticalQualityFlags::LowAbsorbance);
	}

	return Spectrum;
}

FFTIRSpectrum FOpticalSpectroscopyModel::SimulateFTIRSpectrum(
	const FString& CompoundId,
	double ConcentrationScale,
	int32 NumPoints)
{
	FFTIRSpectrum Spectrum;
	Spectrum.CompoundId = CompoundId;
	Spectrum.WavenumberAxis.SetNumUninitialized(NumPoints);
	Spectrum.TransmittanceCurve.SetNumZeroed(NumPoints);

	if (NumPoints <= 1)
	{
		return Spectrum;
	}

	// FTIR standard convention: High wavenumber (4000 cm^-1) on the left, 400 cm^-1 on the right.
	const float MaxWavenumber = 4000.0f;
	const float MinWavenumber = 400.0f;
	const float StepCm1 = (MaxWavenumber - MinWavenumber) / static_cast<float>(NumPoints - 1);

	for (int32 i = 0; i < NumPoints; ++i)
	{
		Spectrum.WavenumberAxis[i] = MaxWavenumber - (i * StepCm1);
	}

	const FString CleanId = CompoundId.TrimStartAndEnd().ToLower();

	// 1. Aspirin / Acetylsalicylic Acid
	if (CleanId.Contains(TEXT("aspirin")) || CleanId.Contains(TEXT("acetylsalicylic")) || CleanId.Equals(TEXT("2244")) || CleanId.Equals(TEXT("c9h8o4")))
	{
		// Ester carbonyl C=O stretch (1750 cm^-1, sharp, strong)
		Spectrum.Bands.Add(FFTIRBand(1750.0, 1.30, 22.0, TEXT("Ester Carbonyl C=O")));

		// Carboxylic acid C=O stretch (1685 cm^-1, sharp, strong)
		Spectrum.Bands.Add(FFTIRBand(1685.0, 1.15, 25.0, TEXT("Carboxylic Acid C=O")));

		// Aromatic ring C=C breathing (1605 cm^-1, medium)
		Spectrum.Bands.Add(FFTIRBand(1605.0, 0.65, 18.0, TEXT("Aromatic C=C")));

		// Aromatic ring C=C stretch (1485 cm^-1, medium)
		Spectrum.Bands.Add(FFTIRBand(1485.0, 0.55, 16.0, TEXT("Aromatic C=C")));

		// Broad carboxylic O-H envelope (2500 - 3300 cm^-1, very broad)
		Spectrum.Bands.Add(FFTIRBand(2900.0, 0.85, 450.0, TEXT("Carboxylic Acid O-H (broad envelope)")));

		// Aromatic C-H stretch (3070 cm^-1, sharp)
		Spectrum.Bands.Add(FFTIRBand(3070.0, 0.35, 20.0, TEXT("Aromatic C-H")));

		// Ester C-O stretch (1185 cm^-1, strong)
		Spectrum.Bands.Add(FFTIRBand(1185.0, 0.95, 28.0, TEXT("Ester C-O")));
	}
	// 2. Ethyl Acetate
	else if (CleanId.Contains(TEXT("ethyl acetate")) || CleanId.Contains(TEXT("ethylacetate")) || CleanId.Equals(TEXT("8857")) || CleanId.Equals(TEXT("c4h8o2")))
	{
		// Aliphatic C-H stretch (2985 cm^-1, medium)
		Spectrum.Bands.Add(FFTIRBand(2985.0, 0.65, 25.0, TEXT("Aliphatic C-H")));

		// Ester carbonyl C=O stretch (1738 cm^-1, very strong, sharp)
		Spectrum.Bands.Add(FFTIRBand(1738.0, 1.45, 22.0, TEXT("Ester Carbonyl C=O")));

		// C-H bending (1372 cm^-1, acetate methyl)
		Spectrum.Bands.Add(FFTIRBand(1372.0, 0.55, 20.0, TEXT("Acetate -CH3 Bend")));

		// Ester C-O-C asymmetric stretch (1240 cm^-1, very strong)
		Spectrum.Bands.Add(FFTIRBand(1240.0, 1.35, 30.0, TEXT("Ester C-O-C")));
	}
	// 3. Ethanol
	else if (CleanId.Contains(TEXT("ethanol")) || CleanId.Equals(TEXT("702")) || CleanId.Equals(TEXT("c2h6o")))
	{
		// Broad hydrogen-bonded O-H stretch (3330 cm^-1)
		Spectrum.Bands.Add(FFTIRBand(3330.0, 1.25, 240.0, TEXT("Hydroxyl O-H (broad)")));

		// Aliphatic C-H stretch (2970 cm^-1)
		Spectrum.Bands.Add(FFTIRBand(2970.0, 0.70, 30.0, TEXT("Aliphatic C-H")));

		// C-O primary alcohol stretch (1050 cm^-1)
		Spectrum.Bands.Add(FFTIRBand(1050.0, 1.10, 28.0, TEXT("Alcohol C-O")));
	}
	else
	{
		// Generic functional group
		Spectrum.Bands.Add(FFTIRBand(1715.0, 1.0, 25.0, TEXT("Carbonyl C=O")));
		Spectrum.Bands.Add(FFTIRBand(2950.0, 0.6, 30.0, TEXT("C-H Stretch")));
	}

	// Synthesize transmittance curve T(nu) = 100 * 10^(-A(nu))
	for (int32 i = 0; i < NumPoints; ++i)
	{
		const double Nu = Spectrum.WavenumberAxis[i];
		double TotalAbsorbance = 0.0;

		for (const FFTIRBand& Band : Spectrum.Bands)
		{
			const double Delta = Nu - Band.WavenumberCm1;
			const double HalfFWHM = Band.FWHMCm1 * 0.5;
			const double Lorentzian = (HalfFWHM * HalfFWHM) / (Delta * Delta + HalfFWHM * HalfFWHM);
			TotalAbsorbance += Band.AbsorbanceDepth * Lorentzian;
		}

		// Transmittance percentage: 100% baseline with absorption dips
		const double TransmittancePct = 100.0 * FMath::Pow(10.0, -TotalAbsorbance * ConcentrationScale);

		// Minor thermal baseline detector noise
		const double Noise = (FMath::Frac(FMath::Sin(i * 11.789) * 23421.631) - 0.5) * 0.4;
		Spectrum.TransmittanceCurve[i] = static_cast<float>(FMath::Clamp(TransmittancePct + Noise, 0.0, 100.0));
	}

	return Spectrum;
}

TArray<FRamanBand> FOpticalSpectroscopyModel::PredictRamanBands(const FString& CompoundId)
{
	TArray<FRamanBand> Bands;
	const FString CleanId = CompoundId.TrimStartAndEnd().ToLower();

	if (CleanId.Contains(TEXT("aspirin")) || CleanId.Contains(TEXT("acetylsalicylic")))
	{
		// Symmetric aromatic ring breathing mode (very strong in Raman, weak in IR)
		Bands.Add(FRamanBand(1048.0, 1.40, 12.0, TEXT("Aromatic Ring Breathing")));
		// Aromatic C=C symmetric stretch (1606 cm^-1)
		Bands.Add(FRamanBand(1606.0, 1.20, 15.0, TEXT("Aromatic C=C Symmetric")));
		// Carbonyl stretch (1750 cm^-1, moderate in Raman)
		Bands.Add(FRamanBand(1750.0, 0.45, 18.0, TEXT("Ester C=O")));
	}
	else
	{
		Bands.Add(FRamanBand(1000.0, 1.0, 15.0, TEXT("Symmetric Skeletal Mode")));
	}

	return Bands;
}
