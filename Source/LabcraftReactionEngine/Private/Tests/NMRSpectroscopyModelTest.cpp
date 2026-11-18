// Copyright Epic Games, Inc. All Rights Reserved.

#include "Misc/AutomationTest.h"
#include "Analytical/NMRSpectrometerModel.h"
#include "Analytical/OpticalSpectroscopyModel.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * TC-ANALYTICAL-002-A: NMR transient scan accumulation and SNR scaling (SNR_N = SNR_1 * sqrt(N)).
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNMRScanAccumulationSNRTest, "Labcraft.AnalyticalInstruments.NMR.ScanAccumulationSNR",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FNMRScanAccumulationSNRTest::RunTest(const FString& Parameters)
{
	const double BaseSNR = 5.0;

	// 1. Single scan (N=1): SNR = 5.0 * sqrt(1) = 5.0
	const double SNR1 = FNMRSpectrometerModel::CalculateEffectiveSNR(BaseSNR, 1);
	TestNearlyEqual(TEXT("N=1 yields base SNR 5.0"), SNR1, 5.0, 1.0e-5);

	// 2. 64 scans: SNR = 5.0 * sqrt(64) = 40.0
	const double SNR64 = FNMRSpectrometerModel::CalculateEffectiveSNR(BaseSNR, 64);
	TestNearlyEqual(TEXT("N=64 yields SNR 40.0"), SNR64, 40.0, 1.0e-5);

	// 3. 256 scans: SNR = 5.0 * sqrt(256) = 80.0
	const double SNR256 = FNMRSpectrometerModel::CalculateEffectiveSNR(BaseSNR, 256);
	TestNearlyEqual(TEXT("N=256 yields SNR 80.0"), SNR256, 80.0, 1.0e-5);

	// 4. Verify baseline noise reduction in synthesized spectra
	FNMR1DSpectrum SpecN1 = FNMRSpectrometerModel::Simulate1DSpectrum(TEXT("Ethyl Acetate"), 1, 1.0, 500.0, 512);
	FNMR1DSpectrum SpecN64 = FNMRSpectrometerModel::Simulate1DSpectrum(TEXT("Ethyl Acetate"), 64, 1.0, 500.0, 512);

	TestNearlyEqual(TEXT("N=1 noise RMS is 0.08"), SpecN1.BaselineNoiseRMS, 0.08, 1.0e-4);
	TestNearlyEqual(TEXT("N=64 noise RMS is 0.01"), SpecN64.BaselineNoiseRMS, 0.01, 1.0e-4);
	TestTrue(TEXT("N=64 noise is 8x lower than N=1"), SpecN64.BaselineNoiseRMS < SpecN1.BaselineNoiseRMS);

	return true;
}

/**
 * TC-ANALYTICAL-002-B: Beer-Lambert optical absorbance and photodiode detector saturation (A > 2.50).
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOpticalBeerLambertSaturationTest, "Labcraft.AnalyticalInstruments.Spectroscopy.BeerLambertAndSaturation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FOpticalBeerLambertSaturationTest::RunTest(const FString& Parameters)
{
	const double Epsilon = 50000.0; // 50,000 M^-1 cm^-1
	const double HighConc = 6.0e-5;  // 6.0 * 10^-5 M

	// Case 1: Standard 1.0 cm path length cuvette -> Theoretical A = 50,000 * 6.0e-5 * 1.0 = 3.00
	const double TheoreticalA1 = FOpticalSpectroscopyModel::CalculateBeerLambertAbsorbance(Epsilon, HighConc, 1.0);
	TestNearlyEqual(TEXT("Theoretical A = 3.00"), TheoreticalA1, 3.0, 1.0e-5);
	TestTrue(TEXT("Theoretical A exceeds saturation threshold (2.50)"), FOpticalSpectroscopyModel::IsDetectorSaturated(TheoreticalA1));

	// Simulate spectrum for high-extinction standard dye
	FUVVisSpectrum SaturatedSpec = FOpticalSpectroscopyModel::SimulateUVVisSpectrum(TEXT("High_Extinction_Standard"), HighConc, 1.0);
	TestTrue(TEXT("Spectrum flagged as saturated"), SaturatedSpec.bIsSaturated);
	TestNearlyEqual(TEXT("Measured peak absorbance clamped to 2.50"), SaturatedSpec.MeasuredPeakAbsorbance, 2.50, 0.05);
	TestTrue(TEXT("Quality flags contain Saturated bit"), (SaturatedSpec.QualityFlags & static_cast<uint8>(EOpticalQualityFlags::Saturated)) != 0);

	// Case 2: Switch to short 0.1 cm optical path length -> Theoretical A = 50,000 * 6.0e-5 * 0.1 = 0.30
	const double TheoreticalA2 = FOpticalSpectroscopyModel::CalculateBeerLambertAbsorbance(Epsilon, HighConc, 0.1);
	TestNearlyEqual(TEXT("Theoretical A with 0.1 cm cell is 0.30"), TheoreticalA2, 0.30, 1.0e-5);
	TestFalse(TEXT("Not saturated with short path length"), FOpticalSpectroscopyModel::IsDetectorSaturated(TheoreticalA2));

	FUVVisSpectrum LinearSpec = FOpticalSpectroscopyModel::SimulateUVVisSpectrum(TEXT("High_Extinction_Standard"), HighConc, 0.1);
	TestFalse(TEXT("Spectrum with 0.1 cm cell is not saturated"), LinearSpec.bIsSaturated);
	TestNearlyEqual(TEXT("Measured peak matches theoretical 0.30"), LinearSpec.MeasuredPeakAbsorbance, 0.30, 0.05);
	TestEqual(TEXT("Quality flags clean (Valid)"), LinearSpec.QualityFlags, static_cast<uint8>(EOpticalQualityFlags::Valid));

	return true;
}

/**
 * TC-ANALYTICAL-002-C: 1D 1H NMR multiplet splitting, scalar J-coupling, and magnetic field shimming.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNMRMultipletSplittingShimmingTest, "Labcraft.AnalyticalInstruments.NMR.MultipletSplittingAndShimming",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FNMRMultipletSplittingShimmingTest::RunTest(const FString& Parameters)
{
	// Predict 1H peaks for Ethyl Acetate
	TArray<FNMR1HPeak> Peaks = FNMRSpectrometerModel::Predict1HPeaks(TEXT("Ethyl Acetate"));
	TestEqual(TEXT("Ethyl acetate has 3 resolved peak groups"), Peaks.Num(), 3);

	if (Peaks.Num() >= 3)
	{
		// Peak 0: Ester -CH2- quartet at 4.12 ppm, 2H, J = 7.1 Hz
		TestNearlyEqual(TEXT("Ester CH2 shift is 4.12 ppm"), Peaks[0].ChemicalShiftPpm, 4.12, 0.05);
		TestEqual(TEXT("Ester CH2 multiplicity is Quartet"), Peaks[0].Multiplicity, ENMRMultiplicity::Quartet);
		TestEqual(TEXT("Ester CH2 integral is 2H"), Peaks[0].Integral, 2.0);
		TestNearlyEqual(TEXT("Ester CH2 coupling is 7.1 Hz"), Peaks[0].JCouplingHz, 7.1, 0.1);

		// Peak 1: Acetate -CH3 singlet at 2.05 ppm, 3H
		TestNearlyEqual(TEXT("Acetate CH3 shift is 2.05 ppm"), Peaks[1].ChemicalShiftPpm, 2.05, 0.05);
		TestEqual(TEXT("Acetate CH3 multiplicity is Singlet"), Peaks[1].Multiplicity, ENMRMultiplicity::Singlet);
		TestEqual(TEXT("Acetate CH3 integral is 3H"), Peaks[1].Integral, 3.0);

		// Peak 2: Ethyl -CH3 triplet at 1.26 ppm, 3H, J = 7.1 Hz
		TestNearlyEqual(TEXT("Ethyl CH3 shift is 1.26 ppm"), Peaks[2].ChemicalShiftPpm, 1.26, 0.05);
		TestEqual(TEXT("Ethyl CH3 multiplicity is Triplet"), Peaks[2].Multiplicity, ENMRMultiplicity::Triplet);
		TestEqual(TEXT("Ethyl CH3 integral is 3H"), Peaks[2].Integral, 3.0);
		TestNearlyEqual(TEXT("Ethyl CH3 coupling is 7.1 Hz"), Peaks[2].JCouplingHz, 7.1, 0.1);
	}

	// Shimming test
	const double OptimalLinewidth = FNMRSpectrometerModel::CalculateLinewidthHz(1.0);
	TestNearlyEqual(TEXT("Optimal shim quality (1.0) achieves 0.50 Hz linewidth"), OptimalLinewidth, 0.50, 1.0e-5);

	const double DeShimmedLinewidth = FNMRSpectrometerModel::CalculateLinewidthHz(0.0);
	TestNearlyEqual(TEXT("De-shimmed magnet (0.0) yields broad 3.50 Hz linewidth"), DeShimmedLinewidth, 3.50, 1.0e-5);
	TestTrue(TEXT("De-shimmed linewidth is broader than optimal"), DeShimmedLinewidth > OptimalLinewidth);

	return true;
}

/**
 * TC-ANALYTICAL-002-D: FTIR vibrational absorption functional group bands and transmittance curve.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOpticalFTIRFunctionalGroupsTest, "Labcraft.AnalyticalInstruments.Spectroscopy.FTIRFunctionalGroups",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FOpticalFTIRFunctionalGroupsTest::RunTest(const FString& Parameters)
{
	FFTIRSpectrum Spectrum = FOpticalSpectroscopyModel::SimulateFTIRSpectrum(TEXT("Aspirin"), 1.0, 1801);

	// Verify key diagnostic bands
	TestTrue(TEXT("Aspirin spectrum contains bands"), Spectrum.Bands.Num() >= 5);

	bool bFoundEsterCarbonyl = false;
	bool bFoundAcidCarbonyl = false;
	bool bFoundBroadOH = false;

	for (const FFTIRBand& Band : Spectrum.Bands)
	{
		if (FMath::IsNearlyEqual(Band.WavenumberCm1, 1750.0, 10.0))
		{
			bFoundEsterCarbonyl = true;
		}
		if (FMath::IsNearlyEqual(Band.WavenumberCm1, 1685.0, 10.0))
		{
			bFoundAcidCarbonyl = true;
		}
		if (FMath::IsNearlyEqual(Band.WavenumberCm1, 2900.0, 100.0) && Band.FWHMCm1 > 200.0)
		{
			bFoundBroadOH = true;
		}
	}

	TestTrue(TEXT("Found ester C=O stretch at ~1750 cm^-1"), bFoundEsterCarbonyl);
	TestTrue(TEXT("Found carboxylic acid C=O stretch at ~1685 cm^-1"), bFoundAcidCarbonyl);
	TestTrue(TEXT("Found broad carboxylic O-H envelope"), bFoundBroadOH);

	// Baseline transmittance at 4000 cm^-1 should be high (> 90%)
	TestTrue(TEXT("Baseline transmittance at 4000 cm^-1 is high"), Spectrum.TransmittanceCurve[0] > 90.0f);

	return true;
}

/**
 * TC-ANALYTICAL-002-E: 2D Heteronuclear Single Quantum Coherence (HSQC) 1H-13C cross-peak generation.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNMR2DHSQCCorrelationTest, "Labcraft.AnalyticalInstruments.NMR.2D_HSQCCorrelation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FNMR2DHSQCCorrelationTest::RunTest(const FString& Parameters)
{
	TArray<FHSQCCrossPeak> CrossPeaks = FNMRSpectrometerModel::GenerateHSQCCrossPeaks(TEXT("Ethyl Acetate"));

	// Ethyl acetate has 3 protonated carbons: ester CH2, acetate CH3, ethyl CH3
	TestEqual(TEXT("Ethyl acetate has 3 HSQC cross-peaks"), CrossPeaks.Num(), 3);

	bool bFoundEsterCH2 = false;
	bool bFoundAcetateCH3 = false;
	bool bFoundEthylCH3 = false;

	for (const FHSQCCrossPeak& Peak : CrossPeaks)
	{
		// Ester CH2: 1H at 4.12 ppm, 13C at 60.5 ppm, Phase = -1
		if (FMath::IsNearlyEqual(Peak.ProtonShiftPpm, 4.12, 0.05) && FMath::IsNearlyEqual(Peak.CarbonShiftPpm, 60.5, 0.5))
		{
			bFoundEsterCH2 = true;
			TestEqual(TEXT("Ester CH2 has negative phase (-1) in edited HSQC"), Peak.MultiplicityPhase, -1);
		}

		// Acetate CH3: 1H at 2.05 ppm, 13C at 20.8 ppm, Phase = +1
		if (FMath::IsNearlyEqual(Peak.ProtonShiftPpm, 2.05, 0.05) && FMath::IsNearlyEqual(Peak.CarbonShiftPpm, 20.8, 0.5))
		{
			bFoundAcetateCH3 = true;
			TestEqual(TEXT("Acetate CH3 has positive phase (+1) in edited HSQC"), Peak.MultiplicityPhase, 1);
		}

		// Ethyl CH3: 1H at 1.26 ppm, 13C at 14.2 ppm, Phase = +1
		if (FMath::IsNearlyEqual(Peak.ProtonShiftPpm, 1.26, 0.05) && FMath::IsNearlyEqual(Peak.CarbonShiftPpm, 14.2, 0.5))
		{
			bFoundEthylCH3 = true;
			TestEqual(TEXT("Ethyl CH3 has positive phase (+1) in edited HSQC"), Peak.MultiplicityPhase, 1);
		}
	}

	TestTrue(TEXT("Found Ester CH2 cross-peak (4.12, 60.5)"), bFoundEsterCH2);
	TestTrue(TEXT("Found Acetate CH3 cross-peak (2.05, 20.8)"), bFoundAcetateCH3);
	TestTrue(TEXT("Found Ethyl CH3 cross-peak (1.26, 14.2)"), bFoundEthylCH3);

	// Quaternary carbonyl carbon (171.2 ppm) must NOT appear in HSQC
	for (const FHSQCCrossPeak& Peak : CrossPeaks)
	{
		TestFalse(TEXT("No HSQC cross-peak for quaternary carbonyl at 171.2 ppm"), FMath::IsNearlyEqual(Peak.CarbonShiftPpm, 171.2, 2.0));
	}

	return true;
}

#endif
