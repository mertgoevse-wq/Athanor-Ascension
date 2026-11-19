// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Spagyric/SpagyricSummoningTypes.h"
#include "Spagyric/SpagyricSummoningSubsystem.h"

#if WITH_DEV_AUTOMATION_TESTS

// Test 1: Prime Stoichiometry and Quadratic Purity Resonance Capacity
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpagyricMatrixSynthesisTest,
	"Labcraft.Spagyric.MatrixSynthesisAndPurityScaling",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSpagyricMatrixSynthesisTest::RunTest(const FString& Parameters)
{
	USpagyricSummoningSubsystem* Subsystem = NewObject<USpagyricSummoningSubsystem>();
	TestNotNull(TEXT("Spagyric subsystem instantiated"), Subsystem);

	// Attempt synthesis of Pyrosol Salamander with deficient sulfur -> should fail
	FSpagyricPrimeConcentration DeficientPrimes;
	DeficientPrimes.AzurschwefelMoles = 1.0f; // Needs >= 3.0
	DeficientPrimes.RotesQuecksilberMoles = 1.0f;

	FAnimaMatrixFlask Flask;
	FString ErrorMsg;
	bool bFailed = Subsystem->SynthesizeMatrixFlask(DeficientPrimes, EAnimaConstructClass::PyrosolSalamander, 10, Flask, ErrorMsg);
	TestFalse(TEXT("Synthesis should fail on stoichiometric deficit"), bFailed);
	TestTrue(TEXT("Error message returned"), ErrorMsg.Len() > 0);

	// Provide valid primes with 100% purity
	FSpagyricPrimeConcentration ValidPrimes;
	ValidPrimes.AzurschwefelMoles = 3.5f;
	ValidPrimes.RotesQuecksilberMoles = 1.5f;
	ValidPrimes.AveragePurityPercentage = 100.0f;

	bool bSuccess = Subsystem->SynthesizeMatrixFlask(ValidPrimes, EAnimaConstructClass::PyrosolSalamander, 0, Flask, ErrorMsg);
	TestTrue(TEXT("Synthesis succeeds with valid primes"), bSuccess);
	TestEqual(TEXT("Flask class matches target"), Flask.TargetClass, EAnimaConstructClass::PyrosolSalamander);
	TestEqual(TEXT("Base capacity for Salamander is 1200 at 100% purity and Level 0"), Flask.MaxResonance, 1200.0f);

	// Test 50% purity -> quadratic scaling yields (0.5)^2 = 0.25 -> 300.0 resonance
	ValidPrimes.AveragePurityPercentage = 50.0f;
	Subsystem->SynthesizeMatrixFlask(ValidPrimes, EAnimaConstructClass::PyrosolSalamander, 0, Flask, ErrorMsg);
	TestNearlyEqual(TEXT("50% purity yields 0.25x capacity"), Flask.MaxResonance, 300.0f, 0.1f);

	return true;
}

// Test 2: Army Capacity Gating (N_active in [1, 6])
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpagyricArmyCapacityGatingTest,
	"Labcraft.Spagyric.ArmyCapacityScalingAndGating",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSpagyricArmyCapacityGatingTest::RunTest(const FString& Parameters)
{
	USpagyricSummoningSubsystem* Subsystem = NewObject<USpagyricSummoningSubsystem>();
	TestNotNull(TEXT("Spagyric subsystem instantiated"), Subsystem);

	// Level 1: 1 construct
	TestEqual(TEXT("Level 1 capacity is 1"), Subsystem->CalculateMaxArmyCapacity(1, false), 1);
	// Level 25: 2 constructs
	TestEqual(TEXT("Level 25 capacity is 2"), Subsystem->CalculateMaxArmyCapacity(25, false), 2);
	// Level 45: 3 constructs
	TestEqual(TEXT("Level 45 capacity is 3"), Subsystem->CalculateMaxArmyCapacity(45, false), 3);
	// Level 65: 4 constructs
	TestEqual(TEXT("Level 65 capacity is 4"), Subsystem->CalculateMaxArmyCapacity(65, false), 4);
	// Level 85: 5 constructs
	TestEqual(TEXT("Level 85 capacity is 5"), Subsystem->CalculateMaxArmyCapacity(85, false), 5);
	// Level 99 without perk: 5 constructs
	TestEqual(TEXT("Level 99 without perk is 5"), Subsystem->CalculateMaxArmyCapacity(99, false), 5);
	// Level 99 with Grandmaster perk: 6 constructs (max)
	TestEqual(TEXT("Level 99 with Grandmaster perk is 6"), Subsystem->CalculateMaxArmyCapacity(99, true), 6);

	// Try to summon past capacity at Level 1
	FAnimaMatrixFlask Flask;
	Flask.TargetClass = EAnimaConstructClass::VitreousGlasswareCarrier;
	Flask.CurrentResonance = 500.0f;
	Flask.MaxResonance = 500.0f;
	Flask.BaseUpkeepPerSecond = 0.5f;

	FGuid Guid1;
	bool bSummon1 = Subsystem->RegisterSummonedConstruct(Flask, 1, false, Guid1);
	TestTrue(TEXT("First summon succeeds"), bSummon1);
	TestEqual(TEXT("Active count is 1"), Subsystem->GetActiveConstructCount(), 1);

	FGuid Guid2;
	bool bSummon2 = Subsystem->RegisterSummonedConstruct(Flask, 1, false, Guid2);
	TestFalse(TEXT("Second summon fails due to capacity cap at Level 1"), bSummon2);
	TestEqual(TEXT("Active count remains 1"), Subsystem->GetActiveConstructCount(), 1);

	return true;
}

// Test 3: Continuous Resonance Dissipation, In-Field Recharging & Dissolution
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpagyricResonanceDecayAndRechargeTest,
	"Labcraft.Spagyric.ResonanceDecayTitrationAndDissolution",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSpagyricResonanceDecayAndRechargeTest::RunTest(const FString& Parameters)
{
	USpagyricSummoningSubsystem* Subsystem = NewObject<USpagyricSummoningSubsystem>();
	TestNotNull(TEXT("Spagyric subsystem instantiated"), Subsystem);

	FAnimaMatrixFlask Flask;
	Flask.TargetClass = EAnimaConstructClass::VitreousGlasswareCarrier;
	Flask.CurrentResonance = 100.0f;
	Flask.MaxResonance = 100.0f;
	Flask.BaseUpkeepPerSecond = 1.0f;

	FGuid ConstructGuid;
	Subsystem->RegisterSummonedConstruct(Flask, 0, false, ConstructGuid);

	// Tick 10 seconds at Level 0 -> Decay factor = 1.0 -> drains 10.0 resonance
	Subsystem->TickResonanceDecay(10.0f, 0);

	TArray<FConstructRuntimeState> States = Subsystem->GetActiveConstructStates();
	TestEqual(TEXT("Still active"), States.Num(), 1);
	TestNearlyEqual(TEXT("Resonance reduced to 90.0"), States[0].CurrentResonance, 90.0f, 0.01f);

	// In-field titration recharge: 5.0 mL of 100% purity reagent -> restores 5.0 * 1.0 * 10 = 50.0
	Subsystem->RechargeResonance(ConstructGuid, 100.0f, 5.0f);
	States = Subsystem->GetActiveConstructStates();
	TestNearlyEqual(TEXT("Resonance restored to max 100.0"), States[0].CurrentResonance, 100.0f, 0.01f);

	// Drain remaining resonance completely (110 seconds) -> should dissolve
	Subsystem->TickResonanceDecay(110.0f, 0);
	TestEqual(TEXT("Construct dissolved upon resonance depletion"), Subsystem->GetActiveConstructCount(), 0);

	return true;
}

// Test 4: Command Wheel Dispatch and Order Propagation
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpagyricCommandWheelDispatchTest,
	"Labcraft.Spagyric.CommandWheelOrderDispatch",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSpagyricCommandWheelDispatchTest::RunTest(const FString& Parameters)
{
	USpagyricSummoningSubsystem* Subsystem = NewObject<USpagyricSummoningSubsystem>();
	TestNotNull(TEXT("Spagyric subsystem instantiated"), Subsystem);

	FAnimaMatrixFlask Flask;
	Flask.TargetClass = EAnimaConstructClass::CryoNixieCondenser;
	Flask.CurrentResonance = 800.0f;
	Flask.MaxResonance = 800.0f;
	Flask.BaseUpkeepPerSecond = 0.8f;

	FGuid ConstructGuid;
	Subsystem->RegisterSummonedConstruct(Flask, 50, false, ConstructGuid);

	// Initial order is FollowAndGuard
	TestEqual(TEXT("Initial order is FollowAndGuard"),
		Subsystem->GetActiveConstructStates()[0].CurrentOrder,
		EConstructCommandOrder::FollowAndGuard);

	// Issue AssistChemicalReaction order
	Subsystem->IssueCommandOrder(ConstructGuid, EConstructCommandOrder::AssistChemicalReaction);
	TestEqual(TEXT("Order switched to AssistChemicalReaction"),
		Subsystem->GetActiveConstructStates()[0].CurrentOrder,
		EConstructCommandOrder::AssistChemicalReaction);

	// Broadcast OffensivePerimeter to all
	Subsystem->BroadcastCommandToAll(EConstructCommandOrder::OffensivePerimeter);
	TestEqual(TEXT("Order broadcast to OffensivePerimeter"),
		Subsystem->GetActiveConstructStates()[0].CurrentOrder,
		EConstructCommandOrder::OffensivePerimeter);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
