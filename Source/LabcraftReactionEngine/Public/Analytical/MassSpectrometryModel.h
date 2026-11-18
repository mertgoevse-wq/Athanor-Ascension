// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "MassSpectrometryModel.generated.h"

/**
 * Ionization mechanisms supported across analytical mass spectrometers.
 */
UENUM(BlueprintType)
enum class EIonizationMode : uint8
{
	ElectronIonization_70eV UMETA(DisplayName = "70 eV Electron Ionization (EI)"),
	Electrospray_Positive   UMETA(DisplayName = "ESI Positive Mode ([M+H]+)"),
	Electrospray_Negative   UMETA(DisplayName = "ESI Negative Mode ([M-H]-)"),
	MALDI_TOF               UMETA(DisplayName = "MALDI Time-of-Flight")
};

/**
 * Individual mass-to-charge spectral centroid peak.
 */
USTRUCT(BlueprintType)
struct LABCRAFTREACTIONENGINE_API FMassSpecPeak
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MassSpec")
	double MassToCharge; // m/z ratio

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MassSpec")
	double RelativeAbundance; // Normalized percentage: 0.0 - 100.0%

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MassSpec")
	double ExactMass; // Monoisotopic exact mass (atomic mass units / Da)

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MassSpec")
	FString IonAssignment; // e.g. "[M]+.", "[M-15]+", "[M+H]+", "Tropylium"

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MassSpec")
	int32 Charge; // Default 1

	FMassSpecPeak()
		: MassToCharge(0.0)
		, RelativeAbundance(0.0)
		, ExactMass(0.0)
		, IonAssignment(TEXT(""))
		, Charge(1)
	{
	}

	FMassSpecPeak(double InMz, double InAbundance, const FString& InAssignment, double InExactMass = 0.0, int32 InCharge = 1)
		: MassToCharge(InMz)
		, RelativeAbundance(InAbundance)
		, ExactMass(InExactMass > 0.0 ? InExactMass : InMz)
		, IonAssignment(InAssignment)
		, Charge(InCharge)
	{
	}
};

/**
 * Full mass spectrometry profile or centroid spectrum.
 */
USTRUCT(BlueprintType)
struct LABCRAFTREACTIONENGINE_API FMassSpectrum
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MassSpec")
	FString CompoundId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MassSpec")
	EIonizationMode IonizationMode;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MassSpec")
	double PrecursorMz;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MassSpec")
	double BasePeakMz;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MassSpec")
	TArray<FMassSpecPeak> Peaks;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MassSpec")
	TArray<float> ProfileIntensity; // Continuous Gaussian/Lorentzian curve

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MassSpec")
	double MzMin;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MassSpec")
	double MzMax;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MassSpec")
	bool bIsHighResolution;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MassSpec")
	double MassResolution; // Resolving power m / delta_m (e.g. 100,000 for Orbitrap)

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MassSpec")
	FString SerializedMetadata;

	FMassSpectrum()
		: CompoundId(TEXT(""))
		, IonizationMode(EIonizationMode::ElectronIonization_70eV)
		, PrecursorMz(0.0)
		, BasePeakMz(0.0)
		, MzMin(10.0)
		, MzMax(500.0)
		, bIsHighResolution(false)
		, MassResolution(1000.0)
		, SerializedMetadata(TEXT(""))
	{
	}
};

/**
 * Formula candidate from high-resolution accurate mass database search.
 */
USTRUCT(BlueprintType)
struct LABCRAFTREACTIONENGINE_API FHRMSCandidate
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MassSpec|HRMS")
	FString ChemicalFormula;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MassSpec|HRMS")
	double TheoreticalMass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MassSpec|HRMS")
	double ObservedMass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MassSpec|HRMS")
	double ErrorPpm;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MassSpec|HRMS")
	double Score;

	FHRMSCandidate()
		: ChemicalFormula(TEXT(""))
		, TheoreticalMass(0.0)
		, ObservedMass(0.0)
		, ErrorPpm(0.0)
		, Score(0.0)
	{
	}
};

/**
 * Pure C++ numerical simulator for GC-MS fragmentation and Orbitrap HRMS accurate mass.
 */
class LABCRAFTREACTIONENGINE_API FMassSpectrometryModel
{
public:
	// High-precision IUPAC isotopic mass constants (atomic mass units / Da)
	static constexpr double MASS_1H   = 1.007825032;
	static constexpr double MASS_12C  = 12.000000000;
	static constexpr double MASS_13C  = 13.003354835;
	static constexpr double MASS_14N  = 14.003074004;
	static constexpr double MASS_16O  = 15.994914620;
	static constexpr double MASS_31P  = 30.973761998;
	static constexpr double MASS_32S  = 31.972071174;
	static constexpr double MASS_35CL = 34.968852682;
	static constexpr double MASS_37CL = 36.965902602;
	static constexpr double MASS_79BR = 78.918337600;
	static constexpr double MASS_81BR = 80.916291000;
	static constexpr double MASS_ELECTRON = 0.0005485799;

	/**
	 * Computes accurate monoisotopic mass from an empirical chemical formula (e.g. "C16H19N3O4S").
	 * Includes ionization modifier (e.g. +1 for [M+H]+, 0 for [M]+.).
	 */
	static double CalculateAccurateMonoisotopicMass(const FString& Formula, int32 AdductCharge = 1, bool bIsRadicalCation = false);

	/**
	 * Computes parts-per-million (ppm) mass error: |Observed - Theoretical| / Theoretical * 1e6
	 */
	static double CalculatePpmError(double ObservedMass, double TheoreticalMass);

	/**
	 * Checks if an observed mass matches theoretical within accurate mass tolerance (default <= 2.0 ppm).
	 */
	static bool IsAccurateMassMatch(double ObservedMass, double TheoreticalMass, double TolerancePpm = 2.0);

	/**
	 * Simulates 70 eV Electron Ionization (EI) mass spectrum for a known benchmark compound or procedural formula.
	 */
	static FMassSpectrum SimulateEIMassSpectrum(const FString& CompoundId, double IonEnergyEv = 70.0);

	/**
	 * Simulates high-resolution Orbitrap mass spectrum including accurate mass and isotopic cluster (M, M+1, M+2).
	 */
	static FMassSpectrum SimulateOrbitrapHRMS(const FString& Formula, double ConcentrationM = 1.0e-5, double CalibrationDriftPpm = 0.0);

	/**
	 * Queries candidate formulas matching an observed HRMS accurate mass within tolerance.
	 */
	static TArray<FHRMSCandidate> IdentifyFormulaCandidates(double ObservedMz, double TolerancePpm = 2.0);

	/**
	 * Serializes mass spectral peaks and method metadata into a structured JSON string.
	 */
	static FString SerializeToStandardFormat(const FMassSpectrum& Spectrum, const FString& InstrumentId, const FString& OperatorName);

private:
	static void ParseFormulaElements(const FString& Formula, TMap<FString, int32>& OutElementCounts);
};
