// Copyright (c) 2026 Mert Cobanoglu. All Rights Reserved.

#include "Safety/InjuryConditionEvaluator.h"

double UInjuryConditionEvaluator::ComputeCorrosiveKinetics(
	double ExposureDurationSeconds,
	double ConcentrationMolar,
	double TauTissue,
	double CRef,
	double SMax)
{
	if (ExposureDurationSeconds <= 0.0 || ConcentrationMolar <= 0.0 || TauTissue <= 0.0 || CRef <= 0.0)
	{
		return 0.0;
	}

	const double TimeTerm = 1.0 - FMath::Exp(-ExposureDurationSeconds / TauTissue);
	const double ConcentrationRatio = ConcentrationMolar / CRef;
	const double ComputedSeverity = SMax * TimeTerm * ConcentrationRatio;

	return FMath::Clamp(ComputedSeverity, 0.0, 100.0);
}

double UInjuryConditionEvaluator::EvaluateInhalationDose(
	double VaporPpm,
	double IdlhPpm,
	double ExposureSeconds,
	double BreathingRateLPerMin)
{
	if (VaporPpm <= IdlhPpm || ExposureSeconds <= 0.0 || BreathingRateLPerMin <= 0.0)
	{
		return 0.0;
	}

	const double ExcessPpm = VaporPpm - IdlhPpm;
	const double BreathingFactor = BreathingRateLPerMin / 20.0;
	const double DoseIncrement = ExcessPpm * BreathingFactor * ExposureSeconds * 0.2;

	return FMath::Clamp(DoseIncrement, 0.0, 100.0);
}

double UInjuryConditionEvaluator::CalculateDexterityTremorJitter(double HandInjurySeverity)
{
	if (HandInjurySeverity <= 50.0)
	{
		return 0.0;
	}

	const double NormalizedJitter = (HandInjurySeverity - 50.0) / 50.0;
	return FMath::Clamp(NormalizedJitter, 0.0, 1.0);
}

double UInjuryConditionEvaluator::CalculateVisualBlur(double OcularSeverity)
{
	if (OcularSeverity <= 40.0)
	{
		return 0.0;
	}

	const double NormalizedBlur = (OcularSeverity - 40.0) / 60.0;
	return FMath::Clamp(NormalizedBlur, 0.0, 1.0);
}

double UInjuryConditionEvaluator::CalculateStaminaDrainMultiplier(double InhalationSeverity)
{
	if (InhalationSeverity <= 0.0)
	{
		return 1.0;
	}

	const double Multiplier = 1.0 + (1.5 * (FMath::Clamp(InhalationSeverity, 0.0, 100.0) / 100.0));
	return Multiplier;
}

EPlayerConsciousnessState UInjuryConditionEvaluator::EvaluateConsciousness(
	const TArray<FInjuryConditionRecord>& Conditions,
	double CumulativeSystemicToxicity)
{
	if (CumulativeSystemicToxicity >= 100.0)
	{
		return EPlayerConsciousnessState::Incapacitated;
	}

	bool bAnyDazed = false;

	for (const FInjuryConditionRecord& Record : Conditions)
	{
		if (Record.CurrentSeverity >= 100.0)
		{
			return EPlayerConsciousnessState::Incapacitated;
		}
		if (Record.CurrentSeverity >= 70.0)
		{
			bAnyDazed = true;
		}
	}

	return bAnyDazed ? EPlayerConsciousnessState::Dazed : EPlayerConsciousnessState::Conscious;
}

void UInjuryConditionEvaluator::UpdateConditionDebuffs(FInjuryConditionRecord& InOutRecord)
{
	switch (InOutRecord.ConditionType)
	{
	case EInjuryConditionType::OcularTrauma:
		InOutRecord.ActiveDebuffs.VisualBlurIntensity = CalculateVisualBlur(InOutRecord.CurrentSeverity);
		break;

	case EInjuryConditionType::InhalationInjury:
		InOutRecord.ActiveDebuffs.StaminaDrainMultiplier = CalculateStaminaDrainMultiplier(InOutRecord.CurrentSeverity);
		if (InOutRecord.CurrentSeverity > 60.0)
		{
			InOutRecord.ActiveDebuffs.MovementSpeedMultiplier = FMath::Clamp(1.0 - (InOutRecord.CurrentSeverity - 60.0) / 80.0, 0.5, 1.0);
		}
		break;

	case EInjuryConditionType::GlassLaceration:
	case EInjuryConditionType::ThermalBurn:
		InOutRecord.ActiveDebuffs.DexterityTremorAmplitude = CalculateDexterityTremorJitter(InOutRecord.CurrentSeverity);
		break;

	case EInjuryConditionType::ChemicalCorrosion:
		InOutRecord.ActiveDebuffs.DexterityTremorAmplitude = CalculateDexterityTremorJitter(InOutRecord.CurrentSeverity * 0.8);
		break;

	case EInjuryConditionType::AcuteSystemicToxicity:
		if (InOutRecord.CurrentSeverity > 30.0)
		{
			InOutRecord.ActiveDebuffs.MovementSpeedMultiplier = FMath::Clamp(1.0 - (InOutRecord.CurrentSeverity - 30.0) / 100.0, 0.3, 1.0);
			InOutRecord.ActiveDebuffs.VisualBlurIntensity = FMath::Clamp((InOutRecord.CurrentSeverity - 30.0) / 100.0, 0.0, 0.6);
		}
		break;

	default:
		break;
	}
}
