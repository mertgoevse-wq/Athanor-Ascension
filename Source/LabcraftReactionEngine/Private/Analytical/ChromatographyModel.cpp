// Copyright Epic Games, Inc. All Rights Reserved.

#include "Analytical/ChromatographyModel.h"

double FChromatographyModel::CalculateRetentionFactor(double RetentionTime, double DeadTime)
{
	if (DeadTime <= 0.0)
	{
		return 0.0;
	}
	return FMath::Max(0.0, (RetentionTime - DeadTime) / DeadTime);
}

double FChromatographyModel::CalculatePeakWidth(double RetentionTime, int32 PlateCount)
{
	if (PlateCount <= 0 || RetentionTime <= 0.0)
	{
		return 1.0;
	}
	return (4.0 * RetentionTime) / FMath::Sqrt(static_cast<double>(PlateCount));
}

double FChromatographyModel::CalculatePeakResolution(double RetentionTime1, double RetentionTime2, double Width1, double Width2)
{
	const double WidthSum = Width1 + Width2;
	if (WidthSum <= 0.0)
	{
		return 0.0;
	}
	return (2.0 * FMath::Abs(RetentionTime2 - RetentionTime1)) / WidthSum;
}

bool FChromatographyModel::IsBaselineResolved(double Rs, double Threshold)
{
	return Rs >= Threshold;
}

double FChromatographyModel::PredictUHPLCRetentionTime(double LogP, double OrganicFractionB, double DeadTime)
{
	// Snyder-Soczewinski linear solvent strength model: log10(k') = log10(k'w) - S * Phi
	const double Log10Kw = 0.50 + (0.75 * LogP);
	const double S = 3.50; // Solvent strength parameter for acetonitrile/water on C18
	const double ClampedPhi = FMath::Clamp(OrganicFractionB, 0.05, 0.95);

	const double Log10K = Log10Kw - (S * ClampedPhi);
	const double CapacityFactor = FMath::Clamp(FMath::Pow(10.0, Log10K), 0.1, 150.0);

	return DeadTime * (1.0 + CapacityFactor);
}

FChromatogram FChromatographyModel::SimulateUHPLCMixture(
	const TArray<FString>& CompoundIds,
	const TArray<double>& ConcentrationsM,
	double OrganicFractionB,
	double DeadTime,
	int32 PlateCount)
{
	FChromatogram Chromatogram;
	Chromatogram.MethodType = EChromatographyType::UHPLC_Gradient;
	Chromatogram.ColumnDeadTimeSeconds = DeadTime;
	Chromatogram.OrganicModifierFractionB = OrganicFractionB;
	Chromatogram.bAllPeaksBaselineResolved = true;
	Chromatogram.bHasCoElutionWarning = false;

	// Literature / calibrated logP values
	auto GetLogP = [](const FString& CompoundId) -> double
	{
		if (CompoundId.Contains(TEXT("Ethyl Acetate"))) return 0.73;
		if (CompoundId.Contains(TEXT("Aspirin"))) return 1.19;
		if (CompoundId.Contains(TEXT("Salicylic Acid"))) return 2.26;
		if (CompoundId.Contains(TEXT("Toluene"))) return 2.73;
		if (CompoundId.Contains(TEXT("Penicillin")) || CompoundId.Contains(TEXT("C16H19N3O4S"))) return 1.83;
		if (CompoundId.Contains(TEXT("Impurity_A"))) return 1.30;
		if (CompoundId.Contains(TEXT("Impurity_B"))) return 1.22;
		return 1.50; // default intermediate lipophilicity
	};

	const int32 Count = FMath::Min(CompoundIds.Num(), ConcentrationsM.Num());
	for (int32 i = 0; i < Count; ++i)
	{
		const FString& Id = CompoundIds[i];
		const double Conc = ConcentrationsM[i];
		const double LogP = GetLogP(Id);

		FChromatographicPeak Peak;
		Peak.CompoundId = Id;
		Peak.RetentionTimeSeconds = PredictUHPLCRetentionTime(LogP, OrganicFractionB, DeadTime);
		Peak.RetentionFactor = CalculateRetentionFactor(Peak.RetentionTimeSeconds, DeadTime);
		Peak.PeakWidthSeconds = CalculatePeakWidth(Peak.RetentionTimeSeconds, PlateCount);
		Peak.PlateCount = PlateCount;
		Peak.PeakArea = Conc * 1.0e5; // Calibration factor
		Peak.PeakHeight = Peak.PeakArea / (Peak.PeakWidthSeconds * 1.064); // Gaussian area formula
		Peak.AsymmetryFactor = 1.02;

		Chromatogram.Peaks.Add(Peak);
	}

	// Sort peaks by retention time
	Chromatogram.Peaks.Sort([](const FChromatographicPeak& A, const FChromatographicPeak& B) {
		return A.RetentionTimeSeconds < B.RetentionTimeSeconds;
	});

	// Evaluate chromatographic resolution between adjacent peak pairs
	for (int32 i = 0; i + 1 < Chromatogram.Peaks.Num(); ++i)
	{
		const FChromatographicPeak& P1 = Chromatogram.Peaks[i];
		const FChromatographicPeak& P2 = Chromatogram.Peaks[i + 1];

		const double Rs = CalculatePeakResolution(P1.RetentionTimeSeconds, P2.RetentionTimeSeconds, P1.PeakWidthSeconds, P2.PeakWidthSeconds);
		Chromatogram.PeakResolutions.Add(Rs);

		if (!IsBaselineResolved(Rs, 1.50))
		{
			Chromatogram.bAllPeaksBaselineResolved = false;
		}
		if (Rs < 1.00)
		{
			Chromatogram.bHasCoElutionWarning = true;
		}
	}

	// Synthesize continuous chromatogram curve
	const double MaxTr = Chromatogram.Peaks.Num() > 0 ? Chromatogram.Peaks.Last().RetentionTimeSeconds + 30.0 : 120.0;
	const int32 NumPoints = 600;
	Chromatogram.TimeArraySeconds.SetNumZeroed(NumPoints);
	Chromatogram.DetectorSignal.SetNumZeroed(NumPoints);

	const double TimeStep = MaxTr / static_cast<double>(NumPoints - 1);
	for (int32 i = 0; i < NumPoints; ++i)
	{
		const double CurrentTime = i * TimeStep;
		Chromatogram.TimeArraySeconds[i] = static_cast<float>(CurrentTime);

		double TotalSignal = 0.005; // Baseline detector dark current
		for (const FChromatographicPeak& Peak : Chromatogram.Peaks)
		{
			const double Sigma = Peak.PeakWidthSeconds / 4.0;
			const double Diff = (CurrentTime - Peak.RetentionTimeSeconds) / Sigma;
			TotalSignal += Peak.PeakHeight * FMath::Exp(-0.5 * Diff * Diff);
		}
		Chromatogram.DetectorSignal[i] = static_cast<float>(TotalSignal);
	}

	return Chromatogram;
}

FGCxGCChromatogram2D FChromatographyModel::SimulateGCxGCSeparation(
	const TArray<FString>& CompoundIds,
	const TArray<double>& ConcentrationsM,
	double ModulationPeriod)
{
	FGCxGCChromatogram2D Chromatogram;
	Chromatogram.ModulationPeriodSeconds = ModulationPeriod;

	auto GetBoilingPointC = [](const FString& CompoundId) -> double
	{
		if (CompoundId.Contains(TEXT("Ethyl Acetate"))) return 77.1;
		if (CompoundId.Contains(TEXT("Toluene"))) return 110.6;
		if (CompoundId.Contains(TEXT("Aspirin"))) return 140.0;
		if (CompoundId.Contains(TEXT("Phenol"))) return 181.7;
		return 120.0;
	};

	auto GetPolarityFactor = [](const FString& CompoundId) -> double
	{
		if (CompoundId.Contains(TEXT("Toluene"))) return 0.20; // Non-polar
		if (CompoundId.Contains(TEXT("Ethyl Acetate"))) return 0.58; // Moderately polar
		if (CompoundId.Contains(TEXT("Phenol"))) return 0.85; // Highly polar (H-bond donor)
		if (CompoundId.Contains(TEXT("Aspirin"))) return 0.78;
		return 0.50;
	};

	const int32 Count = FMath::Min(CompoundIds.Num(), ConcentrationsM.Num());
	for (int32 i = 0; i < Count; ++i)
	{
		const FString& Id = CompoundIds[i];
		const double Conc = ConcentrationsM[i];

		FGCxGCPeak2D Peak;
		Peak.CompoundId = Id;
		// 1D non-polar retention scales with boiling point: 2.0 min to 30.0 min
		const double BP = GetBoilingPointC(Id);
		Peak.Dimension1RetentionSeconds = 120.0 + (BP - 50.0) * 12.0;

		// 2D polar retention scales with polarity factor within modulation period (0.2s - 3.8s)
		const double Polarity = GetPolarityFactor(Id);
		Peak.Dimension2RetentionSeconds = 0.5 + (Polarity * (ModulationPeriod - 1.0));
		Peak.VolumeIntegral = Conc * 1.0e6;
		Peak.PeakWidth1D = 8.0; // seconds on 1D column
		Peak.PeakWidth2D = 0.25; // seconds on 2D column

		Chromatogram.Peaks2D.Add(Peak);
	}

	// Construct low-res 2D preview intensity matrix
	Chromatogram.Dim1Size = 64;
	Chromatogram.Dim2Size = 32;
	Chromatogram.IntensityMatrix.SetNumZeroed(Chromatogram.Dim1Size * Chromatogram.Dim2Size);

	for (const FGCxGCPeak2D& Peak : Chromatogram.Peaks2D)
	{
		const int32 X = FMath::Clamp(static_cast<int32>((Peak.Dimension1RetentionSeconds / 1800.0) * Chromatogram.Dim1Size), 0, Chromatogram.Dim1Size - 1);
		const int32 Y = FMath::Clamp(static_cast<int32>((Peak.Dimension2RetentionSeconds / ModulationPeriod) * Chromatogram.Dim2Size), 0, Chromatogram.Dim2Size - 1);

		const int32 Index = Y * Chromatogram.Dim1Size + X;
		Chromatogram.IntensityMatrix[Index] += static_cast<float>(Peak.VolumeIntegral / 1000.0);
	}

	return Chromatogram;
}

FString FChromatographyModel::SerializeToStandardFormat(const FChromatogram& Chromatogram, const FString& InstrumentId, const FString& OperatorName)
{
	FString Json;
	Json += TEXT("{\n");
	Json += FString::Printf(TEXT("  \"instrument_id\": \"%s\",\n"), *InstrumentId);
	Json += FString::Printf(TEXT("  \"operator\": \"%s\",\n"), *OperatorName);
	Json += FString::Printf(TEXT("  \"dead_time_s\": %.2f,\n"), Chromatogram.ColumnDeadTimeSeconds);
	Json += FString::Printf(TEXT("  \"solvent_b_percent\": %.1f,\n"), Chromatogram.OrganicModifierFractionB * 100.0);
	Json += FString::Printf(TEXT("  \"all_baseline_resolved\": %s,\n"), Chromatogram.bAllPeaksBaselineResolved ? TEXT("true") : TEXT("false"));
	Json += FString::Printf(TEXT("  \"co_elution_warning\": %s,\n"), Chromatogram.bHasCoElutionWarning ? TEXT("true") : TEXT("false"));
	Json += TEXT("  \"peaks\": [\n");

	for (int32 i = 0; i < Chromatogram.Peaks.Num(); ++i)
	{
		const FChromatographicPeak& P = Chromatogram.Peaks[i];
		const double Rs = (i < Chromatogram.PeakResolutions.Num()) ? Chromatogram.PeakResolutions[i] : 0.0;
		Json += FString::Printf(TEXT("    {\"compound\": \"%s\", \"retention_time_s\": %.2f, \"width_s\": %.2f, \"area\": %.1f, \"k_prime\": %.2f, \"resolution\": %.2f}%s\n"),
			*P.CompoundId, P.RetentionTimeSeconds, P.PeakWidthSeconds, P.PeakArea, P.RetentionFactor, Rs,
			(i + 1 < Chromatogram.Peaks.Num()) ? TEXT(",") : TEXT(""));
	}

	Json += TEXT("  ]\n}");
	return Json;
}
