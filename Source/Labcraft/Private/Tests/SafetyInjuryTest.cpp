// Copyright (c) 2026 Mert Cobanoglu. All Rights Reserved.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Safety/InjuryConditionTypes.h"
#include "Safety/InjuryConditionEvaluator.h"
#include "Safety/SafetyStateComponent.h"

#if WITH_DEV_AUTOMATION_TESTS

// TC-SAFETY-002-A: Six-Condition State Tracking
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSafetySixConditionStateTrackingTest,
	"Labcraft.Safety.Injury.SixConditionStateTracking",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSafetySixConditionStateTrackingTest::RunTest(const FString& Parameters)
{
	USafetyStateComponent* SafetyComp = NewObject<USafetyStateComponent>();
	TestNotNull(TEXT("Safety component should instantiate"), SafetyComp);

	SafetyComp->InitializeSafetyState();

	const TArray<FInjuryConditionRecord>& Conditions = SafetyComp->GetAllInjuryConditions();
	TestEqual(TEXT("Must track exactly 6 bodily injury conditions"), Conditions.Num(), 6);

	// Verify all 6 condition types are represented and initialized to 0.0
	const TArray<EInjuryConditionType> ExpectedTypes = {
		EInjuryConditionType::ThermalBurn,
		EInjuryConditionType::ChemicalCorrosion,
		EInjuryConditionType::InhalationInjury,
		EInjuryConditionType::OcularTrauma,
		EInjuryConditionType::GlassLaceration,
		EInjuryConditionType::AcuteSystemicToxicity
	};

	for (EInjuryConditionType Type : ExpectedTypes)
	{
		FInjuryConditionRecord Record;
		const bool bFound = SafetyComp->GetInjuryCondition(Type, Record);
		TestTrue(FString::Printf(TEXT("Condition %d must be registered"), static_cast<int32>(Type)), bFound);
		TestEqual(TEXT("Initial severity must be 0.0"), Record.CurrentSeverity, 0.0);
		TestEqual(TEXT("Initial peak severity must be 0.0"), Record.PeakSeverity, 0.0);
		TestFalse(TEXT("Active exposure must be false initially"), Record.bIsActiveExposure);
		TestEqual(TEXT("Stamina multiplier must default to 1.0"), Record.ActiveDebuffs.StaminaDrainMultiplier, 1.0);
		TestEqual(TEXT("Visual blur must default to 0.0"), Record.ActiveDebuffs.VisualBlurIntensity, 0.0);
		TestEqual(TEXT("Dexterity tremor must default to 0.0"), Record.ActiveDebuffs.DexterityTremorAmplitude, 0.0);
	}

	TestEqual(TEXT("Initial consciousness must be Conscious"), SafetyComp->GetConsciousnessState(), EPlayerConsciousnessState::Conscious);

	return true;
}

// TC-SAFETY-002-B: Corrosive Contact Curve Verification
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSafetyCorrosiveContactCurveTest,
	"Labcraft.Safety.Injury.CorrosiveContactCurve",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSafetyCorrosiveContactCurveTest::RunTest(const FString& Parameters)
{
	// Dermal contact with 12M HCl: Tau = 10.0s, C_molar = 12.0, C_ref = 12.0, S_max = 100.0
	// At t = 10.0s: S(t) = 100 * (1 - e^-1) * (12/12) ≈ 63.212
	const double SeverityAtTau = UInjuryConditionEvaluator::ComputeCorrosiveKinetics(
		10.0,  // ExposureDurationSeconds (equal to tau)
		12.0,  // ConcentrationMolar
		10.0,  // TauTissue
		12.0,  // CRef
		100.0  // SMax
	);

	TestNearlyEqual(TEXT("Corrosive severity at t=tau must equal ~63.21"), SeverityAtTau, 63.212, 0.5);

	// At t = 0: S(t) = 0.0
	const double SeverityAtZero = UInjuryConditionEvaluator::ComputeCorrosiveKinetics(0.0, 12.0, 10.0, 12.0, 100.0);
	TestEqual(TEXT("Corrosive severity at t=0 must be 0.0"), SeverityAtZero, 0.0);

	// At t = 50.0s (5 * tau): 1 - e^-5 ≈ 0.99326 -> ~99.3
	const double SeverityAsymptotic = UInjuryConditionEvaluator::ComputeCorrosiveKinetics(50.0, 12.0, 10.0, 12.0, 100.0);
	TestNearlyEqual(TEXT("Corrosive severity at 5*tau approaches saturation"), SeverityAsymptotic, 99.3, 0.5);

	// Test applied through SafetyStateComponent
	USafetyStateComponent* SafetyComp = NewObject<USafetyStateComponent>();
	SafetyComp->InitializeSafetyState();
	SafetyComp->ApplyCorrosiveExposure(EInjuryConditionType::ChemicalCorrosion, 10.0, 12.0, 10.0, 12.0, 100.0);

	FInjuryConditionRecord Rec;
	SafetyComp->GetInjuryCondition(EInjuryConditionType::ChemicalCorrosion, Rec);
	TestNearlyEqual(TEXT("Component recorded corrosive contact severity accurately"), Rec.CurrentSeverity, 63.212, 0.5);

	return true;
}

// TC-SAFETY-002-C: Inhalation Vapor Plume Exposure
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSafetyInhalationVaporExposureTest,
	"Labcraft.Safety.Injury.InhalationVaporExposure",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSafetyInhalationVaporExposureTest::RunTest(const FString& Parameters)
{
	// Ambient chlorine gas at 50 ppm (IDLH = 10 ppm, excess = 40 ppm)
	// Exposure 5.0 seconds at normal breathing (20 L/min)
	// Dose = 40.0 * (20/20) * 5.0 * 0.2 = 40.0
	const double Dose = UInjuryConditionEvaluator::EvaluateInhalationDose(
		50.0, // VaporPpm
		10.0, // IdlhPpm
		5.0,  // ExposureSeconds
		20.0  // BreathingRateLPerMin
	);

	TestEqual(TEXT("Calculated inhalation dose increment must equal 40.0"), Dose, 40.0);

	// Stamina drain multiplier for S = 40.0 should be 1.0 + 1.5 * (40/100) = 1.60
	const double Multiplier = UInjuryConditionEvaluator::CalculateStaminaDrainMultiplier(40.0);
	TestNearlyEqual(TEXT("Stamina drain multiplier must be 1.60 (+60% drain rate)"), Multiplier, 1.60, 0.01);

	// Component integration test
	USafetyStateComponent* SafetyComp = NewObject<USafetyStateComponent>();
	SafetyComp->InitializeSafetyState();
	SafetyComp->ApplyInhalationVaporExposure(50.0, 10.0, 5.0, 20.0);

	FInjuryConditionRecord Rec;
	SafetyComp->GetInjuryCondition(EInjuryConditionType::InhalationInjury, Rec);
	TestEqual(TEXT("Inhalation injury severity is 40.0"), Rec.CurrentSeverity, 40.0);
	TestNearlyEqual(TEXT("Aggregate stamina multiplier is 1.60"), SafetyComp->GetAggregateStaminaDrainMultiplier(), 1.60, 0.01);

	return true;
}

// TC-SAFETY-002-D: Hand Tremor Dexterity Modulation & Ocular Visual Blur
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSafetyPhysicalCapabilityDebuffsTest,
	"Labcraft.Safety.Injury.PhysicalCapabilityDebuffs",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSafetyPhysicalCapabilityDebuffsTest::RunTest(const FString& Parameters)
{
	USafetyStateComponent* SafetyComp = NewObject<USafetyStateComponent>();
	SafetyComp->InitializeSafetyState();

	// Test 1: Hand burn severity below threshold (<= 50) produces 0 tremor
	SafetyComp->SetConditionSeverity(EInjuryConditionType::ThermalBurn, 45.0);
	TestEqual(TEXT("Tremor at severity 45 must be 0.0"), SafetyComp->GetAggregateDexterityTremorAmplitude(), 0.0);

	// Test 2: Hand burn severity above threshold (S = 60) -> (60 - 50) / 50 = 0.20
	SafetyComp->SetConditionSeverity(EInjuryConditionType::ThermalBurn, 60.0);
	TestNearlyEqual(TEXT("Tremor at severity 60 must be 0.20"), SafetyComp->GetAggregateDexterityTremorAmplitude(), 0.20, 0.01);

	// Test 3: Ocular severity below threshold (<= 40) produces 0 blur
	SafetyComp->SetConditionSeverity(EInjuryConditionType::OcularTrauma, 35.0);
	TestEqual(TEXT("Visual blur at ocular severity 35 must be 0.0"), SafetyComp->GetAggregateVisualBlurIntensity(), 0.0);

	// Test 4: Ocular severity above threshold (S = 70) -> (70 - 40) / 60 = 0.50
	SafetyComp->SetConditionSeverity(EInjuryConditionType::OcularTrauma, 70.0);
	TestNearlyEqual(TEXT("Visual blur at ocular severity 70 must be 0.50"), SafetyComp->GetAggregateVisualBlurIntensity(), 0.50, 0.01);

	return true;
}

// TC-SAFETY-002-E: No-Game-Over Incapacitation Threshold
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSafetyNoGameOverIncapacitationTest,
	"Labcraft.Safety.Injury.NoGameOverIncapacitation",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSafetyNoGameOverIncapacitationTest::RunTest(const FString& Parameters)
{
	USafetyStateComponent* SafetyComp = NewObject<USafetyStateComponent>();
	SafetyComp->InitializeSafetyState();

	bool bIncapacitatedFired = false;
	EInjuryConditionType TriggeringCond = EInjuryConditionType::ThermalBurn;

	SafetyComp->OnPlayerIncapacitated.AddLambda([&](EInjuryConditionType Condition)
	{
		bIncapacitatedFired = true;
		TriggeringCond = Condition;
	});

	// Severity below 70 -> Conscious
	SafetyComp->SetConditionSeverity(EInjuryConditionType::AcuteSystemicToxicity, 50.0);
	TestEqual(TEXT("Player remains conscious at severity 50"), SafetyComp->GetConsciousnessState(), EPlayerConsciousnessState::Conscious);
	TestFalse(TEXT("Incapacitation delegate must not fire yet"), bIncapacitatedFired);

	// Severity between 70 and 99 -> Dazed
	SafetyComp->SetConditionSeverity(EInjuryConditionType::AcuteSystemicToxicity, 75.0);
	TestEqual(TEXT("Player becomes Dazed at severity 75"), SafetyComp->GetConsciousnessState(), EPlayerConsciousnessState::Dazed);
	TestFalse(TEXT("Incapacitation delegate must not fire at Dazed"), bIncapacitatedFired);

	// Severity reaching 100.0 -> Incapacitated
	SafetyComp->SetConditionSeverity(EInjuryConditionType::AcuteSystemicToxicity, 100.0);
	TestEqual(TEXT("Player enters Incapacitated state at severity 100"), SafetyComp->GetConsciousnessState(), EPlayerConsciousnessState::Incapacitated);
	TestTrue(TEXT("OnPlayerIncapacitated delegate must be broadcast"), bIncapacitatedFired);
	TestEqual(TEXT("Triggering condition was AcuteSystemicToxicity"), TriggeringCond, EInjuryConditionType::AcuteSystemicToxicity);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
