// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Character/OpenWorldProgressionTypes.h"
#include "Character/PsychometricRadarComponent.h"
#include "Character/OpenWorldMerchantSubsystem.h"
#include "Character/MerchantStallActor.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * Story 005-3 Test 1: Merchant dialogue and attitude evaluation for academic factions.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FOpenWorldMerchantPhysicalAttitudeTest,
    "Labcraft.OpenWorld.Merchant.PhysicalAttitudeEvaluation",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FOpenWorldMerchantPhysicalAttitudeTest::RunTest(const FString& Parameters)
{
    UOpenWorldMerchantSubsystem* MerchantSub = NewObject<UOpenWorldMerchantSubsystem>();
    MerchantSub->Initialize(FSubsystemCollectionBase());

    AMerchantStallActor* StallActor = NewObject<AMerchantStallActor>();
    StallActor->MerchantFaction = TEXT("Academic");

    FPsychometricRadarData AcademicRadar;
    AcademicRadar.SafetyDiscipline = 85.0f;
    AcademicRadar.EmpiricalRigor = 80.0f;
    AcademicRadar.SocialDiplomacy = 60.0f;
    AcademicRadar.ClandestineDiscretion = 15.0f;

    FMerchantDialogueResponse Response = StallActor->InteractWithMerchant(AcademicRadar, MerchantSub);

    TestTrue(TEXT("Effective price multiplier gives discount (< 1.0)"), Response.EffectivePriceMultiplier < 1.0f);
    TestFalse(TEXT("No hazard refusal for high safety discipline"), Response.bRefusesHazardousTrade);
    TestFalse(TEXT("Academic stall does not unlock contraband with low discretion"), Response.bUnlocksContraband);
    TestTrue(TEXT("Academic greeting received"), Response.GreetingText.ToString().Contains(TEXT("esteem")));

    return true;
}

/**
 * Story 005-3 Test 2: Black market attitude and contraband unlock in undercroft slums.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FOpenWorldMerchantPhysicalBlackMarketTest,
    "Labcraft.OpenWorld.Merchant.PhysicalBlackMarketAttitude",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FOpenWorldMerchantPhysicalBlackMarketTest::RunTest(const FString& Parameters)
{
    UOpenWorldMerchantSubsystem* MerchantSub = NewObject<UOpenWorldMerchantSubsystem>();
    MerchantSub->Initialize(FSubsystemCollectionBase());

    AMerchantStallActor* BlackMarketStall = NewObject<AMerchantStallActor>();
    BlackMarketStall->MerchantFaction = TEXT("General");

    FPsychometricRadarData ShadowRadar;
    ShadowRadar.SafetyDiscipline = 25.0f;
    ShadowRadar.ClandestineDiscretion = 90.0f;
    ShadowRadar.SpagyricAttunement = 85.0f;
    ShadowRadar.SocialDiplomacy = 40.0f;

    FMerchantDialogueResponse Response = BlackMarketStall->InteractWithMerchant(ShadowRadar, MerchantSub);

    TestTrue(TEXT("Hazardous sales refused due to safety violations"), Response.bRefusesHazardousTrade);
    TestTrue(TEXT("Contraband unlocked from high clandestine discretion"), Response.bUnlocksContraband);
    TestTrue(TEXT("Spagyric exotics unlocked from high attunement"), Response.bUnlocksSpagyricExotics);

    return true;
}

/**
 * Story 005-3 Test 3: Market purchase transactions through physical stall actor.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FOpenWorldMerchantPhysicalPurchaseTest,
    "Labcraft.OpenWorld.Merchant.PhysicalPurchaseTransaction",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FOpenWorldMerchantPhysicalPurchaseTest::RunTest(const FString& Parameters)
{
    UOpenWorldMerchantSubsystem* MerchantSub = NewObject<UOpenWorldMerchantSubsystem>();
    MerchantSub->Initialize(FSubsystemCollectionBase());

    AMerchantStallActor* StallActor = NewObject<AMerchantStallActor>();

    // Register a market listing for Borosilicate Condenser
    FMarketplaceTradeListing Listing;
    Listing.ListingID = TEXT("LIST_CONDENSER_01");
    Listing.ItemID = TEXT("EQUIP_BOROSILICATE_CONDENSER");
    Listing.DisplayName = FText::FromString(TEXT("Borosilicate Condenser"));
    Listing.BasePriceFlorins = 400;
    Listing.AvailableStock = 5;
    Listing.bIsContraband = false;

    MerchantSub->RegisterMarketListing(Listing);

    // Initial gold: 1000 Florins
    int32 PlayerGold = 1000;
    int32 OutRemainingGold = 0;
    FString OutPurchasedItem;

    bool bSuccess = StallActor->ExecutePurchase(
        TEXT("LIST_CONDENSER_01"), PlayerGold, OutRemainingGold, OutPurchasedItem, MerchantSub);

    TestTrue(TEXT("Purchase succeeded"), bSuccess);
    TestEqual(TEXT("Remaining gold is 600"), OutRemainingGold, 600);
    TestEqual(TEXT("Purchased item ID matches"), OutPurchasedItem, TEXT("EQUIP_BOROSILICATE_CONDENSER"));

    // Attempt purchase with insufficient gold (200 Florins)
    int32 PoorGold = 200;
    int32 PoorRemaining = 0;
    FString PoorItem;

    bool bPoorSuccess = StallActor->ExecutePurchase(
        TEXT("LIST_CONDENSER_01"), PoorGold, PoorRemaining, PoorItem, MerchantSub);

    TestFalse(TEXT("Purchase with insufficient gold fails"), bPoorSuccess);
    TestEqual(TEXT("Gold was not deducted"), PoorGold, 200);

    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
