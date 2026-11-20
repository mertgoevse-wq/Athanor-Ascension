// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Analytical/AnalyticalInstrumentTypes.h"

/**
 * UV-Vis Spectrometer: Simulates electronic transitions of conjugated systems in 200-800 nm range.
 */
class LABCRAFTREACTIONENGINE_API FUVVisSpectrometer : public FAnalyticalInstrumentBase
{
public:
	FUVVisSpectrometer(const FInstrumentConfig& InConfig);

	/**
	 * Computes Beer-Lambert absorption spectrum: A = epsilon * c * l
	 * epsilon values are heuristically derived from conjugation classes in the compound formula.
	 */
	FAnalysisResult RunAnalysis(const FAnalyticalSample& Sample) override;

	/**
	 * Returns acquisition time in seconds; longer for more conjugated compounds.
	 */
	double GetAnalysisTimeSeconds(const FAnalyticalSample& Sample) const override;

	/**
	 * Returns the characteristic UV-Vis wavelength (nm) for the dominant chromophore.
	 */
	double GetExpectedLambdaMaxNm(const FString& CompoundId) const;

private:
	/**
	 * Derives UV-Vis absorption parameters (wavelength nm + molar absorptivity) from
	 * functional-group heuristics when no explicit data is available.
	 */
	double DeriveAbsorptionParameters(const FString& CompoundId, double& OutLambdaMaxNm, double& OutEpsilonMolarPerCm);

	/**
	 * Counts aromatic rings in compound name (heuristic).
	 */
	int32 CountAromaticRings(const FString& CompoundId);

	/**
	 * Counts conjugated double bonds in compound name (heuristic).
	 */
	int32 CountConjugatedDoubleBonds(const FString& CompoundId);

	/**
	 * Simulates detector noise as a small deterministic perturbation of the measured absorbance.
	 */
	double ApplyDetectorPerturbation(double Signal, int32 Seed) const;
};
