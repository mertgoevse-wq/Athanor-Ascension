// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#include "Character/OpenWorldMerchantSubsystem.h"

#define LOCTEXT_NAMESPACE "LabcraftMerchantSubsystem"

void UOpenWorldMerchantSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    MarketListings.Empty();

    // Populate baseline open-world market listings
    auto AddListing = [this](const FString& ID, const FString& Seller, const FString& Reagent, int32 Qty, int32 Price)
    {
        FMarketplaceTradeListing Listing;
        Listing.ListingID = ID;
        Listing.SellerName = Seller;
        Listing.ReagentOrApparatusID = Reagent;
        Listing.Quantity = Qty;
        Listing.PriceInGoldFlorins = Price;
        RegisterMarketListing(Listing);
    };

    AddListing(TEXT("LIST_001"), TEXT("Guild Glassblower"), TEXT("Borosilicate Vigreux Column"), 1, 150);
    AddListing(TEXT("LIST_002"), TEXT("Academy Apothecary"), TEXT("Glacial Acetic Acid (99.8%)"), 5, 80);
    AddListing(TEXT("LIST_003"), TEXT("Undercroft Dealer"), TEXT("Rotes Quecksilber (Crude)"), 2, 600);
}

void UOpenWorldMerchantSubsystem::Deinitialize()
{
    MarketListings.Empty();
    Super::Deinitialize();
}

FMerchantDialogueResponse UOpenWorldMerchantSubsystem::EvaluateMerchantInteraction(
    const FPsychometricRadarData& RadarData,
    const FString& MerchantFaction)
{
    FMerchantDialogueResponse Response;
    Response.EffectivePriceMultiplier = 1.0f;

    // 1. Social Diplomacy Barter Discount (up to 20% off)
    const float DiplomacyDiscount = 0.20f * (FMath::Clamp(RadarData.SocialDiplomacy, 0.0f, 100.0f) / 100.0f);
    Response.EffectivePriceMultiplier -= DiplomacyDiscount;

    // 2. Empirical Rigor Academic Guild Affinity
    if (MerchantFaction == TEXT("Academic") && RadarData.EmpiricalRigor >= 75.0f)
    {
        Response.EffectivePriceMultiplier -= 0.15f;
        Response.GreetingText = LOCTEXT("GreetingAcademicHighRigor",
            "Greetings, esteemed scholar. The Royal Academy acknowledges your exceptional empirical rigor.");
        Response.AttitudeCommentary = LOCTEXT("CommentAcademicHighRigor",
            "We are pleased to offer our senior fellow discounts on high-precision analytical glassware.");
    }
    else
    {
        Response.GreetingText = LOCTEXT("GreetingStandard", "Welcome, traveler. Browse my alchemical wares.");
        Response.AttitudeCommentary = LOCTEXT("CommentStandard", "Standard municipal trade rates apply.");
    }

    // 3. Safety Discipline Gating
    if (RadarData.SafetyDiscipline <= 30.0f)
    {
        Response.bRefusesHazardousTrade = true;
        Response.AttitudeCommentary = LOCTEXT("CommentSafetyDeficit",
            "The merchant notes your singed cuffs and acid-pitted apron. 'Guild safety code strictly forbids selling volatile reagents to reckless practitioners.'");
        Response.EffectivePriceMultiplier += 0.20f; // Hazard risk surcharge
    }

    // 4. Clandestine Discretion Contraband Unlocking
    if (RadarData.ClandestineDiscretion >= 75.0f)
    {
        Response.bUnlocksContraband = true;
    }

    // 5. Spagyric Attunement Exotic Primes Unlocking
    if (RadarData.SpagyricAttunement >= 75.0f)
    {
        Response.bUnlocksSpagyricExotics = true;
    }

    Response.EffectivePriceMultiplier = FMath::Clamp(Response.EffectivePriceMultiplier, 0.60f, 1.50f);
    return Response;
}

TArray<FAdaptiveQuestRecommendation> UOpenWorldMerchantSubsystem::GenerateAdaptiveQuests(
    const FPsychometricRadarData& RadarData)
{
    TArray<FAdaptiveQuestRecommendation> Quests;

    // Spike: Empirical Rigor >= 75.0 -> Analytical Mastery
    if (RadarData.EmpiricalRigor >= 75.0f)
    {
        FAdaptiveQuestRecommendation Q;
        Q.QuestID = TEXT("QUEST_RIGOR_SPIKE");
        Q.QuestTitle = LOCTEXT("QuestRigorTitle", "Analytical Assay: The 99.9% Purity Standard");
        Q.QuestBriefing = LOCTEXT("QuestRigorBrief", "The Guild of Apothecaries requests a triple-recrystallized assay with zero detectable contamination.");
        Q.AssociatedTraitName = TEXT("EmpiricalRigor");
        Q.bIsDeficitRemediation = false;
        Q.RewardGoldFlorins = 400;
        Quests.Add(Q);
    }

    // Spike: Spagyric Attunement >= 75.0 -> Five Primes Conjunction
    if (RadarData.SpagyricAttunement >= 75.0f)
    {
        FAdaptiveQuestRecommendation Q;
        Q.QuestID = TEXT("QUEST_SPAGYRIC_SPIKE");
        Q.QuestTitle = LOCTEXT("QuestSpagyricTitle", "The Hermetic Pentad: Summon the Quintessence Titan");
        Q.QuestBriefing = LOCTEXT("QuestSpagyricBrief", "Harmonize all Five Alchemical Primes into a sealed Anima matrix to manifest the legendary Quintessence Titan.");
        Q.AssociatedTraitName = TEXT("SpagyricAttunement");
        Q.bIsDeficitRemediation = false;
        Q.RewardGoldFlorins = 800;
        Quests.Add(Q);
    }

    // Deficit: Safety Discipline <= 30.0 -> Remedial Safety Protocol
    if (RadarData.SafetyDiscipline <= 30.0f)
    {
        FAdaptiveQuestRecommendation Q;
        Q.QuestID = TEXT("QUEST_SAFETY_DEFICIT");
        Q.QuestTitle = LOCTEXT("QuestSafetyTitle", "Remedial Protocol: Hazardous Spillage Remediation");
        Q.QuestBriefing = LOCTEXT("QuestSafetyBrief", "Restore your standing with the Municipal Safety Council by containing an exothermic runoff using neutralizers without incident.");
        Q.AssociatedTraitName = TEXT("SafetyDiscipline");
        Q.bIsDeficitRemediation = true;
        Q.RewardGoldFlorins = 150;
        Quests.Add(Q);
    }

    // Deficit: Social Diplomacy <= 30.0 -> Guild Reconciliation
    if (RadarData.SocialDiplomacy <= 30.0f)
    {
        FAdaptiveQuestRecommendation Q;
        Q.QuestID = TEXT("QUEST_DIPLOMACY_DEFICIT");
        Q.QuestTitle = LOCTEXT("QuestDiplomacyTitle", "Trade Reconciliation: Delivering Academic Quotas");
        Q.QuestBriefing = LOCTEXT("QuestDiplomacyBrief", "Negotiate supply agreements with local artisans to restore commercial good will.");
        Q.AssociatedTraitName = TEXT("SocialDiplomacy");
        Q.bIsDeficitRemediation = true;
        Q.RewardGoldFlorins = 200;
        Quests.Add(Q);
    }

    return Quests;
}

void UOpenWorldMerchantSubsystem::RegisterMarketListing(const FMarketplaceTradeListing& Listing)
{
    MarketListings.Add(Listing);
}

bool UOpenWorldMerchantSubsystem::PurchaseMarketListing(
    const FString& ListingID,
    int32 PlayerGold,
    int32& OutRemainingGold,
    FString& OutPurchasedItemID)
{
    for (int32 i = 0; i < MarketListings.Num(); ++i)
    {
        if (MarketListings[i].ListingID == ListingID)
        {
            if (PlayerGold < MarketListings[i].PriceInGoldFlorins)
            {
                OutRemainingGold = PlayerGold;
                return false;
            }

            OutRemainingGold = PlayerGold - MarketListings[i].PriceInGoldFlorins;
            OutPurchasedItemID = MarketListings[i].ReagentOrApparatusID;
            MarketListings.RemoveAt(i);
            return true;
        }
    }

    OutRemainingGold = PlayerGold;
    return false;
}

#undef LOCTEXT_NAMESPACE
