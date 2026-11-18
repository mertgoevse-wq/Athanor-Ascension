// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Analytical/AnalyticalInstrumentTypes.h"
#include "NMRSpectrometerModel.generated.h"

/**
 * Multiplicity splitting pattern for 1H NMR resonance signals.
 */
UENUM(BlueprintType)
enum class ENMRMultiplicity : uint8
{
	Singlet         UMETA(DisplayName = "Singlet (s)"),
	Doublet         UMETA(DisplayName = "Doublet (d)"),
	Triplet         UMETA(DisplayName = "Triplet (t)"),
	Quartet         UMETA(DisplayName = "Quartet (q)"),
	Quintet         UMETA(DisplayName = "Quintet (p)"),
	Sextet          UMETA(DisplayName = "Sextet (h)"),
	Septet          UMETA(DisplayName = "Septet (sept)"),
	Multiplet       UMETA(DisplayName = "Multiplet (m)"),
	BroadSinglet    UMETA(DisplayName = "Broad Singlet (br s)")
};

/**
 * A resolved 1H NMR resonance peak with chemical shift, integration, and J-coupling.
 */
USTRUCT(BlueprintType)
struct LABCRAFTREACTIONENGINE_API FNMR1HPeak
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NMR")
	double ChemicalShiftPpm;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NMR")
	double Integral; // Normalized proton count (e.g. 1.0, 2.0, 3.0)

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NMR")
	ENMRMultiplicity Multiplicity;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NMR")
	double JCouplingHz; // Scalar spin-spin coupling constant

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NMR")
	int32 CouplingPartners; // Adjacent magnetically equivalent protons (n in n+1 rule)

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NMR")
	FString FunctionalGroup;

	FNMR1HPeak()
		: ChemicalShiftPpm(0.0)
		, Integral(1.0)
		, Multiplicity(ENMRMultiplicity::Singlet)
		, JCouplingHz(0.0)
		, CouplingPartners(0)
		, FunctionalGroup(TEXT(""))
	{
	}

	FNMR1HPeak(double InShift, double InIntegral, ENMRMultiplicity InMultiplicity, double InJ, int32 InPartners, const FString& InGroup)
		: ChemicalShiftPpm(InShift)
		, Integral(InIntegral)
		, Multiplicity(InMultiplicity)
		, JCouplingHz(InJ)
		, CouplingPartners(InPartners)
		, FunctionalGroup(InGroup)
	{
	}
};

/**
 * A resolved 13C NMR resonance peak.
 */
USTRUCT(BlueprintType)
struct LABCRAFTREACTIONENGINE_API FNMR13CPeak
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NMR")
	double ChemicalShiftPpm;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NMR")
	FString CarbonType; // e.g. "CH3", "CH2", "CH", "C_Quat", "C=O"

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NMR")
	int32 AttachedProtons; // 0 for quaternary, 1 for CH, 2 for CH2, 3 for CH3

	FNMR13CPeak()
		: ChemicalShiftPpm(0.0)
		, CarbonType(TEXT("CH3"))
		, AttachedProtons(3)
	{
	}

	FNMR13CPeak(double InShift, const FString& InType, int32 InAttachedProtons)
		: ChemicalShiftPpm(InShift)
		, CarbonType(InType)
		, AttachedProtons(InAttachedProtons)
	{
	}
};

/**
 * 2D Heteronuclear Single Quantum Coherence (HSQC) cross-peak correlating directly bound 1H and 13C.
 */
USTRUCT(BlueprintType)
struct LABCRAFTREACTIONENGINE_API FHSQCCrossPeak
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NMR")
	double ProtonShiftPpm; // F2 direct dimension (ppm)

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NMR")
	double CarbonShiftPpm; // F1 indirect dimension (ppm)

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NMR")
	double Intensity;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NMR")
	int32 MultiplicityPhase; // +1 for CH and CH3, -1 for CH2 (multiplicity-edited HSQC)

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NMR")
	FString Assignment;

	FHSQCCrossPeak()
		: ProtonShiftPpm(0.0)
		, CarbonShiftPpm(0.0)
		, Intensity(1.0)
		, MultiplicityPhase(1)
		, Assignment(TEXT(""))
	{
	}

	FHSQCCrossPeak(double InProtonShift, double InCarbonShift, double InIntensity, int32 InPhase, const FString& InAssignment)
		: ProtonShiftPpm(InProtonShift)
		, CarbonShiftPpm(InCarbonShift)
		, Intensity(InIntensity)
		, MultiplicityPhase(InPhase)
		, Assignment(InAssignment)
	{
	}
};

/**
 * Full simulated 1D NMR spectrum including synthesized frequency-domain curve and peak list.
 */
USTRUCT(BlueprintType)
struct LABCRAFTREACTIONENGINE_API FNMR1DSpectrum
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NMR")
	FString CompoundId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NMR")
	double NominalFrequencyMHz; // e.g. 500.0 MHz

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NMR")
	int32 ScanCount; // N

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NMR")
	double BaselineNoiseRMS;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NMR")
	double EffectiveSNR;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NMR")
	double ShimQuality; // 0.0 to 1.0

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NMR")
	double LinewidthHz; // Half-height linewidth

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NMR")
	TArray<FNMR1HPeak> Peaks;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NMR")
	TArray<float> PpmAxis;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NMR")
	TArray<float> IntensityCurve;

	FNMR1DSpectrum()
		: NominalFrequencyMHz(500.0)
		, ScanCount(16)
		, BaselineNoiseRMS(0.05)
		, EffectiveSNR(20.0)
		, ShimQuality(1.0)
		, LinewidthHz(0.5)
	{
	}
};

/**
 * High-performance forward numerical simulation engine for 1D and 2D NMR spectroscopy.
 * Decoupled from UObject lifecycle for low-latency simulation thread execution.
 */
class LABCRAFTREACTIONENGINE_API FNMRSpectrometerModel
{
public:
	/**
	 * Computes effective SNR scaling after accumulating N transients: SNR_N = SNR_1 * sqrt(N).
	 */
	static double CalculateEffectiveSNR(double BaseSNR, int32 ScanCount);

	/**
	 * Computes magnetic field inhomogeneity peak linewidth (Hz) as a function of shim quality:
	 * nu_1/2 = 1.0 / (pi * T2*). Shimming restores nominal resolution <= 0.5 Hz.
	 */
	static double CalculateLinewidthHz(double ShimQuality);

	/**
	 * Predicts first-principles 1H chemical shifts, integrals, and scalar J-couplings for a compound.
	 */
	static TArray<FNMR1HPeak> Predict1HPeaks(const FString& CompoundId);

	/**
	 * Predicts first-principles 13C chemical shifts for a compound.
	 */
	static TArray<FNMR13CPeak> Predict13CPeaks(const FString& CompoundId);

	/**
	 * Generates 2D Heteronuclear Single Quantum Coherence (HSQC) cross-peaks correlating 1H and directly attached 13C.
	 */
	static TArray<FHSQCCrossPeak> GenerateHSQCCrossPeaks(const FString& CompoundId);

	/**
	 * Synthesizes high-resolution 1D frequency-domain Lorentzian curve with multiplet splitting,
	 * shimming field broadening, and Gaussian thermal noise based on scan count.
	 */
	static void Synthesize1DCurve(
		const TArray<FNMR1HPeak>& Peaks,
		int32 ScanCount,
		double ShimQuality,
		double NominalFreqMHz,
		int32 NumPoints,
		float MinPpm,
		float MaxPpm,
		TArray<float>& OutPpmAxis,
		TArray<float>& OutIntensityCurve);

	/**
	 * Simulates a complete 1D 1H NMR experiment from compound identity and spectrometer acquisition parameters.
	 */
	static FNMR1DSpectrum Simulate1DSpectrum(
		const FString& CompoundId,
		int32 ScanCount = 16,
		double ShimQuality = 1.0,
		double NominalFreqMHz = 500.0,
		int32 NumPoints = 4096,
		float MinPpm = 0.0f,
		float MaxPpm = 14.0f);
};
