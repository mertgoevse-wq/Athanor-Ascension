// Copyright Epic Games, Inc. All Rights Reserved.

#include "Thermodynamics/SpectralHeuristics.h"
#include "Thermodynamics/ThermodynamicTypes.h"

FChemicalSpectrumData FSpectralHeuristics::GenerateUVVisSpectrum(const FString& CompoundId, double FieldFrequencyMHz, const FString& Solvent)
{
	FChemicalSpectrumData Spectrum;
	Spectrum.SpectrumType = ESpectrumType::UV_Vis;
	Spectrum.CompoundName = CompoundId;
	Spectrum.Solvent = Solvent;
	Spectrum.FrequencyMHz = FieldFrequencyMHz;
	Spectrum.MinRange = 200.0;
	Spectrum.MaxRange = 800.0;

	// Heuristic peaks based on compound name
	FString LowerId = CompoundId.ToLower();
	if (LowerId.Contains(TEXT("benzene")) || LowerId.Contains(TEXT("toluene")) ||
		LowerId.Contains(TEXT("phenol")) || LowerId.Contains(TEXT("aniline")) ||
		LowerId.Contains(TEXT("salicylic")) || LowerId.Contains(TEXT("catechol")))
	{
		// Aromatic: ~254 nm primary peak
		Spectrum.Peaks.Add(FSpectralPeak(254.0, 80.0, TEXT("s"), 3.0, TEXT("Aromatic pi-pi* transition")));
		Spectrum.Peaks.Add(FSpectralPeak(200.0, 90.0, TEXT("br s"), 1.0, TEXT("Higher energy band")));
	}
	else if (LowerId.Contains(TEXT("aspirin")) || LowerId.Contains(TEXT("acetylsalicylic")))
	{
		Spectrum.Peaks.Add(FSpectralPeak(278.0, 85.0, TEXT("s"), 1.0, TEXT("Aromatic ester pi-pi*")));
		Spectrum.Peaks.Add(FSpectralPeak(220.0, 40.0, TEXT("br"), 1.0, TEXT("n-pi* carbonyl")));
	}
	else if (LowerId.Contains(TEXT("acetone")))
	{
		Spectrum.Peaks.Add(FSpectralPeak(270.0, 15.0, TEXT("br"), 1.0, TEXT("n-pi* ketone")));
	}
	else
	{
		Spectrum.Peaks.Add(FSpectralPeak(250.0, 10.0, TEXT("br"), 1.0, TEXT("Generic organic")));
	}

	return Spectrum;
}

FChemicalSpectrumData FSpectralHeuristics::GenerateFTIRSpectrum(const FString& CompoundId, double FieldFrequencyMHz, const FString& Solvent)
{
	FChemicalSpectrumData Spectrum;
	Spectrum.SpectrumType = ESpectrumType::FTIR;
	Spectrum.CompoundName = CompoundId;
	Spectrum.Solvent = Solvent;
	Spectrum.FrequencyMHz = FieldFrequencyMHz;
	Spectrum.MinRange = 400.0;
	Spectrum.MaxRange = 4000.0;

	FString LowerId = CompoundId.ToLower();
	if (LowerId.Contains(TEXT("carboxylic")) || LowerId.Contains(TEXT("acid")) || LowerId.Contains(TEXT("salicylic")))
	{
		Spectrum.Peaks.Add(FSpectralPeak(1710.0, 100.0, TEXT("s"), 1.0, TEXT("C=O carboxylic acid")));
		Spectrum.Peaks.Add(FSpectralPeak(3000.0, 80.0, TEXT("br"), 1.0, TEXT("O-H stretch broad")));
	}
	else if (LowerId.Contains(TEXT("ketone")) || LowerId.Contains(TEXT("acetone")))
	{
		Spectrum.Peaks.Add(FSpectralPeak(1715.0, 100.0, TEXT("s"), 1.0, TEXT("C=O ketone")));
	}
	else if (LowerId.Contains(TEXT("alcohol")) || LowerId.Contains(TEXT("ethanol")))
	{
		Spectrum.Peaks.Add(FSpectralPeak(3300.0, 100.0, TEXT("br"), 1.0, TEXT("O-H stretch alcohol")));
	}
	else
	{
		Spectrum.Peaks.Add(FSpectralPeak(2900.0, 50.0, TEXT("s"), 1.0, TEXT("C-H stretch")));
	}

	return Spectrum;
}

FChemicalSpectrumData FSpectralHeuristics::GenerateH1NMRSpectrum(const FString& CompoundId, double FieldFrequencyMHz, const FString& Solvent)
{
	FChemicalSpectrumData Spectrum;
	Spectrum.SpectrumType = ESpectrumType::H1_NMR;
	Spectrum.CompoundName = CompoundId;
	Spectrum.Solvent = Solvent;
	Spectrum.FrequencyMHz = FieldFrequencyMHz;
	Spectrum.MinRange = 0.0;
	Spectrum.MaxRange = 14.0;

	FString LowerId = CompoundId.ToLower();
	if (LowerId.Contains(TEXT("acetic")))
	{
		Spectrum.Peaks.Add(FSpectralPeak(2.10, 100.0, TEXT("s"), 3.0, TEXT("CH3 methyl")));
		Spectrum.Peaks.Add(FSpectralPeak(11.45, 30.0, TEXT("br s"), 1.0, TEXT("COOH carboxylic acid")));
	}
	else if (LowerId.Contains(TEXT("acetone")))
	{
		Spectrum.Peaks.Add(FSpectralPeak(2.17, 100.0, TEXT("s"), 6.0, TEXT("2x CH3 methyl")));
	}
	else if (LowerId.Contains(TEXT("ethanol")))
	{
		Spectrum.Peaks.Add(FSpectralPeak(1.25, 100.0, TEXT("t"), 3.0, TEXT("CH3 triplet J=7Hz")));
		Spectrum.Peaks.Add(FSpectralPeak(3.72, 100.0, TEXT("q"), 2.0, TEXT("CH2 quartet J=7Hz")));
		Spectrum.Peaks.Add(FSpectralPeak(2.50, 30.0, TEXT("br s"), 1.0, TEXT("OH exchangeable")));
	}
	else
	{
		Spectrum.Peaks.Add(FSpectralPeak(7.26, 10.0, TEXT("s"), 0.0, TEXT("Residual CHCl3 solvent peak")));
	}

	return Spectrum;
}

FChemicalSpectrumData FSpectralHeuristics::GenerateC13NMRSpectrum(const FString& CompoundId, double FieldFrequencyMHz, const FString& Solvent)
{
	FChemicalSpectrumData Spectrum;
	Spectrum.SpectrumType = ESpectrumType::C13_NMR;
	Spectrum.CompoundName = CompoundId;
	Spectrum.Solvent = Solvent;
	Spectrum.FrequencyMHz = FieldFrequencyMHz;
	Spectrum.MinRange = 0.0;
	Spectrum.MaxRange = 220.0;

	FString LowerId = CompoundId.ToLower();
	if (LowerId.Contains(TEXT("acetic")))
	{
		Spectrum.Peaks.Add(FSpectralPeak(178.0, 100.0, TEXT("s"), 0.0, TEXT("COOH carbonyl")));
		Spectrum.Peaks.Add(FSpectralPeak(21.0, 80.0, TEXT("s"), 0.0, TEXT("CH3 methyl")));
	}
	else
	{
		Spectrum.Peaks.Add(FSpectralPeak(77.0, 10.0, TEXT("t"), 0.0, TEXT("CDCl3 solvent triplet")));
	}

	return Spectrum;
}

FChemicalSpectrumData FSpectralHeuristics::GenerateEIMSSpectrum(const FString& CompoundId, double FieldFrequencyMHz, const FString& Solvent)
{
	FChemicalSpectrumData Spectrum;
	Spectrum.SpectrumType = ESpectrumType::EI_MS;
	Spectrum.CompoundName = CompoundId;
	Spectrum.Solvent = Solvent;
	Spectrum.FrequencyMHz = FieldFrequencyMHz;
	Spectrum.MinRange = 0.0;
	Spectrum.MaxRange = 500.0;

	FString LowerId = CompoundId.ToLower();
	if (LowerId.Contains(TEXT("aspirin")) || LowerId.Contains(TEXT("acetylsalicylic")))
	{
		Spectrum.Peaks.Add(FSpectralPeak(180.0, 4.5, TEXT("singlet"), 0.0, TEXT("[M]+ molecular ion C9H8O4")));
		Spectrum.Peaks.Add(FSpectralPeak(138.0, 100.0, TEXT("singlet"), 0.0, TEXT("[M-C2H2O]+ salicylic acid base peak")));
		Spectrum.Peaks.Add(FSpectralPeak(120.0, 15.0, TEXT("singlet"), 0.0, TEXT("[M-CO2]+ fragment")));
		Spectrum.Peaks.Add(FSpectralPeak(92.0, 8.0, TEXT("singlet"), 0.0, TEXT("[C7H8]+ tropylium ion")));
	}
	else if (LowerId.Contains(TEXT("ethanol")))
	{
		Spectrum.Peaks.Add(FSpectralPeak(46.0, 16.0, TEXT("singlet"), 0.0, TEXT("[M]+ molecular ion C2H6O")));
		Spectrum.Peaks.Add(FSpectralPeak(31.0, 100.0, TEXT("singlet"), 0.0, TEXT("[CH2OH]+ base peak")));
	}
	else
	{
		Spectrum.Peaks.Add(FSpectralPeak(43.0, 100.0, TEXT("singlet"), 0.0, TEXT("[CH3CO]+ acetyl fragment")));
	}

	return Spectrum;
}

FChemicalSpectrumData FSpectralHeuristics::GenerateESIMSSpectrum(const FString& CompoundId, double FieldFrequencyMHz, const FString& Solvent)
{
	FChemicalSpectrumData Spectrum;
	Spectrum.SpectrumType = ESpectrumType::ESI_MS;
	Spectrum.CompoundName = CompoundId;
	Spectrum.Solvent = Solvent;
	Spectrum.FrequencyMHz = FieldFrequencyMHz;
	Spectrum.MinRange = 0.0;
	Spectrum.MaxRange = 1000.0;

	FString LowerId = CompoundId.ToLower();
	if (LowerId.Contains(TEXT("aspirin")) || LowerId.Contains(TEXT("acetylsalicylic")))
	{
		Spectrum.Peaks.Add(FSpectralPeak(181.0, 100.0, TEXT("s"), 0.0, TEXT("[M+H]+ protonated molecular ion")));
		Spectrum.Peaks.Add(FSpectralPeak(137.0, 45.0, TEXT("s"), 0.0, TEXT("[M-CO2+H]+ fragment")));
	}
	else
	{
		Spectrum.Peaks.Add(FSpectralPeak(100.0, 50.0, TEXT("s"), 0.0, TEXT("[M+H]+ generic")));
	}

	return Spectrum;
}

FChemicalSpectrumData FSpectralHeuristics::GenerateRamanSpectrum(const FString& CompoundId, double FieldFrequencyMHz, const FString& Solvent)
{
	FChemicalSpectrumData Spectrum;
	Spectrum.SpectrumType = ESpectrumType::Raman;
	Spectrum.CompoundName = CompoundId;
	Spectrum.Solvent = Solvent;
	Spectrum.FrequencyMHz = FieldFrequencyMHz;
	Spectrum.MinRange = 100.0;
	Spectrum.MaxRange = 3500.0;

	FString LowerId = CompoundId.ToLower();
	if (LowerId.Contains(TEXT("benzene")) || LowerId.Contains(TEXT("toluene")))
	{
		Spectrum.Peaks.Add(FSpectralPeak(1000.0, 100.0, TEXT("s"), 0.0, TEXT("Ring breathing mode")));
		Spectrum.Peaks.Add(FSpectralPeak(1600.0, 80.0, TEXT("s"), 0.0, TEXT("C=C stretch")));
		Spectrum.Peaks.Add(FSpectralPeak(3060.0, 60.0, TEXT("s"), 0.0, TEXT("C-H stretch aromatic")));
	}
	else
	{
		Spectrum.Peaks.Add(FSpectralPeak(1450.0, 50.0, TEXT("s"), 0.0, TEXT("CH2/CH3 bend")));
		Spectrum.Peaks.Add(FSpectralPeak(2900.0, 80.0, TEXT("s"), 0.0, TEXT("C-H stretch aliphatic")));
	}

	return Spectrum;
}