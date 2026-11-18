// Copyright Epic Games, Inc. All Rights Reserved.

#include "Analytical/ThermalAnalysisModel.h"

double FThermalAnalysisModel::CalculateHeatingRateShift(double BasePeakTempC, double HeatingRateCPerMin, double ReferenceRateCPerMin)
{
	const double Rate = FMath::Max(0.1, HeatingRateCPerMin);
	const double RefRate = FMath::Max(0.1, ReferenceRateCPerMin);
	const double BetaFactor = 8.5; // Non-isothermal kinetic shift factor (deg C per ln ratio)
	return BasePeakTempC + (BetaFactor * FMath::Loge(Rate / RefRate));
}

FDSCCurve FThermalAnalysisModel::SimulateDSC(
	const FString& MaterialId,
	double StartTempC,
	double EndTempC,
	double HeatingRateCPerMin,
	bool bModulated)
{
	FDSCCurve Curve;
	Curve.SampleId = MaterialId;
	Curve.HeatingRateCPerMin = HeatingRateCPerMin;

	const double Shift = CalculateHeatingRateShift(0.0, HeatingRateCPerMin, 10.0);

	if (MaterialId.Contains(TEXT("Aspirin")))
	{
		FDSCEvent Melt;
		Melt.TransitionType = EThermalTransitionType::Melting_Tm;
		Melt.OnsetTemperatureC = 134.0 + Shift;
		Melt.PeakTemperatureC = 138.0 + Shift;
		Melt.EnthalpyJoulesPerGram = 178.5; // Endothermic melting
		Melt.bIsExothermic = false;
		Melt.Description = TEXT("Acetylsalicylic acid crystal melting endotherm");
		Curve.DetectedTransitions.Add(Melt);
	}
	else if (MaterialId.Contains(TEXT("Calcium_Oxalate")))
	{
		FDSCEvent Dehydration;
		Dehydration.TransitionType = EThermalTransitionType::Desolvation_Dehydrate;
		Dehydration.OnsetTemperatureC = 120.0 + Shift;
		Dehydration.PeakTemperatureC = 155.0 + Shift;
		Dehydration.EnthalpyJoulesPerGram = 385.0;
		Dehydration.bIsExothermic = false;
		Dehydration.Description = TEXT("Endothermic monohydrate desorption");
		Curve.DetectedTransitions.Add(Dehydration);
	}
	else
	{
		// Polymer / Amorphous standard benchmark
		FDSCEvent Tg;
		Tg.TransitionType = EThermalTransitionType::GlassTransition_Tg;
		Tg.OnsetTemperatureC = 72.0 + Shift;
		Tg.PeakTemperatureC = 75.0 + Shift;
		Tg.HeatCapacityStepChange = 0.35; // J/(g*K)
		Tg.Description = TEXT("Glass transition baseline step (Delta Cp)");
		Curve.DetectedTransitions.Add(Tg);

		FDSCEvent Tc;
		Tc.TransitionType = EThermalTransitionType::Crystallization_Tc;
		Tc.OnsetTemperatureC = 128.0 + Shift;
		Tc.PeakTemperatureC = 134.0 + Shift;
		Tc.EnthalpyJoulesPerGram = 28.0;
		Tc.bIsExothermic = true;
		Tc.Description = TEXT("Exothermic cold crystallization");
		Curve.DetectedTransitions.Add(Tc);

		FDSCEvent Tm;
		Tm.TransitionType = EThermalTransitionType::Melting_Tm;
		Tm.OnsetTemperatureC = 250.0 + Shift;
		Tm.PeakTemperatureC = 255.0 + Shift;
		Tm.EnthalpyJoulesPerGram = 45.0;
		Tm.bIsExothermic = false;
		Tm.Description = TEXT("Polymer melting endotherm");
		Curve.DetectedTransitions.Add(Tm);
	}

	// Synthesize continuous heat flow curves
	const int32 NumPoints = 551;
	Curve.TemperatureArrayC.SetNumZeroed(NumPoints);
	Curve.TotalHeatFlowMw.SetNumZeroed(NumPoints);
	Curve.ReversingHeatFlowMw.SetNumZeroed(NumPoints);
	Curve.NonReversingHeatFlowMw.SetNumZeroed(NumPoints);

	const double TempStep = (EndTempC - StartTempC) / static_cast<double>(NumPoints - 1);
	for (int32 i = 0; i < NumPoints; ++i)
	{
		const double T = StartTempC + (i * TempStep);
		Curve.TemperatureArrayC[i] = static_cast<float>(T);

		double BaselineCp = 1.20 + (0.002 * T);
		double TotalHF = BaselineCp;
		double RevHF = BaselineCp;
		double NonRevHF = 0.0;

		for (const FDSCEvent& Ev : Curve.DetectedTransitions)
		{
			if (Ev.TransitionType == EThermalTransitionType::GlassTransition_Tg)
			{
				// Sigmoidal step change in heat capacity
				const double StepSigmoid = 1.0 / (1.0 + FMath::Exp(-(T - Ev.PeakTemperatureC) / 2.0));
				const double StepVal = Ev.HeatCapacityStepChange * StepSigmoid;
				TotalHF += StepVal;
				RevHF += StepVal; // Tg is thermodynamic/reversing
			}
			else
			{
				const double Width = 4.0;
				const double Diff = (T - Ev.PeakTemperatureC) / Width;
				const double PeakVal = (Ev.EnthalpyJoulesPerGram / 5.0) * FMath::Exp(-0.5 * Diff * Diff);
				const double Sign = Ev.bIsExothermic ? 1.0 : -1.0;

				TotalHF += (Sign * PeakVal);
				if (Ev.TransitionType == EThermalTransitionType::Melting_Tm)
				{
					RevHF += (Sign * PeakVal);
				}
				else
				{
					NonRevHF += (Sign * PeakVal); // Crystallization is kinetic/non-reversing
				}
			}
		}

		Curve.TotalHeatFlowMw[i] = static_cast<float>(TotalHF);
		Curve.ReversingHeatFlowMw[i] = static_cast<float>(RevHF);
		Curve.NonReversingHeatFlowMw[i] = static_cast<float>(NonRevHF);
	}

	return Curve;
}

FTGACurve FThermalAnalysisModel::SimulateTGA(
	const FString& MaterialId,
	double InitialMassMg,
	double StartTempC,
	double EndTempC,
	double HeatingRateCPerMin)
{
	FTGACurve Curve;
	Curve.SampleId = MaterialId;
	Curve.InitialMassMg = InitialMassMg;
	Curve.HeatingRateCPerMin = HeatingRateCPerMin;

	const double Shift = CalculateHeatingRateShift(0.0, HeatingRateCPerMin, 10.0);

	if (MaterialId.Contains(TEXT("Calcium_Oxalate")) || MaterialId.Contains(TEXT("CaC2O4")))
	{
		// Step 1: Dehydration: CaC2O4*H2O -> CaC2O4 + H2O (12.33% stoichiometric loss)
		FTGAStep Step1;
		Step1.OnsetTemperatureC = 110.0 + Shift;
		Step1.MidpointTemperatureC = 150.0 + Shift;
		Step1.EndTemperatureC = 185.0 + Shift;
		Step1.MassLossPercent = 12.33;
		Step1.StoichiometricMolecularWeightLost = 18.015;
		Step1.EvolvedGasSpecies = TEXT("H2O");
		Curve.DetectedSteps.Add(Step1);

		// Step 2: Elimination: CaC2O4 -> CaCO3 + CO (19.17% stoichiometric loss)
		FTGAStep Step2;
		Step2.OnsetTemperatureC = 415.0 + Shift;
		Step2.MidpointTemperatureC = 465.0 + Shift;
		Step2.EndTemperatureC = 505.0 + Shift;
		Step2.MassLossPercent = 19.17;
		Step2.StoichiometricMolecularWeightLost = 28.010;
		Step2.EvolvedGasSpecies = TEXT("CO");
		Curve.DetectedSteps.Add(Step2);

		// Step 3: Calcination: CaCO3 -> CaO + CO2 (30.12% stoichiometric loss)
		FTGAStep Step3;
		Step3.OnsetTemperatureC = 660.0 + Shift;
		Step3.MidpointTemperatureC = 730.0 + Shift;
		Step3.EndTemperatureC = 785.0 + Shift;
		Step3.MassLossPercent = 30.12;
		Step3.StoichiometricMolecularWeightLost = 44.010;
		Step3.EvolvedGasSpecies = TEXT("CO2");
		Curve.DetectedSteps.Add(Step3);

		Curve.FinalResiduePercent = 100.0 - (12.33 + 19.17 + 30.12); // ~38.38% (CaO)
	}
	else
	{
		// Generic one-step organic decomposition
		FTGAStep Step1;
		Step1.OnsetTemperatureC = 220.0 + Shift;
		Step1.MidpointTemperatureC = 280.0 + Shift;
		Step1.EndTemperatureC = 350.0 + Shift;
		Step1.MassLossPercent = 85.0;
		Step1.StoichiometricMolecularWeightLost = 150.0;
		Step1.EvolvedGasSpecies = TEXT("Organics/CO2");
		Curve.DetectedSteps.Add(Step1);

		Curve.FinalResiduePercent = 15.0;
	}

	// Synthesize percent mass remaining and DTG derivative curves
	const int32 NumPoints = 801;
	Curve.TemperatureArrayC.SetNumZeroed(NumPoints);
	Curve.PercentMassRemaining.SetNumZeroed(NumPoints);
	Curve.DerivativeMassLoss.SetNumZeroed(NumPoints);

	const double TempStep = (EndTempC - StartTempC) / static_cast<double>(NumPoints - 1);

	for (int32 i = 0; i < NumPoints; ++i)
	{
		const double T = StartTempC + (i * TempStep);
		Curve.TemperatureArrayC[i] = static_cast<float>(T);

		double MassLostSoFar = 0.0;
		double DtgSignal = 0.0;

		for (const FTGAStep& Step : Curve.DetectedSteps)
		{
			const double SigmoidWidth = 10.0;
			const double Progress = 1.0 / (1.0 + FMath::Exp(-(T - Step.MidpointTemperatureC) / SigmoidWidth));
			MassLostSoFar += Step.MassLossPercent * Progress;

			// Derivative of sigmoid
			const double DProgress = Progress * (1.0 - Progress) / SigmoidWidth;
			DtgSignal += Step.MassLossPercent * DProgress;
		}

		Curve.PercentMassRemaining[i] = static_cast<float>(FMath::Clamp(100.0 - MassLostSoFar, Curve.FinalResiduePercent, 100.0));
		Curve.DerivativeMassLoss[i] = static_cast<float>(DtgSignal);
	}

	return Curve;
}

FString FThermalAnalysisModel::SerializeToStandardFormat(const FDSCCurve& DscCurve, const FTGACurve& TgaCurve, const FString& InstrumentId, const FString& OperatorName)
{
	FString Json;
	Json += TEXT("{\n");
	Json += FString::Printf(TEXT("  \"instrument_id\": \"%s\",\n"), *InstrumentId);
	Json += FString::Printf(TEXT("  \"operator\": \"%s\",\n"), *OperatorName);
	Json += FString::Printf(TEXT("  \"dsc_sample\": \"%s\",\n"), *DscCurve.SampleId);
	Json += FString::Printf(TEXT("  \"dsc_heating_rate\": %.1f,\n"), DscCurve.HeatingRateCPerMin);
	Json += TEXT("  \"dsc_events\": [\n");

	for (int32 i = 0; i < DscCurve.DetectedTransitions.Num(); ++i)
	{
		const FDSCEvent& Ev = DscCurve.DetectedTransitions[i];
		Json += FString::Printf(TEXT("    {\"onset_c\": %.1f, \"peak_c\": %.1f, \"enthalpy_j_g\": %.1f, \"desc\": \"%s\"}%s\n"),
			Ev.OnsetTemperatureC, Ev.PeakTemperatureC, Ev.EnthalpyJoulesPerGram, *Ev.Description,
			(i + 1 < DscCurve.DetectedTransitions.Num()) ? TEXT(",") : TEXT(""));
	}

	Json += TEXT("  ],\n");
	Json += FString::Printf(TEXT("  \"tga_sample\": \"%s\",\n"), *TgaCurve.SampleId);
	Json += FString::Printf(TEXT("  \"tga_initial_mass_mg\": %.2f,\n"), TgaCurve.InitialMassMg);
	Json += FString::Printf(TEXT("  \"tga_final_residue_percent\": %.2f,\n"), TgaCurve.FinalResiduePercent);
	Json += TEXT("  \"tga_steps\": [\n");

	for (int32 i = 0; i < TgaCurve.DetectedSteps.Num(); ++i)
	{
		const FTGAStep& Step = TgaCurve.DetectedSteps[i];
		Json += FString::Printf(TEXT("    {\"midpoint_c\": %.1f, \"loss_percent\": %.2f, \"gas\": \"%s\"}%s\n"),
			Step.MidpointTemperatureC, Step.MassLossPercent, *Step.EvolvedGasSpecies,
			(i + 1 < TgaCurve.DetectedSteps.Num()) ? TEXT(",") : TEXT(""));
	}

	Json += TEXT("  ]\n}");
	return Json;
}
