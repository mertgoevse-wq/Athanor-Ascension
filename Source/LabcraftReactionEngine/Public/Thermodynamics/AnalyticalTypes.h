// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Thermodynamics/ThermodynamicTypes.h"
#include "AnalyticalTypes.generated.h"

/**
 * Analytical chemical spectroscopy modalities.
 * Blueprint-exposed version for use in USTRUCTs with UPROPERTY.
 * Plain C++ version is ESpectrumType in ThermodynamicTypes.h for internal use.
 */
UENUM(BlueprintType)
enum class EBlueprintSpectrumType : uint8
{
	H1_NMR = 0,
	C13_NMR = 1,
	EI_MS = 2,
	ESI_MS = 3,
	FTIR = 4,
	UV_Vis = 5,
	Raman = 6
};

/**
 * Single spectral peak or absorption band.
 * Exposed to Blueprint for analytical instrument results.
 * Plain C++ version is FSpectralPeak in ThermodynamicTypes.h for internal use.
 */
USTRUCT(BlueprintType)
struct LABCRAFTREACTIONENGINE_API FBlueprintSpectralPeak
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "Labcraft|Analytical")
	double Position;                    // Chemical shift (ppm), m/z, wavenumber (cm^-1), or wavelength (nm)

	UPROPERTY(BlueprintReadWrite, Category = "Labcraft|Analytical")
	double Intensity;                   // Normalized height or % transmittance (0 - 100)

	UPROPERTY(BlueprintReadWrite, Category = "Labcraft|Analytical")
	FString Multiplicity;               // s, d, t, q, m, br s

	UPROPERTY(BlueprintReadWrite, Category = "Labcraft|Analytical")
	double IntegrationH;                // Proton integration (e.g. 1H, 3H)

	UPROPERTY(BlueprintReadWrite, Category = "Labcraft|Analytical")
	FString FunctionalGroupAssignment;  // e.g. "C=O ester", "aromatic C-H", "CH3 acetyl"

	FBlueprintSpectralPeak()
		: Position(0.0)
		, Intensity(100.0)
		, Multiplicity(TEXT("s"))
		, IntegrationH(1.0)
		, FunctionalGroupAssignment(TEXT(""))
	{
	}

	FBlueprintSpectralPeak(double InPos, double InInt, const FString& InMult, double InH, const FString& InAssign)
		: Position(InPos)
		, Intensity(InInt)
		, Multiplicity(InMult)
		, IntegrationH(InH)
		, FunctionalGroupAssignment(InAssign)
	{
	}

	// Conversion from plain C++ type
	FBlueprintSpectralPeak(const FSpectralPeak& Other)
		: Position(Other.Position)
		, Intensity(Other.Intensity)
		, Multiplicity(Other.Multiplicity)
		, IntegrationH(Other.IntegrationH)
		, FunctionalGroupAssignment(Other.FunctionalGroupAssignment)
	{
	}
};

/**
 * Complete structured analytical chemical spectrum data container.
 * Exposed to Blueprint for analytical instrument results.
 * Plain C++ version is FChemicalSpectrumData in ThermodynamicTypes.h for internal use.
 */
USTRUCT(BlueprintType)
struct LABCRAFTREACTIONENGINE_API FBlueprintChemicalSpectrumData
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "Labcraft|Analytical")
	EBlueprintSpectrumType SpectrumType;

	UPROPERTY(BlueprintReadWrite, Category = "Labcraft|Analytical")
	FString CompoundName;

	UPROPERTY(BlueprintReadWrite, Category = "Labcraft|Analytical")
	FString Solvent;

	UPROPERTY(BlueprintReadWrite, Category = "Labcraft|Analytical")
	double FrequencyMHz;                // For NMR (e.g. 600 MHz)

	UPROPERTY(BlueprintReadWrite, Category = "Labcraft|Analytical")
	TArray<FBlueprintSpectralPeak> Peaks;

	UPROPERTY(BlueprintReadWrite, Category = "Labcraft|Analytical")
	double MinRange;

	UPROPERTY(BlueprintReadWrite, Category = "Labcraft|Analytical")
	double MaxRange;

	FBlueprintChemicalSpectrumData()
		: SpectrumType(EBlueprintSpectrumType::H1_NMR)
		, CompoundName(TEXT(""))
		, Solvent(TEXT("CDCl3"))
		, FrequencyMHz(600.0)
		, MinRange(0.0)
		, MaxRange(14.0)
	{
	}

	// Conversion from plain C++ type
	FBlueprintChemicalSpectrumData(const FChemicalSpectrumData& Other)
		: SpectrumType(static_cast<EBlueprintSpectrumType>(static_cast<uint8>(Other.SpectrumType)))
		, CompoundName(Other.CompoundName)
		, Solvent(Other.Solvent)
		, FrequencyMHz(Other.FrequencyMHz)
		, MinRange(Other.MinRange)
		, MaxRange(Other.MaxRange)
	{
		for (const FSpectralPeak& Peak : Other.Peaks)
		{
			Peaks.Add(FBlueprintSpectralPeak(Peak));
		}
	}
};