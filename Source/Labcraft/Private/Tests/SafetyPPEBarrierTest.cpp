// Copyright (c) 2026 Mert Cobanoglu. All Rights Reserved.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Safety/PPEBarrierTypes.h"
#include "Safety/PPEBarrierEvaluator.h"
#include "Safety/SafetyStateComponent.h"

#if WITH_DEV_AUTOMATION_TESTS

// TC-SAFETY-003-A: Multiplicative Stacking Math Verification
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSafetyMultiplicativeStackingTest,
	"Labcraft.Safety.PPE.MultiplicativeStacking",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSafetyMultiplicativeStackingTest::RunTest(const FString& Parameters)
{
	// Test Case 1: Glasses (0.80) + Full Face Shield (0.90)
	// P_eff = 1 - (1 - 0.80)(1 - 0.90) = 1 - (0.20 * 0.10) = 0.98
	const TArray<double> TwoLayers = { 0.80, 0.90 };
	const double AttenuationTwo = UPPEBarrierEvaluator::ComputeStackedAttenuation(TwoLayers);
	TestNearlyEqual(TEXT("Two layers (0.80 + 0.90) must yield exactly 0.98 attenuation"), AttenuationTwo, 0.98, 1e-5);

	// Test Case 2: Glasses (0.85), Lab Coat with Hood (0.70), Face Shield (0.95)
	// P_eff = 1 - (1 - 0.85)(1 - 0.70)(1 - 0.95) = 1 - (0.15 * 0.30 * 0.05) = 1 - 0.00225 = 0.99775
	const TArray<double> ThreeLayers = { 0.85, 0.70, 0.95 };
	const double AttenuationThree = UPPEBarrierEvaluator::ComputeStackedAttenuation(ThreeLayers);
	TestNearlyEqual(TEXT("Three layers (0.85 + 0.70 + 0.95) must yield 0.99775 attenuation"), AttenuationThree, 0.99775, 1e-5);

	// Test Case 3: Empty layer array must yield 0.0
	const TArray<double> EmptyLayers;
	const double AttenuationEmpty = UPPEBarrierEvaluator::ComputeStackedAttenuation(EmptyLayers);
	TestEqual(TEXT("Empty PPE stack provides 0.0 attenuation"), AttenuationEmpty, 0.0);

	// Test Case 4: Safety Cap M_cap = 0.95
	const double CappedAttenuation = UPPEBarrierEvaluator::ComputeStackedAttenuation(ThreeLayers, 0.95);
	TestNearlyEqual(TEXT("Attenuated value must be clamped to M_cap (0.95)"), CappedAttenuation, 0.95, 1e-5);

	// Test Case 5: Component Integration with hierarchical zone tags
	USafetyStateComponent* SafetyComp = NewObject<USafetyStateComponent>();
	SafetyComp->InitializeSafetyState();

	FPPELayerState GlassesLayer;
	GlassesLayer.PPEIdentifier = FName("Item.PPE.Glasses");
	GlassesLayer.CoveredZoneTag = FGameplayTag::RequestGameplayTag(FName("Zone.Player.Head.Eyes"));
	GlassesLayer.CurrentAttenuation = 0.80;
	GlassesLayer.bIsEquipped = true;
	GlassesLayer.bIsBreached = false;

	FPPELayerState ShieldLayer;
	ShieldLayer.PPEIdentifier = FName("Item.PPE.FaceShield");
	ShieldLayer.CoveredZoneTag = FGameplayTag::RequestGameplayTag(FName("Zone.Player.Head"));
	ShieldLayer.CurrentAttenuation = 0.90;
	ShieldLayer.bIsEquipped = true;
	ShieldLayer.bIsBreached = false;

	SafetyComp->EquipPPELayer(GlassesLayer);
	SafetyComp->EquipPPELayer(ShieldLayer);

	const double EffectiveEyes = SafetyComp->GetEffectiveZoneAttenuation(
		FGameplayTag::RequestGameplayTag(FName("Zone.Player.Head.Eyes")));
	TestNearlyEqual(TEXT("Component zone attenuation combines stacked layers to 0.98"), EffectiveEyes, 0.98, 1e-5);

	return true;
}

// TC-SAFETY-003-B: Solvent Breakthrough Degradation
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSafetySolventBreakthroughTest,
	"Labcraft.Safety.PPE.SolventBreakthrough",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSafetySolventBreakthroughTest::RunTest(const FString& Parameters)
{
	// Disposable nitrile glove exposed to concentrated acetone:
	// Breakthrough time Tau = 15.0s, Initial Durability = 15.0s
	FPPELayerState GloveState;
	GloveState.PPEIdentifier = FName("Item.PPE.Gloves.Nitrile");
	GloveState.LayerType = EPPELayerType::Gloves;
	GloveState.MaterialType = EPPEMaterialType::Nitrile;
	GloveState.CoveredZoneTag = FGameplayTag::RequestGameplayTag(FName("Zone.Player.Hands"));
	GloveState.InitialDurabilitySeconds = 15.0;
	GloveState.CurrentDurabilitySeconds = 15.0;
	GloveState.BaseAttenuation = 0.90;
	GloveState.CurrentAttenuation = 0.90;
	GloveState.bIsBreached = false;
	GloveState.bIsEquipped = true;

	// Exposure tick 1: 10.0 seconds of acetone contact
	UPPEBarrierEvaluator::TickPPEDurabilityDegradation(GloveState, FName("Acetone"), 10.0);

	TestFalse(TEXT("Glove should not be breached at 10.0s (Tau = 15.0s)"), GloveState.bIsBreached);
	TestNearlyEqual(TEXT("Remaining durability should be 5.0s"), GloveState.CurrentDurabilitySeconds, 5.0, 1e-3);
	TestEqual(TEXT("Attenuation remains intact prior to breach"), GloveState.CurrentAttenuation, 0.90);

	// Exposure tick 2: 5.0 additional seconds (reaching 15.0s total)
	UPPEBarrierEvaluator::TickPPEDurabilityDegradation(GloveState, FName("Acetone"), 5.0);

	TestTrue(TEXT("Glove must suffer breakthrough failure at 15.0s"), GloveState.bIsBreached);
	TestEqual(TEXT("Durability depleted to 0.0"), GloveState.CurrentDurabilitySeconds, 0.0);
	TestEqual(TEXT("Breached barrier attenuation drops to 0.0"), GloveState.CurrentAttenuation, 0.0);

	// Exposure tick 3: Additional 5.0 seconds (total 20.0s)
	UPPEBarrierEvaluator::TickPPEDurabilityDegradation(GloveState, FName("Acetone"), 5.0);

	TestTrue(TEXT("Glove remains breached"), GloveState.bIsBreached);
	TestEqual(TEXT("Durability clamped at 0.0"), GloveState.CurrentDurabilitySeconds, 0.0);
	TestEqual(TEXT("Attenuation remains 0.0"), GloveState.CurrentAttenuation, 0.0);

	return true;
}

// TC-SAFETY-003-C: Glove Material Specificity
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSafetyMaterialCompatibilityTest,
	"Labcraft.Safety.PPE.MaterialCompatibility",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSafetyMaterialCompatibilityTest::RunTest(const FString& Parameters)
{
	// Dichloromethane (CH2Cl2): Nitrile dissolves rapidly, Butyl rubber provides heavy resistance
	const FChemicalCompatibilityEntry NitrileDCM = UPPEBarrierEvaluator::GetMaterialCompatibility(
		EPPEMaterialType::Nitrile, FName("Dichloromethane"));

	TestTrue(TEXT("Nitrile vs DCM must have very low protection (<= 0.10)"), NitrileDCM.AttenuationRating <= 0.10);
	TestTrue(TEXT("Nitrile vs DCM breakthrough time must be short (< 10s)"), NitrileDCM.BreakthroughTimeSeconds < 10.0);

	const FChemicalCompatibilityEntry ButylDCM = UPPEBarrierEvaluator::GetMaterialCompatibility(
		EPPEMaterialType::ButylRubber, FName("Dichloromethane"));

	TestTrue(TEXT("Butyl rubber vs DCM must have high protection (>= 0.98)"), ButylDCM.AttenuationRating >= 0.98);
	TestTrue(TEXT("Butyl rubber vs DCM breakthrough time must be long (>= 1800s)"), ButylDCM.BreakthroughTimeSeconds >= 1800.0);

	// Heptane: Nitrile provides excellent resistance
	const FChemicalCompatibilityEntry NitrileHeptane = UPPEBarrierEvaluator::GetMaterialCompatibility(
		EPPEMaterialType::Nitrile, FName("Heptane"));

	TestNearlyEqual(TEXT("Nitrile vs Heptane attenuation is 0.95"), NitrileHeptane.AttenuationRating, 0.95, 0.02);
	TestTrue(TEXT("Nitrile vs Heptane breakthrough time >= 1800s"), NitrileHeptane.BreakthroughTimeSeconds >= 1800.0);

	return true;
}

// TC-SAFETY-003-D: Fume Hood Sash Containment Curve
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSafetyFumeHoodContainmentTest,
	"Labcraft.Safety.PPE.FumeHoodContainment",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSafetyFumeHoodContainmentTest::RunTest(const FString& Parameters)
{
	FFumeHoodControlState HoodState;
	HoodState.HoodState = EFumeHoodState::Operational;
	HoodState.FaceVelocityMPerS = 0.50; // Ideal face velocity 0.5 m/s
	HoodState.CrossDraftMPerS = 0.0;

	// Condition 1: Sash at safe working height (20 cm <= 30 cm limit)
	HoodState.SashHeightCm = 20.0;
	const double ContainmentSafe = UPPEBarrierEvaluator::EvaluateFumeHoodContainment(HoodState);
	TestEqual(TEXT("Sash at working height 20 cm must yield 100% containment (1.0)"), ContainmentSafe, 1.0);

	// Condition 2: Sash opened to unsafe height (60 cm > 45 cm limit)
	HoodState.SashHeightCm = 60.0;
	const double ContainmentUnsafe = UPPEBarrierEvaluator::EvaluateFumeHoodContainment(HoodState);
	TestNearlyEqual(TEXT("Sash at 60 cm yields degraded containment 0.40 (40%)"), ContainmentUnsafe, 0.40, 0.02);

	// Verify evolved vapor partitioning (e.g. 1.0 mol HCN release)
	const double EvolvedMoles = 1.0;
	const double CapturedMoles = EvolvedMoles * ContainmentUnsafe;
	const double EscapedMoles = EvolvedMoles * (1.0 - ContainmentUnsafe);
	TestNearlyEqual(TEXT("Captured moles = 0.40"), CapturedMoles, 0.40, 0.02);
	TestNearlyEqual(TEXT("Escaped moles to room = 0.60"), EscapedMoles, 0.60, 0.02);

	// Condition 3: Fume Hood in Failed state yields 0.0 containment
	HoodState.HoodState = EFumeHoodState::Failed;
	const double ContainmentFailed = UPPEBarrierEvaluator::EvaluateFumeHoodContainment(HoodState);
	TestEqual(TEXT("Failed fume hood provides 0.0 containment"), ContainmentFailed, 0.0);

	return true;
}

// TC-SAFETY-003-E: Blast Shield Protection Under Vessel Rupture
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSafetyBlastShieldKineticTest,
	"Labcraft.Safety.PPE.BlastShieldKinetic",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSafetyBlastShieldKineticTest::RunTest(const FString& Parameters)
{
	FBlastShieldState ShieldState;
	ShieldState.MaterialType = EPPEMaterialType::Polycarbonate;
	ShieldState.ThicknessMm = 12.0;
	ShieldState.BurstPressureThresholdBar = 5.0; // Rated for 5.0 bar
	ShieldState.bIsShattered = false;

	// Incident 1: 3.0 bar shock overpressure and 50 shards from exploding flask
	int32 PenetratingShards = 0;
	const double AttenuationSubBurst = UPPEBarrierEvaluator::EvaluateBlastShieldAttenuation(
		ShieldState,
		3.0,  // IncidentOverpressureBar
		50,   // IncidentShardCount
		PenetratingShards
	);

	TestFalse(TEXT("Shield must not shatter at 3.0 bar (threshold 5.0 bar)"), ShieldState.bIsShattered);
	TestNearlyEqual(TEXT("Blast shield attenuates 99.5% of incident kinetic energy"), AttenuationSubBurst, 0.995, 0.001);
	TestEqual(TEXT("Zero shards penetrate intact blast shield"), PenetratingShards, 0);

	// Incident 2: High overpressure explosion (7.0 bar) exceeding burst threshold (5.0 bar)
	int32 PenetratingShardsFailed = 0;
	const double AttenuationSuperBurst = UPPEBarrierEvaluator::EvaluateBlastShieldAttenuation(
		ShieldState,
		7.0,  // Exceeds 5.0 bar
		50,
		PenetratingShardsFailed
	);

	TestTrue(TEXT("Shield shatters when incident pressure exceeds burst rating"), ShieldState.bIsShattered);
	TestEqual(TEXT("Shattered shield offers 0.0 kinetic attenuation"), AttenuationSuperBurst, 0.0);
	TestTrue(TEXT("Shards penetrate through shattered shield"), PenetratingShardsFailed > 0);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
