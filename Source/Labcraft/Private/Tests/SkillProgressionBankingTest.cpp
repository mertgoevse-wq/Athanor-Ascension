// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Progression/SkillProgressionTypes.h"
#include "Progression/SkillProgressionSubsystem.h"
#include "Progression/LaboratoryTerminalActor.h"
#include "GameplayTagContainer.h"

#if WITH_DEV_AUTOMATION_TESTS

// TC-SKILL-004-A: Dual-state XP tracking (Unbanked vs Banked separation)
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLabcraftDualStateXPTrackingTest,
	"Labcraft.Progression.Banking.DualStateXPTracking",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLabcraftDualStateXPTrackingTest::RunTest(const FString& Parameters)
{
	USkillProgressionSubsystem* Subsystem = NewObject<USkillProgressionSubsystem>();
	Subsystem->InitializeProgression();

	const EDisciplineSkillTree Discipline = EDisciplineSkillTree::InorganicSynthesis;

	// Initially 0.0 Banked and 0.0 Unbanked
	FDisciplineProgressRecord InitialRecord;
	Subsystem->GetDisciplineRecord(Discipline, InitialRecord);
	TestEqual(TEXT("Initial Banked XP must be 0.0"), InitialRecord.BankedXP, 0.0);
	TestEqual(TEXT("Initial Unbanked XP must be 0.0"), InitialRecord.UnbankedXP, 0.0);

	// Award 1500 XP to unbanked
	Subsystem->AwardUnbankedXP(Discipline, 1500.0);

	FDisciplineProgressRecord PostAwardRecord;
	Subsystem->GetDisciplineRecord(Discipline, PostAwardRecord);
	TestEqual(TEXT("Banked XP must remain 0.0 before banking"), PostAwardRecord.BankedXP, 0.0);
	TestEqual(TEXT("Unbanked XP must be 1500.0"), PostAwardRecord.UnbankedXP, 1500.0);
	TestEqual(TEXT("Total XP should reflect 1500.0"), PostAwardRecord.GetTotalXP(), 1500.0);

	return true;
}

// TC-SKILL-004-B: Laboratory terminal banking transfer
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLabcraftTerminalBankingTransferTest,
	"Labcraft.Progression.Banking.TerminalTransfer",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLabcraftTerminalBankingTransferTest::RunTest(const FString& Parameters)
{
	USkillProgressionSubsystem* Subsystem = NewObject<USkillProgressionSubsystem>();
	Subsystem->InitializeProgression();

	ALaboratoryTerminalActor* Terminal = NewObject<ALaboratoryTerminalActor>();
	TestNotNull(TEXT("Terminal actor should instantiate"), Terminal);

	const EDisciplineSkillTree Discipline = EDisciplineSkillTree::PhysicalThermodynamics;
	Subsystem->AwardUnbankedXP(Discipline, 3200.0);

	double OutBankedXP = 0.0;
	const bool bBanked = Terminal->InteractBankXP(Subsystem, OutBankedXP);

	TestTrue(TEXT("Banking interaction should succeed on operational terminal"), bBanked);
	TestEqual(TEXT("Banked XP return value should match 3200.0"), OutBankedXP, 3200.0);

	FDisciplineProgressRecord Record;
	Subsystem->GetDisciplineRecord(Discipline, Record);
	TestEqual(TEXT("Banked XP must now be 3200.0"), Record.BankedXP, 3200.0);
	TestEqual(TEXT("Unbanked XP must be drained to 0.0"), Record.UnbankedXP, 0.0);

	return true;
}

// TC-SKILL-004-C: Emergency clinic triage penalty (10% unbanked deduction, banked untouched)
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLabcraftTriageIncapacitationPenaltyTest,
	"Labcraft.Progression.Banking.TriagePenalty",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLabcraftTriageIncapacitationPenaltyTest::RunTest(const FString& Parameters)
{
	USkillProgressionSubsystem* Subsystem = NewObject<USkillProgressionSubsystem>();
	Subsystem->InitializeProgression();

	const EDisciplineSkillTree Discipline = EDisciplineSkillTree::Biochemistry;

	// Bank 10,000 XP safely
	Subsystem->AwardUnbankedXP(Discipline, 10000.0);
	Subsystem->BankAllUnbankedXP(FGameplayTagContainer());

	// Now gain 2,000 unbanked XP in field
	Subsystem->AwardUnbankedXP(Discipline, 2000.0);

	// Character suffers critical accident -> Emergency clinic triage applies 10% penalty
	Subsystem->ApplyIncapacitationPenalty(0.10);

	FDisciplineProgressRecord Record;
	Subsystem->GetDisciplineRecord(Discipline, Record);

	// Banked XP must be completely untouched
	TestEqual(TEXT("Banked XP must remain 10,000.0 untouched by triage"), Record.BankedXP, 10000.0);

	// Unbanked XP suffers 10% deduction: 2000 - 200 = 1800
	TestNearlyEqual(TEXT("Unbanked XP must suffer 10% penalty (1800.0 remaining)"), Record.UnbankedXP, 1800.0, 1e-4);

	return true;
}

// TC-SKILL-004-D: Hazard-gated banking rejection
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLabcraftHazardGatedBankingTest,
	"Labcraft.Progression.Banking.HazardGatedRejection",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLabcraftHazardGatedBankingTest::RunTest(const FString& Parameters)
{
	USkillProgressionSubsystem* Subsystem = NewObject<USkillProgressionSubsystem>();
	Subsystem->InitializeProgression();

	ALaboratoryTerminalActor* Terminal = NewObject<ALaboratoryTerminalActor>();
	const EDisciplineSkillTree Discipline = EDisciplineSkillTree::ChemicalEngineering;
	Subsystem->AwardUnbankedXP(Discipline, 5000.0);

	// Add Fire hazard to room
	const FGameplayTag FireTag = FGameplayTag::RequestGameplayTag(FName("Hazard.Fire"), false);
	Terminal->SetRoomHazardActive(FireTag, true);

	TestFalse(TEXT("Terminal CanPerformBanking should be false while fire is active"), Terminal->CanPerformBanking());

	double OutBankedXP = 0.0;
	const bool bBanked = Terminal->InteractBankXP(Subsystem, OutBankedXP);
	TestFalse(TEXT("InteractBankXP must be blocked by active fire hazard"), bBanked);
	TestEqual(TEXT("No XP should be banked during hazard breach"), OutBankedXP, 0.0);

	FDisciplineProgressRecord Record;
	Subsystem->GetDisciplineRecord(Discipline, Record);
	TestEqual(TEXT("Unbanked XP must remain safe in unbanked buffer"), Record.UnbankedXP, 5000.0);
	TestEqual(TEXT("Banked XP must remain 0.0"), Record.BankedXP, 0.0);

	// Extinguish fire
	Terminal->SetRoomHazardActive(FireTag, false);
	TestTrue(TEXT("Terminal CanPerformBanking is restored after hazard cleared"), Terminal->CanPerformBanking());

	const bool bBankedPostClear = Terminal->InteractBankXP(Subsystem, OutBankedXP);
	TestTrue(TEXT("Banking succeeds after extinguishing hazard"), bBankedPostClear);
	TestEqual(TEXT("All 5000 XP banked"), OutBankedXP, 5000.0);

	return true;
}

// TC-SKILL-004-E: Full discipline perk respec and refund
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLabcraftPerkRespecReallocationTest,
	"Labcraft.Progression.Banking.PerkRespec",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FLabcraftPerkRespecReallocationTest::RunTest(const FString& Parameters)
{
	USkillProgressionSubsystem* Subsystem = NewObject<USkillProgressionSubsystem>();
	Subsystem->InitializeProgression();

	ALaboratoryTerminalActor* Terminal = NewObject<ALaboratoryTerminalActor>();
	const EDisciplineSkillTree Discipline = EDisciplineSkillTree::MaterialsScience;

	// Bank 30,000 XP and advance to Adept and Expert (Total points = 3)
	Subsystem->AwardUnbankedXP(Discipline, 30000.0);
	Subsystem->BankAllUnbankedXP(FGameplayTagContainer());

	Subsystem->AdvanceTier(Discipline, FGameplayTagContainer()); // to Adept
	Subsystem->AdvanceTier(Discipline, FGameplayTagContainer()); // to Expert

	FDisciplineProgressRecord Record;
	Subsystem->GetDisciplineRecord(Discipline, Record);
	TestEqual(TEXT("Total perk points earned should be 3"), Record.TotalPerkPointsEarned, 3);
	TestEqual(TEXT("Available perk points should be 3"), Record.AvailablePerkPoints, 3);

	// Spend 2 perk points
	const FGameplayTag PerkA = FGameplayTag::RequestGameplayTag(FName("Perk.MaterialsScience.NanostructureSynthesis"), false);
	const FGameplayTag PerkB = FGameplayTag::RequestGameplayTag(FName("Perk.MaterialsScience.GrapheneExfoliation"), false);

	Subsystem->UnlockPerk(Discipline, PerkA);
	Subsystem->UnlockPerk(Discipline, PerkB);

	Subsystem->GetDisciplineRecord(Discipline, Record);
	TestEqual(TEXT("Available perk points should drop to 1 after spending 2"), Record.AvailablePerkPoints, 1);
	TestTrue(TEXT("PerkA should be unlocked"), Subsystem->HasUnlockedPerk(Discipline, PerkA));
	TestTrue(TEXT("PerkB should be unlocked"), Subsystem->HasUnlockedPerk(Discipline, PerkB));

	// Perform terminal respec
	const bool bRespecSuccess = Terminal->InteractRespec(Subsystem, Discipline);
	TestTrue(TEXT("InteractRespec should succeed"), bRespecSuccess);

	Subsystem->GetDisciplineRecord(Discipline, Record);
	TestEqual(TEXT("Available perk points should be refunded back to 3"), Record.AvailablePerkPoints, 3);
	TestFalse(TEXT("PerkA should be cleared"), Subsystem->HasUnlockedPerk(Discipline, PerkA));
	TestFalse(TEXT("PerkB should be cleared"), Subsystem->HasUnlockedPerk(Discipline, PerkB));

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
