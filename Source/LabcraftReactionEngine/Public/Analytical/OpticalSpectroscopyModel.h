// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Analytical/AnalyticalInstrumentTypes.h"
#include "OpticalSpectroscopyModel.generated.h"

/**
 * Quality and diagnostic bitmask flags for optical spectroscopy measurements.
 */
UENUM(BlueprintType, meta = (Bitflags, UseEnumValuesAsMaskValuesInEditor = "true"))
enum class EOpticalQualityFlags : uint8
{
	None            = 0      UMETA(DisplayName = "None"),
	Valid           = 1 << 0 UMETA(DisplayName = "Valid"),
	Saturated       = 1 << 1 UMETA(DisplayName = "Detector Saturated (A > 2.5)"),
	LowAbsorbance   = 1 << 2 UMETA(DisplayName = "Low Absorbance (A < 0.05)"),
	SolventCutoff   = 1 << 3 UMETA(DisplayName = "Solvent UV Cutoff Violation"),
	StrayLight      = 1 << 4 UMETA(DisplayName = "Stray Light Artifacts")
};
ENUM_CLASS_FLAGS(EOpticalQualityFlags);

/**
 * A Gaussian electronic absorption band for UV-Vis spectrophotometry.
 */
USTRUCT(BlueprintType)
struct LABCRAFTREACTIONENGINE_API FUVVisBand
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UV-Vis")
	double LambdaMaxNm; // Absorption peak center (nm)

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UV-Vis")
	double MolarAbsorptivity; // Extinction coefficient epsilon (M^-1 cm^-1)

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UV-Vis")
	double BandwidthNm; // Gaussian standard deviation width sigma (nm)

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UV-Vis")
	FString TransitionAssignment; // e.g. "pi -> pi*", "n -> pi*"

	FUVVisBand()
		: LambdaMaxNm(254.0)
		, MolarAbsorptivity(10000.0)
		, BandwidthNm(20.0)
		, TransitionAssignment(TEXT("pi -> pi*"))
	{
	}

	FUVVisBand(double InLambdaMax, double InEpsilon, double InBandwidth, const FString& InAssignment)
		: LambdaMaxNm(InLambdaMax)
		, MolarAbsorptivity(InEpsilon)
		, BandwidthNm(InBandwidth)
		, TransitionAssignment(InAssignment)
	{
	}
};

/**
 * Full simulated UV-Vis absorbance spectrum across 200 - 800 nm.
 */
USTRUCT(BlueprintType)
struct LABCRAFTREACTIONENGINE_API FUVVisSpectrum
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UV-Vis")
	FString CompoundId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UV-Vis")
	double PathLengthCm; // l in cm

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UV-Vis")
	double ConcentrationM; // c in mol/L

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UV-Vis")
	double TheoreticalMaxAbsorbance; // Unclamped theoretical A = epsilon * c * l

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UV-Vis")
	double MeasuredPeakAbsorbance; // Clamped to 2.50 upon detector saturation

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UV-Vis")
	bool bIsSaturated; // True if A > 2.50

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UV-Vis")
	uint8 QualityFlags; // EOpticalQualityFlags bitmask

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UV-Vis")
	TArray<float> WavelengthsNm;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UV-Vis")
	TArray<float> AbsorbanceCurve;

	FUVVisSpectrum()
		: PathLengthCm(1.0)
		, ConcentrationM(1.0e-4)
		, TheoreticalMaxAbsorbance(0.0)
		, MeasuredPeakAbsorbance(0.0)
		, bIsSaturated(false)
		, QualityFlags(static_cast<uint8>(EOpticalQualityFlags::Valid))
	{
	}
};

/**
 * A vibrational infrared absorption band for FTIR spectroscopy.
 */
USTRUCT(BlueprintType)
struct LABCRAFTREACTIONENGINE_API FFTIRBand
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FTIR")
	double WavenumberCm1; // Center wavenumber (cm^-1)

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FTIR")
	double AbsorbanceDepth; // Relative absorbance intensity [0.0, 2.0]

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FTIR")
	double FWHMCm1; // Full width at half maximum (cm^-1)

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FTIR")
	FString FunctionalGroup;

	FFTIRBand()
		: WavenumberCm1(1715.0)
		, AbsorbanceDepth(1.0)
		, FWHMCm1(25.0)
		, FunctionalGroup(TEXT("Carbonyl C=O"))
	{
	}

	FFTIRBand(double InWavenumber, double InDepth, double InFWHM, const FString& InGroup)
		: WavenumberCm1(InWavenumber)
		, AbsorbanceDepth(InDepth)
		, FWHMCm1(InFWHM)
		, FunctionalGroup(InGroup)
	{
	}
};

/**
 * Full simulated FTIR transmittance spectrum across 4000 - 400 cm^-1.
 */
USTRUCT(BlueprintType)
struct LABCRAFTREACTIONENGINE_API FFTIRSpectrum
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FTIR")
	FString CompoundId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FTIR")
	TArray<FFTIRBand> Bands;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FTIR")
	TArray<float> WavenumberAxis; // 4000 -> 400 cm^-1

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FTIR")
	TArray<float> TransmittanceCurve; // Percentage T [0.0, 100.0]%

	FFTIRSpectrum()
		: CompoundId(TEXT(""))
	{
	}
};

/**
 * A Raman inelastic scattering band.
 */
USTRUCT(BlueprintType)
struct LABCRAFTREACTIONENGINE_API FRamanBand
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Raman")
	double RamanShiftCm1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Raman")
	double ScatteringIntensity;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Raman")
	double FWHMCm1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Raman")
	FString Assignment;

	FRamanBand()
		: RamanShiftCm1(1000.0)
		, ScatteringIntensity(1.0)
		, FWHMCm1(15.0)
		, Assignment(TEXT("Symmetric Stretch"))
	{
	}

	FRamanBand(double InShift, double InIntensity, double InFWHM, const FString& InAssignment)
		: RamanShiftCm1(InShift)
		, ScatteringIntensity(InIntensity)
		, FWHMCm1(InFWHM)
		, Assignment(InAssignment)
	{
	}
};

/**
 * High-performance forward numerical simulation engine for optical spectroscopy
 * (UV-Vis spectrophotometry, FTIR vibrational absorption, and Raman scattering).
 */
class LABCRAFTREACTIONENGINE_API FOpticalSpectroscopyModel
{
public:
	/**
	 * Calculates theoretical Beer-Lambert optical absorbance: A = epsilon * c * l.
	 */
	static double CalculateBeerLambertAbsorbance(double MolarAbsorptivity, double ConcentrationM, double PathLengthCm);

	/**
	 * Returns true if calculated absorbance exceeds photodiode linear saturation ceiling (A > 2.50).
	 */
	static bool IsDetectorSaturated(double Absorbance);

	/**
	 * Simulates a full UV-Vis absorbance spectrum (200 - 800 nm) with Beer-Lambert scaling,
	 * detector saturation clamping at A = 2.50, and photodiode noise.
	 */
	static FUVVisSpectrum SimulateUVVisSpectrum(
		const FString& CompoundId,
		double ConcentrationM,
		double PathLengthCm = 1.0,
		int32 NumPoints = 601);

	/**
	 * Simulates an FTIR transmittance spectrum (4000 - 400 cm^-1) with characteristic functional group bands.
	 */
	static FFTIRSpectrum SimulateFTIRSpectrum(
		const FString& CompoundId,
		double ConcentrationScale = 1.0,
		int32 NumPoints = 1801);

	/**
	 * Simulates a Raman inelastic scattering spectrum (200 - 3500 cm^-1).
	 */
	static TArray<FRamanBand> PredictRamanBands(const FString& CompoundId);
};
