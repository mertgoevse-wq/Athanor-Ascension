// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Character/PsychometricRadarComponent.h"
#include "Character/OpenWorldMerchantSubsystem.h"
#include "RPG/LabcraftQuestSubsystem.h"
#include "RPG/BountyBoardActor.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * Story 005-4 Test 1: Adaptive quest generation based on player psychometric radar.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FOpenWorldAdaptiveBountyGenerationTest,
    "Labcraft.OpenWorld.Bounty.AdaptiveGeneration",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FOpenWorldAdaptiveBountyGenerationTest::RunTest(const FString& Parameters)
{
    UOpenWorldMerchantSubsystem* MerchantSub = NewObject<UOpenWorldMerchantSubsystem>();
    MerchantSub->Initialize(FSubsystemCollectionBase());

    ABountyBoardActor* BoardActor = NewObject<ABountyBoardActor>();

    FPsychometricRadarData Radar;
    Radar.EmpiricalRigor = 92.0f;
    Radar.SafetyDiscipline = 80.0f;
    Radar.SpagyricAttunement = 40.0f;
    Radar.ClandestineDiscretion = 20.0f;

    TArray<FAdaptiveQuestRecommendation> Recommendations = BoardActor->QueryAvailableBounties(Radar, MerchantSub);

    TestTrue(TEXT("Adaptive recommendations returned"), Recommendations.Num() > 0);

    bool bHasRigorBounty = false;
    for (const FAdaptiveQuestRecommendation& Rec : Recommendations)
    {
        if (Rec.AssociatedTraitName.Contains(TEXT("Rigor")) || Rec.QuestTitle.ToString().Contains(TEXT("Distillation")) || Rec.QuestTitle.ToString().Contains(TEXT("Analysis")))
        {
            bHasRigorBounty = true;
            break;
        }
    }

    TestTrue(TEXT("Found rigor-tailored synthesis recommendation"), bHasRigorBounty);

    return true;
}

/**
 * Story 005-4 Test 2: Bounty board registration into canonical quest subsystem.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FOpenWorldBountyQuestRegistrationTest,
    "Labcraft.OpenWorld.Bounty.RegistrationAndState",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FOpenWorldBountyQuestRegistrationTest::RunTest(const FString& Parameters)
{
    ULabcraftQuestSubsystem* QuestSub = NewObject<ULabcraftQuestSubsystem>();
    QuestSub->Initialize(FSubsystemCollectionBase());

    ABountyBoardActor* BoardActor = NewObject<ABountyBoardActor>();

    TestEqual(TEXT("Initial active bounties = 0"), BoardActor->GetActiveBountyCount(QuestSub), 0);

    FAdaptiveQuestRecommendation Bounty;
    Bounty.QuestID = TEXT("BOUNTY_ETHANOL_01");
    Bounty.QuestTitle = FText::FromString(TEXT("Municipal Reagent Reserve: Ethanol"));
    Bounty.AssociatedTraitName = TEXT("CHEM_ETHANOL");
    Bounty.RewardGoldFlorins = 300;

    bool bAccepted = BoardActor->AcceptBounty(Bounty, QuestSub);
    TestTrue(TEXT("Bounty accepted"), bAccepted);
    TestEqual(TEXT("Active bounties count is now 1"), BoardActor->GetActiveBountyCount(QuestSub), 1);
    TestFalse(TEXT("Bounty is not completed yet"), BoardActor->IsBountyCompleted(TEXT("BOUNTY_ETHANOL_01"), QuestSub));

    return true;
}

/**
 * Story 005-4 Test 3: Active quest concurrency limit (max 5 active bounties).
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FOpenWorldBountyActiveLimitTest,
    "Labcraft.OpenWorld.Bounty.ConcurrencyLimit",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FOpenWorldBountyActiveLimitTest::RunTest(const FString& Parameters)
{
    ULabcraftQuestSubsystem* QuestSub = NewObject<ULabcraftQuestSubsystem>();
    QuestSub->Initialize(FSubsystemCollectionBase());

    ABountyBoardActor* BoardActor = NewObject<ABountyBoardActor>();

    // Register 5 active bounties
    for (int32 i = 1; i <= 5; ++i)
    {
        FAdaptiveQuestRecommendation Bounty;
        Bounty.QuestID = FString::Printf(TEXT("BOUNTY_SLOT_%d"), i);
        Bounty.QuestTitle = FText::FromString(FString::Printf(TEXT("Commission #%d"), i));
        Bounty.AssociatedTraitName = TEXT("REAGENT_TEST");

        bool bOk = BoardActor->AcceptBounty(Bounty, QuestSub);
        TestTrue(TEXT("Bounty registered under limit"), bOk);
    }

    TestEqual(TEXT("Active bounty count is 5 (at limit)"), BoardActor->GetActiveBountyCount(QuestSub), 5);

    // Attempt to register a 6th bounty -> Must be rejected
    FAdaptiveQuestRecommendation OverflowBounty;
    OverflowBounty.QuestID = TEXT("BOUNTY_SLOT_6");
    OverflowBounty.QuestTitle = FText::FromString(TEXT("Overflow Commission"));
    OverflowBounty.AssociatedTraitName = TEXT("REAGENT_OVERFLOW");

    bool bOverflowAccepted = BoardActor->AcceptBounty(OverflowBounty, QuestSub);
    TestFalse(TEXT("6th bounty rejected due to limit"), bOverflowAccepted);
    TestEqual(TEXT("Active bounty count remains clamped at 5"), BoardActor->GetActiveBountyCount(QuestSub), 5);

    return true;
}

/**
 * Story 005-4 Test 4: Analytical verification and bounty completion.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FOpenWorldBountyVerificationCompletionTest,
    "Labcraft.OpenWorld.Bounty.VerificationCompletion",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FOpenWorldBountyVerificationCompletionTest::RunTest(const FString& Parameters)
{
    ULabcraftQuestSubsystem* QuestSub = NewObject<ULabcraftQuestSubsystem>();
    QuestSub->Initialize(FSubsystemCollectionBase());

    ABountyBoardActor* BoardActor = NewObject<ABountyBoardActor>();

    FAdaptiveQuestRecommendation Bounty;
    Bounty.QuestID = TEXT("BOUNTY_AZUR_01");
    Bounty.QuestTitle = FText::FromString(TEXT("High-Purity Azurschwefel"));
    Bounty.AssociatedTraitName = TEXT("Azurschwefel_Sample");

    BoardActor->AcceptBounty(Bounty, QuestSub);
    TestFalse(TEXT("Initially incomplete"), BoardActor->IsBountyCompleted(TEXT("BOUNTY_AZUR_01"), QuestSub));

    // Submit analytical proof with 96.5% purity (exceeds 95.0% threshold)
    const FString SpectralProof = TEXT("NMR_PEAKS: [7.24, 3.88, 1.25]; MS_BASE_PEAK: 248.1; PURITY: 96.5%");
    bool bVerified = BoardActor->SubmitBountyVerification(
        TEXT("BOUNTY_AZUR_01"), TEXT("Azurschwefel_Sample"), 96.5f, SpectralProof, QuestSub);

    TestTrue(TEXT("Verification succeeded and satisfied threshold"), bVerified);
    TestTrue(TEXT("Bounty is now marked complete"), BoardActor->IsBountyCompleted(TEXT("BOUNTY_AZUR_01"), QuestSub));

    // Completed bounty no longer counts against active limit
    TestEqual(TEXT("Active bounty count decremented back to 0"), BoardActor->GetActiveBountyCount(QuestSub), 0);

    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
