// Copyright (c) 2026 Mert Gövse. All Rights Reserved.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Transmutation/TransmutationReactorTypes.h"
#include "Transmutation/TransmutationReactorSubsystem.h"
#include "Transmutation/CelestialAstrolabeTypes.h"
#include "Transmutation/CelestialAstrolabeComponent.h"
#include "Quests/PIDefenseTypes.h"
#include "Quests/PIDefenseSubsystem.h"

#if WITH_DEV_AUTOMATION_TESTS

// =============================================================================
// Story 008-1 Test 1: Chrysopoeia Molar Stoichiometry & Mass Conservation
// =============================================================================
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FChrysopoeiaStoichiometricConversionTest,
    "Labcraft.Transmutation.ChrysopoeiaStoichiometry",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FChrysopoeiaStoichiometricConversionTest::RunTest(const FString& Parameters)
{
    FTransmutationRecipe Recipe;
    Recipe.RecipeId = FName("Chrysopoeia_Standard");
    Recipe.BaseEfficiency = 0.45f;

    const float LeadInputGrams = 1000.0f;
    const float AstralMultiplier = 1.0f;
    const float AlkahestPurity = 1.0f;

    float OutGold = 0.0f;
    float OutSlag = 0.0f;

    const bool bSuccess = Recipe.CalculateChrysopoeiaYield(LeadInputGrams, AstralMultiplier, AlkahestPurity, OutGold, OutSlag);
    TestTrue(TEXT("Yield calculation succeeded"), bSuccess);

    // Theoretical expected value:
    // M_Au = 196.9665, M_Pb = 207.2000 -> Ratio ~= 0.9506105
    // NetFactor = 0.45 * 0.9506105 * 1.0 * 1.0 ~= 0.4277747
    // Expected Gold = 1000.0 * 0.4277747 ~= 427.7747 g
    const float ExpectedGold = LeadInputGrams * (0.45f * (196.9665f / 207.2000f));
    TestNearlyEqual(TEXT("Transmuted Gold mass matches stoichiometric molar ratio"), OutGold, ExpectedGold, 0.05f);

    // Strict Mass Conservation: Lead in == Gold + Slag out
    TestNearlyEqual(TEXT("Mass conservation strictly preserved"), OutGold + OutSlag, LeadInputGrams, 0.001f);

    // Negative / Zero mass guard test
    float InvalidGold = 0.0f;
    float InvalidSlag = 0.0f;
    const bool bFailZero = Recipe.CalculateChrysopoeiaYield(0.0f, AstralMultiplier, AlkahestPurity, InvalidGold, InvalidSlag);
    TestFalse(TEXT("Zero mass input returns false"), bFailZero);
    TestEqual(TEXT("Zero mass produces 0 gold"), InvalidGold, 0.0f);
    TestEqual(TEXT("Zero mass produces 0 slag"), InvalidSlag, 0.0f);

    return true;
}

// =============================================================================
// Story 008-1 Test 2: Alkahest Containment Wall Erosion & Breach Detection
// =============================================================================
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAlkahestContainmentBreachTest,
    "Labcraft.Transmutation.AlkahestContainmentBreach",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FAlkahestContainmentBreachTest::RunTest(const FString& Parameters)
{
    FAlkahestVesselState Vessel;
    Vessel.WallThicknessMm = 50.0f;
    Vessel.InitialWallThicknessMm = 50.0f;
    Vessel.DissolutionRateMmPerSec = 2.5f;
    Vessel.ContainmentFieldIntegrity = 0.0f; // Unshielded!
    Vessel.bIsBreached = false;

    // Simulate 10 seconds of unshielded contact:
    // Erosion = 2.5 * (1.0 - 0.0) * 10 = 25.0 mm
    // Remaining wall = 25.0 mm (no breach yet)
    Vessel.ErodeWall(10.0f);
    TestNearlyEqual(TEXT("Wall eroded by 25mm in 10s"), Vessel.WallThicknessMm, 25.0f, 0.01f);
    TestFalse(TEXT("Vessel not breached while thickness > 0"), Vessel.bIsBreached);

    // Simulate further 15 seconds:
    // Additional erosion = 37.5 mm -> Exceeds remaining 25mm -> Breach!
    Vessel.ErodeWall(15.0f);
    TestEqual(TEXT("Wall thickness clamped to zero upon breach"), Vessel.WallThicknessMm, 0.0f);
    TestTrue(TEXT("Vessel breached when wall thickness hits zero"), Vessel.bIsBreached);

    // Shielded test: 100% field integrity stops erosion completely
    FAlkahestVesselState ShieldedVessel;
    ShieldedVessel.WallThicknessMm = 50.0f;
    ShieldedVessel.ContainmentFieldIntegrity = 1.0f; // Perfect containment
    ShieldedVessel.ErodeWall(60.0f);
    TestEqual(TEXT("Full containment integrity prevents wall erosion"), ShieldedVessel.WallThicknessMm, 50.0f);
    TestFalse(TEXT("Shielded vessel remains intact"), ShieldedVessel.bIsBreached);

    return true;
}

// =============================================================================
// Story 008-1 Test 3: Transmutation Energy & Temperature Activation Thresholds
// =============================================================================
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTransmutationEnergyThresholdTest,
    "Labcraft.Transmutation.EnergyThreshold",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FTransmutationEnergyThresholdTest::RunTest(const FString& Parameters)
{
    FTransmutationRecipe Recipe;
    Recipe.ActivationEnergyJoules = 50000.0f;
    Recipe.OptimalTemperatureKelvin = 1337.0f;
    Recipe.RequiredAnimaDensity = 75.0f;

    // Below energy threshold
    TestFalse(TEXT("Fails when activation energy insufficient"),
        Recipe.IsReactionConditionMet(45000.0f, 1337.0f, 80.0f));

    // Below temperature threshold (outside +/- 150K band)
    TestFalse(TEXT("Fails when temperature too cold"),
        Recipe.IsReactionConditionMet(55000.0f, 1000.0f, 80.0f));

    // Below anima threshold
    TestFalse(TEXT("Fails when anima density insufficient"),
        Recipe.IsReactionConditionMet(55000.0f, 1337.0f, 50.0f));

    // All conditions met
    TestTrue(TEXT("Succeeds when energy, temperature and anima reach thresholds"),
        Recipe.IsReactionConditionMet(50000.0f, 1337.0f, 75.0f));

    return true;
}

// =============================================================================
// Story 008-2 Test 1: Astrolabe Continuous Orbital Angle Calculation
// =============================================================================
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAstrolabeOrbitalAngleCalculationTest,
    "Labcraft.Transmutation.AstrolabeOrbitalAngle",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FAstrolabeOrbitalAngleCalculationTest::RunTest(const FString& Parameters)
{
    FAstrolabeBodyOrbit SunOrbit;
    SunOrbit.Body = EAlchemicalCelestialBody::Sun;
    SunOrbit.OrbitalSpeedDegPerSec = 1.0f;
    SunOrbit.InitialPhaseOffsetDegrees = 45.0f;

    // Advance 90 seconds -> (45 + 90 * 1.0) = 135 degrees
    SunOrbit.CalculateAngle(90.0f);
    TestNearlyEqual(TEXT("Sun angle at 90s is 135 degrees"), SunOrbit.CurrentAngleDegrees, 135.0f, 0.01f);

    // Advance 360 seconds -> (45 + 360) = 405 -> mod 360 = 45 degrees
    SunOrbit.CalculateAngle(360.0f);
    TestNearlyEqual(TEXT("Sun angle wraps cleanly at 360 degrees"), SunOrbit.CurrentAngleDegrees, 45.0f, 0.01f);

    // Negative offset wrap test
    SunOrbit.InitialPhaseOffsetDegrees = -30.0f;
    SunOrbit.CalculateAngle(0.0f);
    TestNearlyEqual(TEXT("Negative angles wrap into positive [0, 360) range"), SunOrbit.CurrentAngleDegrees, 330.0f, 0.01f);

    return true;
}

// =============================================================================
// Story 008-2 Test 2: Astrolabe Planetary Aspect & Multiplier Scaling
// =============================================================================
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAstrolabeHarmonicMultiplierScalingTest,
    "Labcraft.Transmutation.AstrolabeHarmonicMultiplier",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FAstrolabeHarmonicMultiplierScalingTest::RunTest(const FString& Parameters)
{
    FAstrolabeHarmonicState HarmonicState;

    TArray<FAstrolabeBodyOrbit> TestOrbits;

    // Sun at 0 deg, Jupiter at 120 deg -> Trine (120 deg, +0.25 bonus)
    FAstrolabeBodyOrbit Sun;
    Sun.Body = EAlchemicalCelestialBody::Sun;
    Sun.CurrentAngleDegrees = 0.0f;
    TestOrbits.Add(Sun);

    FAstrolabeBodyOrbit Jupiter;
    Jupiter.Body = EAlchemicalCelestialBody::Jupiter;
    Jupiter.CurrentAngleDegrees = 120.0f;
    TestOrbits.Add(Jupiter);

    HarmonicState.EvaluateHarmonics(TestOrbits);

    TestTrue(TEXT("Detected at least one aspect"), HarmonicState.ActiveAspects.Num() > 0);
    TestEqual(TEXT("Detected Trine aspect"), HarmonicState.ActiveAspects[0].AspectType, EPlanetaryAspectType::Trine);
    TestNearlyEqual(TEXT("Trine bonus adds 0.25 to base 1.0"), HarmonicState.CompositeAstralMultiplier, 1.25f, 0.01f);

    // Add Mars at 90 deg -> Square with Sun (90 deg, -0.15 penalty)
    FAstrolabeBodyOrbit Mars;
    Mars.Body = EAlchemicalCelestialBody::Mars;
    Mars.CurrentAngleDegrees = 90.0f;
    TestOrbits.Add(Mars);

    HarmonicState.EvaluateHarmonics(TestOrbits);
    // Base 1.0 + Trine(0.25) + Square(-0.15) = 1.10
    TestNearlyEqual(TEXT("Composite multiplier handles combined positive and negative aspects"),
        HarmonicState.CompositeAstralMultiplier, 1.10f, 0.05f);

    return true;
}

// =============================================================================
// Story 008-2 Test 3: Astrolabe Eclipse Apex Conjunction
// =============================================================================
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAstrolabeEclipseApexDetectionTest,
    "Labcraft.Transmutation.AstrolabeEclipseApex",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FAstrolabeEclipseApexDetectionTest::RunTest(const FString& Parameters)
{
    FAstrolabeHarmonicState HarmonicState;

    TArray<FAstrolabeBodyOrbit> TestOrbits;

    // Sun at 180 deg, Moon at 180 deg -> Sun-Moon Conjunction (Eclipse Apex!)
    FAstrolabeBodyOrbit Sun;
    Sun.Body = EAlchemicalCelestialBody::Sun;
    Sun.CurrentAngleDegrees = 180.0f;
    TestOrbits.Add(Sun);

    FAstrolabeBodyOrbit Moon;
    Moon.Body = EAlchemicalCelestialBody::Moon;
    Moon.CurrentAngleDegrees = 180.0f;
    TestOrbits.Add(Moon);

    HarmonicState.EvaluateHarmonics(TestOrbits);

    TestTrue(TEXT("Eclipse Apex flag activated during Sun-Moon conjunction"), HarmonicState.bIsEclipseApexActive);
    TestNearlyEqual(TEXT("Eclipse Apex clamps composite multiplier to maximum 2.5"),
        HarmonicState.CompositeAstralMultiplier, 2.5f, 0.01f);

    return true;
}

// =============================================================================
// Story 008-3 Test 1: Principal Investigator High Distinction Defense Evaluation
// =============================================================================
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPIDefenseScorecardEvaluationTest,
    "Labcraft.Quests.PIDefenseScorecard",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPIDefenseScorecardEvaluationTest::RunTest(const FString& Parameters)
{
    FPIDefenseCandidatePortfolio Portfolio;
    Portfolio.CandidateName = TEXT("Mert Gövse");
    Portfolio.MasteredDisciplinesCount = 14;     // Full 14 disciplines -> 60 pts
    Portfolio.VerifiedSpectralDatasetsCount = 4; // 4 spectra -> 40 pts
    // Academic Rigor = 100.0

    Portfolio.SafetyRemediationPercentage = 100.0f; // 80 pts
    Portfolio.ScientificHonorScore = 100.0f;         // 20 pts
    Portfolio.UncontainedToxicSpillsCount = 0;       // 0 penalty
    // Safety Compliance = 100.0

    Portfolio.TransmutedGoldMassGrams = 500.0f;     // 60 pts
    Portfolio.AlkahestStabilizationCycles = 4;      // 40 pts
    // Transmutation Mastery = 100.0

    FPIDefenseScorecard Scorecard;
    Scorecard.EvaluatePortfolio(Portfolio);

    TestNearlyEqual(TEXT("Academic Rigor score is 100"), Scorecard.AcademicRigorScore, 100.0f, 0.01f);
    TestNearlyEqual(TEXT("Safety Compliance score is 100"), Scorecard.SafetyComplianceScore, 100.0f, 0.01f);
    TestNearlyEqual(TEXT("Transmutation Mastery score is 100"), Scorecard.TransmutationMasteryScore, 100.0f, 0.01f);
    TestNearlyEqual(TEXT("Composite Score is 100"), Scorecard.CompositeScore, 100.0f, 0.01f);

    TestEqual(TEXT("Evaluates to PassWithHighDistinction"),
        Scorecard.FinalResult, EPIDefenseResult::PassWithHighDistinction);

    return true;
}

// =============================================================================
// Story 008-3 Test 2: Principal Investigator Safety Deficiency Rejection
// =============================================================================
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPIDefenseSafetyDeficiencyRejectionTest,
    "Labcraft.Quests.PIDefenseSafetyDeficiency",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPIDefenseSafetyDeficiencyRejectionTest::RunTest(const FString& Parameters)
{
    FPIDefenseCandidatePortfolio Portfolio;
    Portfolio.MasteredDisciplinesCount = 14;
    Portfolio.VerifiedSpectralDatasetsCount = 4; // High academic
    Portfolio.TransmutedGoldMassGrams = 500.0f;
    Portfolio.AlkahestStabilizationCycles = 4;   // High mastery

    // Severe safety deficiencies:
    Portfolio.SafetyRemediationPercentage = 30.0f;  // 24 pts
    Portfolio.ScientificHonorScore = 40.0f;          // 8 pts
    Portfolio.UncontainedToxicSpillsCount = 3;        // -45 pts penalty
    // Safety Compliance = max(0, 32 - 45) = 0.0

    FPIDefenseScorecard Scorecard;
    Scorecard.EvaluatePortfolio(Portfolio);

    TestEqual(TEXT("Safety Compliance clamped to 0.0"), Scorecard.SafetyComplianceScore, 0.0f);
    TestEqual(TEXT("Safety failure triggers ProvisionalRemediation despite academic rigor"),
        Scorecard.FinalResult, EPIDefenseResult::ProvisionalRemediation);

    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
