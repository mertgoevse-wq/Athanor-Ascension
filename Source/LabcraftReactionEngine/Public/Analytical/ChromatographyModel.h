// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "ChromatographyModel.generated.h"

/**
 * Separation modalities across liquid and gas chromatography.
 */
UENUM(BlueprintType)
enum class EChromatographyType : uint8
{
	HPLC_Isocratic         UMETA(DisplayName = "Isocratic HPLC"),
	UHPLC_Gradient         UMETA(DisplayName = "Reversed-Phase UHPLC Gradient"),
	GC_Capillary           UMETA(DisplayName = "Capillary Gas Chromatography"),
	GCxGC_Comprehensive    UMETA(DisplayName = "Comprehensive 2D GCxGC")
};

/**
 * Detected chromatographic peak properties.
 */
USTRUCT(BlueprintType)
struct LABCRAFTREACTIONENGINE_API FChromatographicPeak
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chromatography")
	FString CompoundId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chromatography")
	double RetentionTimeSeconds; // t_R

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chromatography")
	double PeakWidthSeconds; // Baseline peak width W = 4 * sigma

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chromatography")
	double PeakArea; // Integrated peak area proportional to analyte concentration

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chromatography")
	double PeakHeight; // Maximum absorbance/response units

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chromatography")
	double RetentionFactor; // Capacity factor k' = (t_R - t_0) / t_0

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chromatography")
	double PlateCount; // Theoretical plates N = 16 * (t_R / W)^2

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chromatography")
	double AsymmetryFactor; // Peak tailing / asymmetry ratio (1.0 = ideal Gaussian)

	FChromatographicPeak()
		: CompoundId(TEXT(""))
		, RetentionTimeSeconds(0.0)
		, PeakWidthSeconds(2.0)
		, PeakArea(0.0)
		, PeakHeight(0.0)
		, RetentionFactor(0.0)
		, PlateCount(10000.0)
		, AsymmetryFactor(1.0)
	{
	}
};

/**
 * 1D Chromatogram detector trace (e.g. UV-Vis absorbance at 254 nm or FID current vs time).
 */
USTRUCT(BlueprintType)
struct LABCRAFTREACTIONENGINE_API FChromatogram
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chromatography")
	EChromatographyType MethodType;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chromatography")
	double FlowRateMlPerMin;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chromatography")
	double ColumnDeadTimeSeconds; // t_0 void time

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chromatography")
	double OrganicModifierFractionB; // Solvent B% (0.0 - 1.0)

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chromatography")
	TArray<FChromatographicPeak> Peaks;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chromatography")
	TArray<float> TimeArraySeconds;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chromatography")
	TArray<float> DetectorSignal;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chromatography")
	TArray<double> PeakResolutions; // Adjacent resolution R_s values

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chromatography")
	bool bAllPeaksBaselineResolved; // R_s >= 1.50 for all pairs

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chromatography")
	bool bHasCoElutionWarning; // R_s < 1.00 indicating severe peak overlap

	FChromatogram()
		: MethodType(EChromatographyType::UHPLC_Gradient)
		, FlowRateMlPerMin(0.4)
		, ColumnDeadTimeSeconds(30.0)
		, OrganicModifierFractionB(0.5)
		, bAllPeaksBaselineResolved(true)
		, bHasCoElutionWarning(false)
	{
	}
};

/**
 * 2D Peak in comprehensive GCxGC orthogonal separation.
 */
USTRUCT(BlueprintType)
struct LABCRAFTREACTIONENGINE_API FGCxGCPeak2D
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chromatography|GCxGC")
	FString CompoundId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chromatography|GCxGC")
	double Dimension1RetentionSeconds; // 1D Non-polar retention time (minutes or seconds)

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chromatography|GCxGC")
	double Dimension2RetentionSeconds; // 2D Polar retention time (seconds)

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chromatography|GCxGC")
	double VolumeIntegral;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chromatography|GCxGC")
	double PeakWidth1D;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chromatography|GCxGC")
	double PeakWidth2D;

	FGCxGCPeak2D()
		: CompoundId(TEXT(""))
		, Dimension1RetentionSeconds(0.0)
		, Dimension2RetentionSeconds(0.0)
		, VolumeIntegral(0.0)
		, PeakWidth1D(4.0)
		, PeakWidth2D(0.2)
	{
	}
};

/**
 * 2D GCxGC separation matrix.
 */
USTRUCT(BlueprintType)
struct LABCRAFTREACTIONENGINE_API FGCxGCChromatogram2D
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chromatography|GCxGC")
	double ModulationPeriodSeconds; // e.g. 4.0s

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chromatography|GCxGC")
	TArray<FGCxGCPeak2D> Peaks2D;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chromatography|GCxGC")
	int32 Dim1Size;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chromatography|GCxGC")
	int32 Dim2Size;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chromatography|GCxGC")
	TArray<float> IntensityMatrix; // Flattened 2D array [Dim1 * Dim2]

	FGCxGCChromatogram2D()
		: ModulationPeriodSeconds(4.0)
		, Dim1Size(0)
		, Dim2Size(0)
	{
	}
};

/**
 * Pure C++ analytical model for liquid and gas chromatography forward simulations.
 */
class LABCRAFTREACTIONENGINE_API FChromatographyModel
{
public:
	/**
	 * Computes chromatographic retention factor (capacity factor): k' = (t_R - t_0) / t_0
	 */
	static double CalculateRetentionFactor(double RetentionTime, double DeadTime);

	/**
	 * Computes baseline peak width: W = 4 * t_R / sqrt(N_plates)
	 */
	static double CalculatePeakWidth(double RetentionTime, int32 PlateCount);

	/**
	 * Computes chromatographic peak resolution between two adjacent peaks:
	 * R_s = 2 * |t_R2 - t_R1| / (W_1 + W_2)
	 */
	static double CalculatePeakResolution(double RetentionTime1, double RetentionTime2, double Width1, double Width2);

	/**
	 * Checks if two peaks are baseline resolved (R_s >= 1.50).
	 */
	static bool IsBaselineResolved(double Rs, double Threshold = 1.50);

	/**
	 * Predicts UHPLC reversed-phase retention time from logP and organic solvent fraction (B%).
	 * Based on the Snyder-Soczewinski linear solvent strength model:
	 * log10(k') = log10(k'_w) - S * Phi
	 */
	static double PredictUHPLCRetentionTime(double LogP, double OrganicFractionB, double DeadTime = 30.0);

	/**
	 * Simulates UHPLC separation of a chemical mixture.
	 */
	static FChromatogram SimulateUHPLCMixture(
		const TArray<FString>& CompoundIds,
		const TArray<double>& ConcentrationsM,
		double OrganicFractionB = 0.50,
		double DeadTime = 30.0,
		int32 PlateCount = 25000);

	/**
	 * Simulates comprehensive 2D GCxGC separation for complex reaction mixtures.
	 */
	static FGCxGCChromatogram2D SimulateGCxGCSeparation(
		const TArray<FString>& CompoundIds,
		const TArray<double>& ConcentrationsM,
		double ModulationPeriod = 4.0);

	/**
	 * Serializes chromatogram to standard data structure string.
	 */
	static FString SerializeToStandardFormat(const FChromatogram& Chromatogram, const FString& InstrumentId, const FString& OperatorName);
};
