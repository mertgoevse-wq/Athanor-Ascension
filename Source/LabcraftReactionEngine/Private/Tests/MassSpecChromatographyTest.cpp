// Copyright Epic Games, Inc. All Rights Reserved.

#include "Misc/AutomationTest.h"
#include "Analytical/MassSpectrometryModel.h"
#include "Analytical/ChromatographyModel.h"
#include "Analytical/ThermalAnalysisModel.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * TC-ANALYTICAL-003-A: HRMS Orbitrap accurate mass calculation, ppm tolerance (<= 2.0 ppm), and formula assignment.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHRMSAccurateMassTest, "Labcraft.AnalyticalInstruments.MassSpec.HRMSAccurateMass",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FHRMSAccurateMassTest::RunTest(const FString& Parameters)
{
	const FString TargetFormula = TEXT("C16H19N3O4S");

	// 1. Calculate theoretical monoisotopic mass for [M+H]+
	const double TheoreticalMz = FMassSpectrometryModel::CalculateAccurateMonoisotopicMass(TargetFormula, 1, false);

	// Theoretical mass for C16H19N3O4S [M+H]+:
	// 16*12.0 + 19*1.007825032 + 3*14.003074004 + 4*15.994914620 + 1*31.972071174 + 1.007825032 - 0.00054858
	// = 350.116904 Da
	TestNearlyEqual(TEXT("Theoretical monoisotopic m/z is 350.1169"), TheoreticalMz, 350.116904, 0.0005);

	// 2. Calibrated lock-mass simulation (0.5 ppm drift)
	const double CalibratedObservedMz = TheoreticalMz * (1.0 + (0.5 * 1.0e-6));
	const double CalibratedErrorPpm = FMassSpectrometryModel::CalculatePpmError(CalibratedObservedMz, TheoreticalMz);
	TestTrue(TEXT("Calibrated mass error is <= 2.0 ppm"), CalibratedErrorPpm <= 2.0);
	TestTrue(TEXT("Matches accurate mass tolerance"), FMassSpectrometryModel::IsAccurateMassMatch(CalibratedObservedMz, TheoreticalMz, 2.0));

	// 3. Uncalibrated / drifted instrument simulation (15.0 ppm drift)
	const double DriftedObservedMz = TheoreticalMz * (1.0 + (15.0 * 1.0e-6));
	const double DriftedErrorPpm = FMassSpectrometryModel::CalculatePpmError(DriftedObservedMz, TheoreticalMz);
	TestNearlyEqual(TEXT("Drifted mass error is 15.0 ppm"), DriftedErrorPpm, 15.0, 0.1);
	TestFalse(TEXT("Drifted mass fails <= 2.0 ppm tolerance"), FMassSpectrometryModel::IsAccurateMassMatch(DriftedObservedMz, TheoreticalMz, 2.0));

	// 4. Formula candidate identification ranking
	TArray<FHRMSCandidate> Candidates = FMassSpectrometryModel::IdentifyFormulaCandidates(CalibratedObservedMz, 2.0);
	TestTrue(TEXT("Found at least 1 candidate formula"), Candidates.Num() >= 1);
	if (Candidates.Num() > 0)
	{
		TestEqual(TEXT("Top candidate is target formula"), Candidates[0].ChemicalFormula, TargetFormula);
		TestTrue(TEXT("Top candidate score is high (> 80.0)"), Candidates[0].Score > 80.0);
	}

	return true;
}

/**
 * TC-ANALYTICAL-003-B: UHPLC chromatographic peak resolution threshold (Rs = 2(tR2 - tR1)/(W1 + W2)).
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FUHPLCResolutionTest, "Labcraft.AnalyticalInstruments.Chromatography.UHPLCResolution",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FUHPLCResolutionTest::RunTest(const FString& Parameters)
{
	const double W1 = 4.0; // seconds
	const double W2 = 4.0; // seconds
	const double tR1 = 120.0; // seconds

	// Case 1: tR2 = 126.0s -> Rs = 2 * (126 - 120) / (4 + 4) = 12.0 / 8.0 = 1.50 (Baseline resolved)
	const double RsBaseline = FChromatographyModel::CalculatePeakResolution(tR1, 126.0, W1, W2);
	TestNearlyEqual(TEXT("Rs = 1.50 for tR2 = 126.0s"), RsBaseline, 1.50, 1.0e-5);
	TestTrue(TEXT("Rs = 1.50 is baseline resolved"), FChromatographyModel::IsBaselineResolved(RsBaseline, 1.50));

	// Case 2: tR2 = 124.0s -> Rs = 2 * (124 - 120) / 8.0 = 8.0 / 8.0 = 1.00 (Incomplete separation)
	const double RsCoElution = FChromatographyModel::CalculatePeakResolution(tR1, 124.0, W1, W2);
	TestNearlyEqual(TEXT("Rs = 1.00 for tR2 = 124.0s"), RsCoElution, 1.00, 1.0e-5);
	TestFalse(TEXT("Rs = 1.00 is NOT baseline resolved"), FChromatographyModel::IsBaselineResolved(RsCoElution, 1.50));

	// Case 3: Verify mixture simulation flags
	TArray<FString> Mixture = { TEXT("Aspirin"), TEXT("Impurity_A") };
	TArray<double> Concs = { 1.0e-4, 2.0e-5 };

	FChromatogram Chromatogram = FChromatographyModel::SimulateUHPLCMixture(Mixture, Concs, 0.40, 30.0, 25000);
	TestEqual(TEXT("Chromatogram resolves 2 peaks"), Chromatogram.Peaks.Num(), 2);
	TestTrue(TEXT("Peak resolution list populated"), Chromatogram.PeakResolutions.Num() >= 1);

	return true;
}

/**
 * TC-ANALYTICAL-003-C: TGA stoichiometric mass loss verification for calcium oxalate monohydrate (CaC2O4*H2O).
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTGAStoichiometricLossTest, "Labcraft.AnalyticalInstruments.Thermal.TGAStoichiometricLoss",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FTGAStoichiometricLossTest::RunTest(const FString& Parameters)
{
	// 1. Simulate TGA at standard 10 deg C/min heating rate
	FTGACurve Curve10 = FThermalAnalysisModel::SimulateTGA(TEXT("Calcium_Oxalate_Monohydrate"), 10.0, 25.0, 800.0, 10.0);

	TestEqual(TEXT("Calcium oxalate has 3 distinct decomposition steps"), Curve10.DetectedSteps.Num(), 3);

	if (Curve10.DetectedSteps.Num() >= 3)
	{
		// Step 1: Dehydration CaC2O4*H2O -> CaC2O4 + H2O (12.33% loss)
		const FTGAStep& Step1 = Curve10.DetectedSteps[0];
		TestNearlyEqual(TEXT("Step 1 mass loss is 12.33% (H2O)"), Step1.MassLossPercent, 12.33, 0.05);
		TestTrue(TEXT("Step 1 occurs between 100 and 190 C"), Step1.OnsetTemperatureC >= 100.0 && Step1.EndTemperatureC <= 195.0);
		TestEqual(TEXT("Step 1 gas is H2O"), Step1.EvolvedGasSpecies, TEXT("H2O"));

		// Step 2: Carbon monoxide loss CaC2O4 -> CaCO3 + CO (19.17% loss)
		const FTGAStep& Step2 = Curve10.DetectedSteps[1];
		TestNearlyEqual(TEXT("Step 2 mass loss is 19.17% (CO)"), Step2.MassLossPercent, 19.17, 0.05);
		TestEqual(TEXT("Step 2 gas is CO"), Step2.EvolvedGasSpecies, TEXT("CO"));

		// Step 3: Carbon dioxide loss CaCO3 -> CaO + CO2 (30.12% loss)
		const FTGAStep& Step3 = Curve10.DetectedSteps[2];
		TestNearlyEqual(TEXT("Step 3 mass loss is 30.12% (CO2)"), Step3.MassLossPercent, 30.12, 0.05);
		TestEqual(TEXT("Step 3 gas is CO2"), Step3.EvolvedGasSpecies, TEXT("CO2"));
	}

	TestNearlyEqual(TEXT("Final CaO residue is 38.38%"), Curve10.FinalResiduePercent, 38.38, 0.1);

	// 2. Kinetic temperature shift test: 50 deg C/min vs 10 deg C/min
	FTGACurve Curve50 = FThermalAnalysisModel::SimulateTGA(TEXT("Calcium_Oxalate_Monohydrate"), 10.0, 25.0, 800.0, 50.0);
	if (Curve50.DetectedSteps.Num() >= 1 && Curve10.DetectedSteps.Num() >= 1)
	{
		const double Shift = Curve50.DetectedSteps[0].MidpointTemperatureC - Curve10.DetectedSteps[0].MidpointTemperatureC;
		TestTrue(TEXT("50 C/min shifts dehydration midpoint by 10-18 C"), Shift >= 10.0 && Shift <= 18.0);
	}

	return true;
}

/**
 * TC-ANALYTICAL-003-D: 70 eV Electron Ionization (EI) mass spectrometry fragmentation patterns (NIST profiles).
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGCMSFragmentationTest, "Labcraft.AnalyticalInstruments.MassSpec.GCMSFragmentation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGCMSFragmentationTest::RunTest(const FString& Parameters)
{
	// 1. Ethyl Acetate (C4H8O2, MW = 88.05)
	FMassSpectrum EtOAC = FMassSpectrometryModel::SimulateEIMassSpectrum(TEXT("Ethyl Acetate"), 70.0);
	TestEqual(TEXT("Base peak m/z is 43.02 ([CH3CO]+)"), EtOAC.BasePeakMz, 43.02);

	bool bFoundMolecularIon = false;
	bool bFoundAlphaCleavage = false;
	bool bFoundBasePeak = false;

	for (const FMassSpecPeak& P : EtOAC.Peaks)
	{
		if (FMath::IsNearlyEqual(P.MassToCharge, 88.05, 0.1))
		{
			bFoundMolecularIon = true;
		}
		if (FMath::IsNearlyEqual(P.MassToCharge, 73.03, 0.1))
		{
			bFoundAlphaCleavage = true; // [M-15]+ loss of methyl
		}
		if (FMath::IsNearlyEqual(P.MassToCharge, 43.02, 0.1) && P.RelativeAbundance >= 99.9)
		{
			bFoundBasePeak = true;
		}
	}

	TestTrue(TEXT("Found Ethyl Acetate molecular ion [M]+. at 88"), bFoundMolecularIon);
	TestTrue(TEXT("Found alpha-cleavage [M-15]+ at 73"), bFoundAlphaCleavage);
	TestTrue(TEXT("Found 100% base peak at 43"), bFoundBasePeak);

	// 2. Toluene (C7H8, MW = 92.06)
	FMassSpectrum Tol = FMassSpectrometryModel::SimulateEIMassSpectrum(TEXT("Toluene"), 70.0);
	TestEqual(TEXT("Toluene base peak is Tropylium (91.05)"), Tol.BasePeakMz, 91.05);

	bool bFoundTropylium = false;
	for (const FMassSpecPeak& P : Tol.Peaks)
	{
		if (FMath::IsNearlyEqual(P.MassToCharge, 91.05, 0.1) && P.RelativeAbundance >= 99.9)
		{
			bFoundTropylium = true;
		}
	}
	TestTrue(TEXT("Found Tropylium cation [C7H7]+ base peak at 91"), bFoundTropylium);

	return true;
}

/**
 * TC-ANALYTICAL-003-E: Comprehensive 2D GCxGC orthogonal separation and DSC heat flow transitions.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGCxGCAndDSCTest, "Labcraft.AnalyticalInstruments.Chromatography.GCxGCAndDSC",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGCxGCAndDSCTest::RunTest(const FString& Parameters)
{
	// 1. GCxGC orthogonal separation
	TArray<FString> Components = { TEXT("Toluene"), TEXT("Phenol") };
	TArray<double> Concs = { 1.0e-3, 1.0e-3 };

	FGCxGCChromatogram2D GC2D = FChromatographyModel::SimulateGCxGCSeparation(Components, Concs, 4.0);
	TestEqual(TEXT("GCxGC separated 2 components"), GC2D.Peaks2D.Num(), 2);

	if (GC2D.Peaks2D.Num() >= 2)
	{
		// Toluene is non-polar -> lower 2D retention; Phenol is polar (H-bond donor) -> higher 2D retention
		const FGCxGCPeak2D& PeakTol = GC2D.Peaks2D[0];
		const FGCxGCPeak2D& PeakPhenol = GC2D.Peaks2D[1];

		TestTrue(TEXT("Phenol has longer 2D polar retention than Toluene"), PeakPhenol.Dimension2RetentionSeconds > PeakTol.Dimension2RetentionSeconds);
	}

	// 2. DSC thermal analysis of standard polymer/amorphous material
	FDSCCurve DSC = FThermalAnalysisModel::SimulateDSC(TEXT("Polymer_Standard"), 25.0, 300.0, 10.0, true);
	TestTrue(TEXT("DSC detected thermal transitions"), DSC.DetectedTransitions.Num() >= 3);

	bool bFoundTg = false;
	bool bFoundTm = false;

	for (const FDSCEvent& Ev : DSC.DetectedTransitions)
	{
		if (Ev.TransitionType == EThermalTransitionType::GlassTransition_Tg)
		{
			bFoundTg = true;
			TestNearlyEqual(TEXT("Tg is ~75 C"), Ev.PeakTemperatureC, 75.0, 2.0);
			TestNearlyEqual(TEXT("Delta Cp is 0.35 J/(g*K)"), Ev.HeatCapacityStepChange, 0.35, 0.05);
		}
		if (Ev.TransitionType == EThermalTransitionType::Melting_Tm)
		{
			bFoundTm = true;
			TestNearlyEqual(TEXT("Tm is ~255 C"), Ev.PeakTemperatureC, 255.0, 2.0);
			TestFalse(TEXT("Melting is endothermic"), Ev.bIsExothermic);
		}
	}

	TestTrue(TEXT("Found glass transition step (Tg) in DSC"), bFoundTg);
	TestTrue(TEXT("Found melting endotherm (Tm) in DSC"), bFoundTm);

	return true;
}

#endif
