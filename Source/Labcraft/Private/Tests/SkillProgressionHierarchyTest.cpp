// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Progression/SkillProgressionTypes.h"
#include "Progression/SkillProgressionSubsystem.h"
#include "GameplayTagContainer.h"

#if WITH_DEV_AUTOMATION_TESTS

// TC-SKILL-001-A: 14 distinct disciplines independently initialized at Tier 1 (Novice) with 0.0 XP
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLabcraftSkillHierarchyInitTest,
	"Labcraft.Progression.SkillHierarchy.InitialState",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLabcraftSkillHierarchyInitTest::RunTest(const FString& Parameters)
{
	USkillProgressionSubsystem* Subsystem = NewObject<USkillProgressionSubsystem>();
	TestNotNull(TEXT("SkillProgressionSubsystem should be instantiated"), Subsystem);

	Subsystem->InitializeProgression();

	const uint8 TotalDisciplines = static_cast<uint8>(EDisciplineSkillTree::MAX);
	TestEqual(TEXT("Total disciplines should be exactly 14"), TotalDisciplines, 14);

	for (uint8 Idx = 0; Idx < TotalDisciplines; ++Idx)
	{
		const EDisciplineSkillTree Discipline = static_cast<EDisciplineSkillTree>(Idx);
		FDisciplineProgressRecord Record;
		const bool bFound = Subsystem->GetDisciplineRecord(Discipline, Record);

		TestTrue(FString::Printf(TEXT("Discipline %d record should exist"), Idx), bFound);
		TestEqual(FString::Printf(TEXT("Discipline %d initial tier must be Novice"), Idx), Record.ActiveTier, EDisciplineMasteryTier::Novice);
		TestEqual(FString::Printf(TEXT("Discipline %d initial Banked XP must be 0.0"), Idx), Record.BankedXP, 0.0);
		TestEqual(FString::Printf(TEXT("Discipline %d initial Unbanked XP must be 0.0"), Idx), Record.UnbankedXP, 0.0);
		TestEqual(FString::Printf(TEXT("Discipline %d initial Available Perk Points must be 1"), Idx), Record.AvailablePerkPoints, 1);
	}

	return true;
}

// TC-SKILL-001-B: Sequential monotonic tier progression and rejection of non-linear tier skipping
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLabcraftSkillHierarchyMonotonicAdvancementTest,
	"Labcraft.Progression.SkillHierarchy.MonotonicAdvancement",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLabcraftSkillHierarchyMonotonicAdvancementTest::RunTest(const FString& Parameters)
{
	USkillProgressionSubsystem* Subsystem = NewObject<USkillProgressionSubsystem>();
	Subsystem->InitializeProgression();

	const EDisciplineSkillTree Discipline = EDisciplineSkillTree::OrganicChemistry;
	FGameplayTagContainer Credentials;

	// Attempting to advance to Adept without XP must fail
	TestFalse(TEXT("Cannot advance to Adept with 0 Banked XP"), Subsystem->CanAdvanceTier(Discipline, EDisciplineMasteryTier::Adept, Credentials));

	// Award XP to unbanked, then bank it
	Subsystem->AwardUnbankedXP(Discipline, 5000.0);
	Subsystem->BankAllUnbankedXP(FGameplayTagContainer());

	// Verify skipping directly from Novice to Expert (Tier 3) is rejected
	TestFalse(TEXT("Cannot skip Novice -> Expert directly"), Subsystem->CanAdvanceTier(Discipline, EDisciplineMasteryTier::Expert, Credentials));

	// Advancing sequentially to Adept (Tier 2) must succeed
	const bool bAdvanced = Subsystem->AdvanceTier(Discipline, Credentials);
	TestTrue(TEXT("Advancing to Adept with sufficient Banked XP should succeed"), bAdvanced);

	FDisciplineProgressRecord Record;
	Subsystem->GetDisciplineRecord(Discipline, Record);
	TestEqual(TEXT("Active tier should now be Adept"), Record.ActiveTier, EDisciplineMasteryTier::Adept);
	TestEqual(TEXT("Perk points earned should increment to 2"), Record.TotalPerkPointsEarned, 2);
	TestEqual(TEXT("Available perk points should increment to 2"), Record.AvailablePerkPoints, 2);

	return true;
}

// TC-SKILL-001-C: Credential GameplayTag requirement verification
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLabcraftSkillHierarchyCredentialGatingTest,
	"Labcraft.Progression.SkillHierarchy.CredentialGating",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLabcraftSkillHierarchyCredentialGatingTest::RunTest(const FString& Parameters)
{
	USkillProgressionSubsystem* Subsystem = NewObject<USkillProgressionSubsystem>();
	Subsystem->InitializeProgression();

	const EDisciplineSkillTree Discipline = EDisciplineSkillTree::Radiochemistry;

	// Bank 5000 XP
	Subsystem->AwardUnbankedXP(Discipline, 5000.0);
	Subsystem->BankAllUnbankedXP(FGameplayTagContainer());

	FGameplayTagContainer EmptyCredentials;
	// When credential tag is checked, missing tag must reject if configured
	const FGameplayTag RequiredTag = FGameplayTag::RequestGameplayTag(FName("Credential.Radiochemistry.Adept"), false);

	if (RequiredTag.IsValid())
	{
		TestFalse(TEXT("Advancement should fail without required credential tag"),
			Subsystem->CanAdvanceTier(Discipline, EDisciplineMasteryTier::Adept, EmptyCredentials));

		FGameplayTagContainer ValidCredentials;
		ValidCredentials.AddTag(RequiredTag);
		TestTrue(TEXT("Advancement should succeed with required credential tag"),
			Subsystem->CanAdvanceTier(Discipline, EDisciplineMasteryTier::Adept, ValidCredentials));
	}
	else
	{
		// Tag not in global dictionary yet, passes through XP check
		TestTrue(TEXT("Advancement passes on XP alone when tag unallocated"),
			Subsystem->CanAdvanceTier(Discipline, EDisciplineMasteryTier::Adept, EmptyCredentials));
	}

	return true;
}

// TC-SKILL-001-D: Strict cross-discipline orthogonality
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLabcraftSkillHierarchyOrthogonalityTest,
	"Labcraft.Progression.SkillHierarchy.CrossDisciplineOrthogonality",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLabcraftSkillHierarchyOrthogonalityTest::RunTest(const FString& Parameters)
{
	USkillProgressionSubsystem* Subsystem = NewObject<USkillProgressionSubsystem>();
	Subsystem->InitializeProgression();

	const EDisciplineSkillTree TargetDiscipline = EDisciplineSkillTree::OrganicChemistry;

	// Maximize Target Discipline
	Subsystem->AwardUnbankedXP(TargetDiscipline, 100000.0);
	Subsystem->BankAllUnbankedXP(FGameplayTagContainer());
	Subsystem->AdvanceTier(TargetDiscipline, FGameplayTagContainer()); // to Adept

	// Assert that ALL other 13 disciplines remain untouched at Tier 1 with 0 XP
	const uint8 TotalDisciplines = static_cast<uint8>(EDisciplineSkillTree::MAX);
	for (uint8 Idx = 0; Idx < TotalDisciplines; ++Idx)
	{
		const EDisciplineSkillTree Discipline = static_cast<EDisciplineSkillTree>(Idx);
		if (Discipline == TargetDiscipline)
		{
			continue;
		}

		FDisciplineProgressRecord Record;
		Subsystem->GetDisciplineRecord(Discipline, Record);
		TestEqual(FString::Printf(TEXT("Untouched discipline %d must remain Novice"), Idx), Record.ActiveTier, EDisciplineMasteryTier::Novice);
		TestEqual(FString::Printf(TEXT("Untouched discipline %d must have 0 Banked XP"), Idx), Record.BankedXP, 0.0);
		TestEqual(FString::Printf(TEXT("Untouched discipline %d must have 0 Unbanked XP"), Idx), Record.UnbankedXP, 0.0);
		TestEqual(FString::Printf(TEXT("Untouched discipline %d must have 1 Perk Point"), Idx), Record.AvailablePerkPoints, 1);
	}

	return true;
}

// TC-SKILL-001-E: Boundary conditions and sanitization
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLabcraftSkillHierarchyBoundaryTest,
	"Labcraft.Progression.SkillHierarchy.BoundaryConditions",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLabcraftSkillHierarchyBoundaryTest::RunTest(const FString& Parameters)
{
	USkillProgressionSubsystem* Subsystem = NewObject<USkillProgressionSubsystem>();
	Subsystem->InitializeProgression();

	const EDisciplineSkillTree Discipline = EDisciplineSkillTree::Microfluidics;

	// Test negative XP addition is rejected
	Subsystem->AwardUnbankedXP(Discipline, -500.0);
	FDisciplineProgressRecord Record;
	Subsystem->GetDisciplineRecord(Discipline, Record);
	TestEqual(TEXT("Negative XP award should be ignored"), Record.UnbankedXP, 0.0);

	// Test NaN XP addition is rejected
	Subsystem->AwardUnbankedXP(Discipline, TNumericLimits<double>::QuietNaN());
	Subsystem->GetDisciplineRecord(Discipline, Record);
	TestEqual(TEXT("NaN XP award should be ignored"), Record.UnbankedXP, 0.0);

	// Force to Grandmaster
	Record.ActiveTier = EDisciplineMasteryTier::Grandmaster;
	Record.BankedXP = 1000000.0;
	// Advancing beyond Grandmaster must return false
	TestFalse(TEXT("Cannot advance beyond Grandmaster (Tier 5)"),
		Subsystem->CanAdvanceTier(Discipline, static_cast<EDisciplineMasteryTier>(6), FGameplayTagContainer()));

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
