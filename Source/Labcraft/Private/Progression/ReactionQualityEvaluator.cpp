// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#include "Progression/ReactionQualityEvaluator.h"

static double SanitizePercentage(double Value)
{
	if (!FMath::IsFinite(Value))
	{
		return 0.0;
	}
	return FMath::Clamp(Value, 0.0, 100.0);
}

double UReactionQualityEvaluator::EvaluateReactionQuality(const FReactionQualityParameters& Params)
{
	const double Y = SanitizePercentage(Params.YieldPercentage);
	const double P = SanitizePercentage(Params.PurityPercentage);
	const double S = SanitizePercentage(Params.StabilityPercentage);
	const double N = SanitizePercentage(Params.NoveltyPercentage);
	const double E = SanitizePercentage(Params.RigorPercentage);

	// Weighted 5-factor evaluation formula
	const double Q = (0.40 * Y) + (0.30 * P) + (0.15 * S) + (0.10 * N) + (0.05 * E);

	return FMath::Clamp(Q, 0.0, 100.0);
}

double UReactionQualityEvaluator::CalculateRawXP(const FXPCalculationParameters& Params)
{
	if (!FMath::IsFinite(Params.BaseXP) || Params.BaseXP <= 0.0)
	{
		return 0.0;
	}

	const double Quality = SanitizePercentage(Params.QualityScore);
	if (Quality <= 0.0)
	{
		return 0.0;
	}

	const double Base = Params.BaseXP;
	const double Difficulty = FMath::Clamp(FMath::IsFinite(Params.DifficultyWeight) ? Params.DifficultyWeight : 1.0, 0.5, 2.0);
	const double Multiplier = FMath::Clamp(FMath::IsFinite(Params.Multiplier) ? Params.Multiplier : 1.0, 0.5, 2.0);

	const double RawXP = Base * (Quality / 100.0) * Difficulty * Multiplier;
	return FMath::Max(0.0, RawXP);
}

double UReactionQualityEvaluator::GetRequiredXPForTier(EDisciplineMasteryTier Tier)
{
	return FDisciplineTierThresholds::GetXPThresholdForTier(Tier);
}

double UReactionQualityEvaluator::CalculateProgressFraction(double CurrentBankedXP, EDisciplineMasteryTier CurrentTier)
{
	if (!FMath::IsFinite(CurrentBankedXP) || CurrentBankedXP <= 0.0)
	{
		return 0.0;
	}

	if (CurrentTier == EDisciplineMasteryTier::Grandmaster)
	{
		return 1.0; // Peak tier attained
	}

	const uint8 CurrentTierNum = static_cast<uint8>(CurrentTier);
	const uint8 NextTierNum = CurrentTierNum + 1;

	const double CurrentThreshold = GetRequiredXPForTier(CurrentTier);
	const double NextThreshold = GetRequiredXPForTier(static_cast<EDisciplineMasteryTier>(NextTierNum));

	if (NextThreshold <= CurrentThreshold)
	{
		return 1.0;
	}

	const double ExcessXP = CurrentBankedXP - CurrentThreshold;
	const double BracketXP = NextThreshold - CurrentThreshold;

	const double Fraction = ExcessXP / BracketXP;
	return FMath::Clamp(Fraction, 0.0, 1.0);
}
