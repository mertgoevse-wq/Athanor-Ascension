// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Progression/ReactionQualityEvaluator.h"

#if WITH_DEV_AUTOMATION_TESTS

// TC-SKILL-002-A: Exact 5-factor weighting verification with epsilon <= 1e-5
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReactionQualityWeightingTest,
	"Labcraft.Progression.Quality.WeightingFormula",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FReactionQualityWeightingTest::RunTest(const FString& Parameters)
{
	FReactionQualityParameters Params;
	Params.YieldPercentage = 80.0;      // 0.40 * 80 = 32.0
	Params.PurityPercentage = 90.0;     // 0.30 * 90 = 27.0
	Params.StabilityPercentage = 70.0;  // 0.15 * 70 = 10.5
	Params.NoveltyPercentage = 60.0;    // 0.10 * 60 = 6.0
	Params.RigorPercentage = 100.0;     // 0.05 * 100 = 5.0
	// Expected Q = 32.0 + 27.0 + 10.5 + 6.0 + 5.0 = 80.5

	const double Q = UReactionQualityEvaluator::EvaluateReactionQuality(Params);
	TestNearlyEqual(TEXT("Calculated Q should match exact weighted sum 80.5"), Q, 80.5, 1e-5);

	// Test 100% across all factors evaluates to exactly 100.0
	FReactionQualityParameters PerfectParams;
	PerfectParams.YieldPercentage = 100.0;
	PerfectParams.PurityPercentage = 100.0;
	PerfectParams.StabilityPercentage = 100.0;
	PerfectParams.NoveltyPercentage = 100.0;
	PerfectParams.RigorPercentage = 100.0;

	const double PerfectQ = UReactionQualityEvaluator::EvaluateReactionQuality(PerfectParams);
	TestNearlyEqual(TEXT("100% across all factors must equal 100.0"), PerfectQ, 100.0, 1e-5);

	return true;
}

// TC-SKILL-002-B: Raw XP calculation scaling with difficulty and multipliers
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReactionQualityRawXPScalingTest,
	"Labcraft.Progression.Quality.RawXPScaling",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FReactionQualityRawXPScalingTest::RunTest(const FString& Parameters)
{
	FXPCalculationParameters Params;
	Params.BaseXP = 200.0;
	Params.QualityScore = 75.0;      // 75% -> 0.75
	Params.DifficultyWeight = 1.5;   // 1.5x
	Params.Multiplier = 1.2;         // 1.2x
	// Expected X_raw = 200.0 * 0.75 * 1.5 * 1.2 = 270.0

	const double RawXP = UReactionQualityEvaluator::CalculateRawXP(Params);
	TestNearlyEqual(TEXT("Raw XP should evaluate to 270.0"), RawXP, 270.0, 1e-5);

	return true;
}

// TC-SKILL-002-C: Zero-quality edge condition
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReactionQualityZeroQualityEdgeTest,
	"Labcraft.Progression.Quality.ZeroQualityEdge",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FReactionQualityZeroQualityEdgeTest::RunTest(const FString& Parameters)
{
	FXPCalculationParameters Params;
	Params.BaseXP = 500.0;
	Params.QualityScore = 0.0;
	Params.DifficultyWeight = 2.0;
	Params.Multiplier = 2.0;

	const double RawXP = UReactionQualityEvaluator::CalculateRawXP(Params);
	TestEqual(TEXT("Zero quality score must award exactly 0.0 XP regardless of multipliers"), RawXP, 0.0);

	return true;
}

// TC-SKILL-002-D: Out-of-bounds input boundary clamping and NaN sanitization
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReactionQualityBoundaryClampingTest,
	"Labcraft.Progression.Quality.BoundaryClamping",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FReactionQualityBoundaryClampingTest::RunTest(const FString& Parameters)
{
	FReactionQualityParameters Params;
	Params.YieldPercentage = 180.0;     // Should clamp to 100.0 (40.0)
	Params.PurityPercentage = -50.0;    // Should clamp to 0.0   (0.0)
	Params.StabilityPercentage = 100.0; // 15.0
	Params.NoveltyPercentage = 100.0;   // 10.0
	Params.RigorPercentage = 100.0;     // 5.0
	// Expected Q = 40.0 + 0.0 + 15.0 + 10.0 + 5.0 = 70.0

	const double Q = UReactionQualityEvaluator::EvaluateReactionQuality(Params);
	TestNearlyEqual(TEXT("Out-of-bounds inputs must clamp cleanly to 70.0"), Q, 70.0, 1e-5);

	// NaN inputs
	FReactionQualityParameters NaNParams;
	NaNParams.YieldPercentage = TNumericLimits<double>::QuietNaN();
	NaNParams.PurityPercentage = TNumericLimits<double>::Infinity();
	NaNParams.StabilityPercentage = 50.0;
	NaNParams.NoveltyPercentage = 0.0;
	NaNParams.RigorPercentage = 0.0;
	// Expected Q = 0 + 0 + (0.15 * 50 = 7.5) + 0 + 0 = 7.5

	const double NaNEvaluatedQ = UReactionQualityEvaluator::EvaluateReactionQuality(NaNParams);
	TestNearlyEqual(TEXT("NaN/Inf inputs must sanitize cleanly to 7.5"), NaNEvaluatedQ, 7.5, 1e-5);

	return true;
}

// TC-SKILL-002-E: Monotonic exponential tier advancement thresholds
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReactionQualityExponentialThresholdsTest,
	"Labcraft.Progression.Quality.ExponentialThresholds",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FReactionQualityExponentialThresholdsTest::RunTest(const FString& Parameters)
{
	const double T1 = UReactionQualityEvaluator::GetRequiredXPForTier(EDisciplineMasteryTier::Novice);
	const double T2 = UReactionQualityEvaluator::GetRequiredXPForTier(EDisciplineMasteryTier::Adept);
	const double T3 = UReactionQualityEvaluator::GetRequiredXPForTier(EDisciplineMasteryTier::Expert);
	const double T4 = UReactionQualityEvaluator::GetRequiredXPForTier(EDisciplineMasteryTier::Master);
	const double T5 = UReactionQualityEvaluator::GetRequiredXPForTier(EDisciplineMasteryTier::Grandmaster);

	TestEqual(TEXT("Tier 1 Novice threshold must be 1,000 XP"), T1, 1000.0);
	TestEqual(TEXT("Tier 2 Adept threshold must be 5,000 XP"), T2, 5000.0);
	TestEqual(TEXT("Tier 3 Expert threshold must be 25,000 XP"), T3, 25000.0);
	TestEqual(TEXT("Tier 4 Master threshold must be 100,000 XP"), T4, 100000.0);
	TestEqual(TEXT("Tier 5 Grandmaster threshold must be 500,000 XP"), T5, 500000.0);

	TestTrue(TEXT("Thresholds must be strictly monotonic: T1 < T2"), T1 < T2);
	TestTrue(TEXT("Thresholds must be strictly monotonic: T2 < T3"), T2 < T3);
	TestTrue(TEXT("Thresholds must be strictly monotonic: T3 < T4"), T3 < T4);
	TestTrue(TEXT("Thresholds must be strictly monotonic: T4 < T5"), T4 < T5);

	return true;
}

// TC-SKILL-002-F: Progress fraction evaluation across tier transitions
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReactionQualityProgressFractionTest,
	"Labcraft.Progression.Quality.ProgressFraction",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FReactionQualityProgressFractionTest::RunTest(const FString& Parameters)
{
	// From Novice (1,000) to Adept (5,000) -> bracket is 4,000 XP
	// Current banked XP = 3,000 -> excess = 2,000 -> fraction = 2,000 / 4,000 = 0.50 (50%)
	const double FracMid = UReactionQualityEvaluator::CalculateProgressFraction(3000.0, EDisciplineMasteryTier::Novice);
	TestNearlyEqual(TEXT("3000 XP between 1000 and 5000 must be 0.50 fraction"), FracMid, 0.50, 1e-5);

	// Banked XP == 1000 (at current threshold) -> fraction = 0.0
	const double FracStart = UReactionQualityEvaluator::CalculateProgressFraction(1000.0, EDisciplineMasteryTier::Novice);
	TestNearlyEqual(TEXT("1000 XP at Novice threshold must be 0.0 fraction"), FracStart, 0.0, 1e-5);

	// Banked XP == 5000 (at next threshold) -> fraction = 1.0
	const double FracEnd = UReactionQualityEvaluator::CalculateProgressFraction(5000.0, EDisciplineMasteryTier::Novice);
	TestNearlyEqual(TEXT("5000 XP at Adept threshold must be 1.0 fraction"), FracEnd, 1.0, 1e-5);

	// Grandmaster peak fraction must always be 1.0
	const double FracGM = UReactionQualityEvaluator::CalculateProgressFraction(600000.0, EDisciplineMasteryTier::Grandmaster);
	TestEqual(TEXT("Grandmaster progress fraction must be 1.0"), FracGM, 1.0);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
