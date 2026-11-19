// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Character/OpenWorldProgressionTypes.h"
#include "Character/PsychometricRadarComponent.h"

#if WITH_DEV_AUTOMATION_TESTS

// Test 1: Baseline radar values and trait clamping
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPsychometricRadarBaselineTest,
	"Labcraft.Character.PsychometricRadar.BaselineAndClamping",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPsychometricRadarBaselineTest::RunTest(const FString& Parameters)
{
	UPsychometricRadarComponent* RadarComp = NewObject<UPsychometricRadarComponent>();
	TestNotNull(TEXT("Psychometric radar component instantiated"), RadarComp);

	const FPsychometricRadarData& InitialRadar = RadarComp->GetRadarData();
	TestEqual(TEXT("Initial EmpiricalRigor is 50.0"), InitialRadar.EmpiricalRigor, 50.0f);
	TestEqual(TEXT("Initial SafetyDiscipline is 50.0"), InitialRadar.SafetyDiscipline, 50.0f);
	TestEqual(TEXT("Initial IntellectualCuriosity is 50.0"), InitialRadar.IntellectualCuriosity, 50.0f);
	TestEqual(TEXT("Initial SocialDiplomacy is 50.0"), InitialRadar.SocialDiplomacy, 50.0f);
	TestEqual(TEXT("Initial StressResilience is 50.0"), InitialRadar.StressResilience, 50.0f);
	TestEqual(TEXT("Initial PhysicalDexterity is 50.0"), InitialRadar.PhysicalDexterity, 50.0f);
	TestEqual(TEXT("Initial ClandestineDiscretion is 50.0"), InitialRadar.ClandestineDiscretion, 50.0f);
	TestEqual(TEXT("Initial SpagyricAttunement is 50.0"), InitialRadar.SpagyricAttunement, 50.0f);

	// Adjust and test upper clamp (100.0)
	RadarComp->AdjustTrait(TEXT("EmpiricalRigor"), 60.0f);
	TestEqual(TEXT("Clamped to 100.0 max"), RadarComp->GetRadarData().EmpiricalRigor, 100.0f);

	// Adjust and test lower clamp (0.0)
	RadarComp->AdjustTrait(TEXT("SafetyDiscipline"), -80.0f);
	TestEqual(TEXT("Clamped to 0.0 min"), RadarComp->GetRadarData().SafetyDiscipline, 0.0f);

	return true;
}

// Test 2: Circular radar polygon vertex generation
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPsychometricRadarPolygonGeometryTest,
	"Labcraft.Character.PsychometricRadar.PolygonGeometryGeneration",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPsychometricRadarPolygonGeometryTest::RunTest(const FString& Parameters)
{
	UPsychometricRadarComponent* RadarComp = NewObject<UPsychometricRadarComponent>();
	TestNotNull(TEXT("Psychometric radar component instantiated"), RadarComp);

	// With all traits at 50.0 and MaxRadius = 100.0, each vertex radius should be 50.0 pixels
	TArray<FVector2D> Vertices = RadarComp->CalculateRadarPolygonVertices(100.0f);
	TestEqual(TEXT("Exactly 8 vertices generated for 8-axis spider graph"), Vertices.Num(), 8);

	// Apex (index 0, EmpiricalRigor) is top-anchored: angle = -PI/2 -> X = 0, Y = -50.0
	TestNearlyEqual(TEXT("Index 0 X is 0.0"), Vertices[0].X, 0.0f, 0.01f);
	TestNearlyEqual(TEXT("Index 0 Y is -50.0 (top anchored)"), Vertices[0].Y, -50.0f, 0.01f);

	// Vertex 2 (index 2, Angle = 0) -> X = 50.0, Y = 0.0
	TestNearlyEqual(TEXT("Index 2 X is 50.0 (right anchored)"), Vertices[2].X, 50.0f, 0.01f);
	TestNearlyEqual(TEXT("Index 2 Y is 0.0"), Vertices[2].Y, 0.0f, 0.01f);

	return true;
}

// Test 3: Dominant Archetype, Spikes, and Deficits detection
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPsychometricRadarArchetypeAndSpikesTest,
	"Labcraft.Character.PsychometricRadar.ArchetypeResolutionAndSpikes",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPsychometricRadarArchetypeAndSpikesTest::RunTest(const FString& Parameters)
{
	UPsychometricRadarComponent* RadarComp = NewObject<UPsychometricRadarComponent>();
	TestNotNull(TEXT("Psychometric radar component instantiated"), RadarComp);

	// Boost Spagyric Attunement to 95 and reduce Clandestine Discretion to 20
	RadarComp->AdjustTrait(TEXT("SpagyricAttunement"), 45.0f);
	RadarComp->AdjustTrait(TEXT("ClandestineDiscretion"), -30.0f);

	TestEqual(TEXT("Spagyric Attunement is 95"), RadarComp->GetRadarData().SpagyricAttunement, 95.0f);
	TestEqual(TEXT("Clandestine Discretion is 20"), RadarComp->GetRadarData().ClandestineDiscretion, 20.0f);

	// Check Dominant Archetype
	FString Dominant = RadarComp->ResolveDominantArchetype();
	TestEqual(TEXT("Dominant archetype should be Spagyric Arch-Mage"), Dominant, TEXT("Spagyric Arch-Mage"));

	// Check Spikes (>= 75.0) and Deficits (<= 30.0)
	TArray<FName> Spikes = RadarComp->GetRadarSpikes();
	TestTrue(TEXT("SpagyricAttunement is in Spikes"), Spikes.Contains(TEXT("SpagyricAttunement")));

	TArray<FName> Deficits = RadarComp->GetRadarDeficits();
	TestTrue(TEXT("ClandestineDiscretion is in Deficits"), Deficits.Contains(TEXT("ClandestineDiscretion")));

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
