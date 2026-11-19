// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Character/OpenWorldProgressionTypes.h"
#include "Character/OpenWorldBankingSubsystem.h"
#include "Character/OpenWorldMerchantSubsystem.h"

#if WITH_DEV_AUTOMATION_TESTS

// Test 1: Open World Bank Vault Storage & Stacking
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOpenWorldBankingTest,
    "Labcraft.OpenWorld.BankingStorageAndStacking",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FOpenWorldBankingTest::RunTest(const FString& Parameters)
{
    UOpenWorldBankingSubsystem* Bank = NewObject<UOpenWorldBankingSubsystem>();
    Bank->Initialize(FSubsystemCollectionBase());

    TestEqual(TEXT("Initial vault empty"), Bank->GetOccupiedSlotCount(), 0);
    TestEqual(TEXT("Initial capacity is 100"), Bank->GetMaxVaultCapacity(), 100);

    // Deposit 50 units of high-grade Ethanol
    FGuid EthanolGuid;
    bool bDep1 = Bank->DepositItem(TEXT("CHEM_ETHANOL"), 50, 99.5f, false, EthanolGuid);
    TestTrue(TEXT("First deposit succeeded"), bDep1);
    TestEqual(TEXT("Occupied slots = 1"), Bank->GetOccupiedSlotCount(), 1);

    // Deposit 30 more units of identical Ethanol -> Should stack into existing slot
    FGuid EthanolGuid2;
    bool bDep2 = Bank->DepositItem(TEXT("CHEM_ETHANOL"), 30, 99.5f, false, EthanolGuid2);
    TestTrue(TEXT("Second deposit succeeded"), bDep2);
    TestEqual(TEXT("Occupied slots still = 1 (stacked)"), Bank->GetOccupiedSlotCount(), 1);
    TestEqual(TEXT("Guids match"), EthanolGuid, EthanolGuid2);

    FBankStorageSlot FoundSlot;
    TestTrue(TEXT("Found slot"), Bank->FindVaultSlot(EthanolGuid, FoundSlot));
    TestEqual(TEXT("Total stacked quantity = 80"), FoundSlot.StackQuantity, 80);

    // Deposit sealed glassware -> Must NOT stack, creates discrete slot
    FGuid FlaskGuid;
    bool bDep3 = Bank->DepositItem(TEXT("EQUIP_ANIMA_MATRIX_FLASK"), 1, 95.0f, true, FlaskGuid);
    TestTrue(TEXT("Flask deposit succeeded"), bDep3);
    TestEqual(TEXT("Occupied slots = 2"), Bank->GetOccupiedSlotCount(), 2);

    // Partial withdrawal: withdraw 30 Ethanol
    FBankStorageSlot Withdrawn;
    bool bWithdraw = Bank->WithdrawItem(EthanolGuid, 30, Withdrawn);
    TestTrue(TEXT("Withdraw succeeded"), bWithdraw);
    TestEqual(TEXT("Withdrawn quantity = 30"), Withdrawn.StackQuantity, 30);

    Bank->FindVaultSlot(EthanolGuid, FoundSlot);
    TestEqual(TEXT("Remaining Ethanol = 50"), FoundSlot.StackQuantity, 50);

    return true;
}

// Test 2: Psychometric Radar Merchant Attitude, Discounts & Contraband Gating
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOpenWorldMerchantAttitudeTest,
    "Labcraft.OpenWorld.MerchantAttitudeAndPsychometricRadar",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FOpenWorldMerchantAttitudeTest::RunTest(const FString& Parameters)
{
    UOpenWorldMerchantSubsystem* MerchantSub = NewObject<UOpenWorldMerchantSubsystem>();
    MerchantSub->Initialize(FSubsystemCollectionBase());

    // Profile A: Academic Scholar (High Rigor 85, High Diplomacy 75, High Safety 90)
    FPsychometricRadarData ScholarRadar;
    ScholarRadar.EmpiricalRigor = 85.0f;
    ScholarRadar.SocialDiplomacy = 75.0f;
    ScholarRadar.SafetyDiscipline = 90.0f;
    ScholarRadar.ClandestineDiscretion = 20.0f;

    FMerchantDialogueResponse ScholarResponse = MerchantSub->EvaluateMerchantInteraction(ScholarRadar, TEXT("Academic"));
    // Diplomacy discount: 0.20 * 0.75 = 0.15; Academic discount: 0.15 -> Multiplier: 1.0 - 0.15 - 0.15 = 0.70 (30% off)
    TestNearlyEqual(TEXT("Scholar gets 30% combined discount"), ScholarResponse.EffectivePriceMultiplier, 0.70f, 0.05f);
    TestFalse(TEXT("Scholar is not refused hazardous trade"), ScholarResponse.bRefusesHazardousTrade);
    TestFalse(TEXT("Low discretion does not unlock contraband"), ScholarResponse.bUnlocksContraband);
    TestTrue(TEXT("Academic greeting received"), ScholarResponse.GreetingText.ToString().Contains(TEXT("esteem")));

    // Profile B: Reckless Rogue Chemist (Low Safety 20, High Discretion 90, High Spagyric 80)
    FPsychometricRadarData RogueRadar;
    RogueRadar.SafetyDiscipline = 20.0f;
    RogueRadar.ClandestineDiscretion = 90.0f;
    RogueRadar.SpagyricAttunement = 80.0f;
    RogueRadar.SocialDiplomacy = 40.0f;

    FMerchantDialogueResponse RogueResponse = MerchantSub->EvaluateMerchantInteraction(RogueRadar, TEXT("General"));
    TestTrue(TEXT("Hazardous sales refused due to safety citation"), RogueResponse.bRefusesHazardousTrade);
    TestTrue(TEXT("Contraband unlocked from high discretion"), RogueResponse.bUnlocksContraband);
    TestTrue(TEXT("Exotic spagyrics unlocked from high attunement"), RogueResponse.bUnlocksSpagyricExotics);

    return true;
}

// Test 3: Adaptive Quests & Marketplace Trade Transactions
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOpenWorldQuestsAndTradeTest,
    "Labcraft.OpenWorld.AdaptiveQuestsAndMarketTrade",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FOpenWorldQuestsAndTradeTest::RunTest(const FString& Parameters)
{
    UOpenWorldMerchantSubsystem* MerchantSub = NewObject<UOpenWorldMerchantSubsystem>();
    MerchantSub->Initialize(FSubsystemCollectionBase());

    // Generate quests for profile with Rigor spike and Safety deficit
    FPsychometricRadarData TestRadar;
    TestRadar.EmpiricalRigor = 85.0f;    // Spike
    TestRadar.SafetyDiscipline = 25.0f;  // Deficit

    TArray<FAdaptiveQuestRecommendation> Quests = MerchantSub->GenerateAdaptiveQuests(TestRadar);
    TestTrue(TEXT("Generated multiple adaptive quests"), Quests.Num() >= 2);

    bool bHasRigorMastery = false;
    bool bHasSafetyRemediation = false;
    for (const FAdaptiveQuestRecommendation& Q : Quests)
    {
        if (Q.AssociatedTraitName == TEXT("EmpiricalRigor") && !Q.bIsDeficitRemediation)
        {
            bHasRigorMastery = true;
        }
        if (Q.AssociatedTraitName == TEXT("SafetyDiscipline") && Q.bIsDeficitRemediation)
        {
            bHasSafetyRemediation = true;
        }
    }
    TestTrue(TEXT("Contains Rigor mastery quest"), bHasRigorMastery);
    TestTrue(TEXT("Contains Safety deficit remediation quest"), bHasSafetyRemediation);

    // Test Marketplace Purchasing
    TestTrue(TEXT("Market has listings"), MerchantSub->GetTradeListings().Num() > 0);

    int32 PlayerGold = 200;
    int32 RemainingGold = 0;
    FString PurchasedItem;
    // LIST_001 is Borosilicate Vigreux Column for 150 florins
    bool bBought = MerchantSub->PurchaseMarketListing(TEXT("LIST_001"), PlayerGold, RemainingGold, PurchasedItem);
    TestTrue(TEXT("Purchase succeeded"), bBought);
    TestEqual(TEXT("Remaining gold is 50"), RemainingGold, 50);
    TestEqual(TEXT("Purchased Vigreux column"), PurchasedItem, TEXT("Borosilicate Vigreux Column"));

    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
