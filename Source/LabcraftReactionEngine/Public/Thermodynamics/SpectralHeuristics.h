// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Thermodynamics/ThermodynamicTypes.h"

/**
 * Spectral generation heuristics for analytical instruments.
 * Provides deterministic spectral data based on compound structure heuristics.
 * Pure C++ for headless execution.
 */
class LABCRAFTREACTIONENGINE_API FSpectralHeuristics
{
public:
	/**
	 * Generates a deterministic UV-Vis spectrum based on compound name heuristics.
	 */
	static FChemicalSpectrumData GenerateUVVisSpectrum(const FString& CompoundId, double FieldFrequencyMHz = 600.0, const FString& Solvent = TEXT("CDCl3"));

	/**
	 * Generates a deterministic FTIR spectrum based on compound name heuristics.
	 */
	static FChemicalSpectrumData GenerateFTIRSpectrum(const FString& CompoundId, double FieldFrequencyMHz = 600.0, const FString& Solvent = TEXT("CDCl3"));

	/**
	 * Generates a deterministic 1H-NMR spectrum based on compound name heuristics.
	 */
	static FChemicalSpectrumData GenerateH1NMRSpectrum(const FString& CompoundId, double FieldFrequencyMHz = 600.0, const FString& Solvent = TEXT("CDCl3"));

	/**
	 * Generates a deterministic 13C-NMR spectrum based on compound name heuristics.
	 */
	static FChemicalSpectrumData GenerateC13NMRSpectrum(const FString& CompoundId, double FieldFrequencyMHz = 600.0, const FString& Solvent = TEXT("CDCl3"));

	/**
	 * Generates a deterministic EI-MS spectrum based on compound name heuristics.
	 */
	static FChemicalSpectrumData GenerateEIMSSpectrum(const FString& CompoundId, double FieldFrequencyMHz = 600.0, const FString& Solvent = TEXT("CDCl3"));

	/**
	 * Generates a deterministic ESI-MS spectrum based on compound name heuristics.
	 */
	static FChemicalSpectrumData GenerateESIMSSpectrum(const FString& CompoundId, double FieldFrequencyMHz = 600.0, const FString& Solvent = TEXT("CDCl3"));

	/**
	 * Generates a deterministic Raman spectrum based on compound name heuristics.
	 */
	static FChemicalSpectrumData GenerateRamanSpectrum(const FString& CompoundId, double FieldFrequencyMHz = 600.0, const FString& Solvent = TEXT("CDCl3"));
};