// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#include "Character/MerchantStallActor.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"

AMerchantStallActor::AMerchantStallActor()
{
    PrimaryActorTick.bCanEverTick = false;

    RootSceneComponent = CreateDefaultSubobject<USceneComponent>(TEXT("RootSceneComponent"));
    RootComponent = RootSceneComponent;

    StallMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("StallMesh"));
    StallMesh->SetupAttachment(RootComponent);

    InteractionTrigger = CreateDefaultSubobject<UBoxComponent>(TEXT("InteractionTrigger"));
    InteractionTrigger->SetupAttachment(RootComponent);
    InteractionTrigger->SetBoxExtent(FVector(150.0f, 150.0f, 120.0f));

    MerchantFaction = TEXT("Academic");
    MerchantName = FText::FromString(TEXT("Master Apothecary"));
    InteractionPrompt = FText::FromString(TEXT("Barter Reagents"));
}

UOpenWorldMerchantSubsystem* AMerchantStallActor::ResolveMerchantSubsystem(UOpenWorldMerchantSubsystem* InSubsystem) const
{
    if (InSubsystem)
    {
        return InSubsystem;
    }

    UGameInstance* GameInstance = UGameplayStatics::GetGameInstance(this);
    if (GameInstance)
    {
        return GameInstance->GetSubsystem<UOpenWorldMerchantSubsystem>();
    }

    return nullptr;
}

FMerchantDialogueResponse AMerchantStallActor::InteractWithMerchant(
    const FPsychometricRadarData& PlayerRadar,
    UOpenWorldMerchantSubsystem* InSubsystem)
{
    UOpenWorldMerchantSubsystem* MerchantSub = ResolveMerchantSubsystem(InSubsystem);
    if (!MerchantSub)
    {
        FMerchantDialogueResponse DefaultResp;
        DefaultResp.GreetingText = FText::FromString(TEXT("The merchant is unavailable."));
        return DefaultResp;
    }

    return MerchantSub->EvaluateMerchantInteraction(PlayerRadar, MerchantFaction);
}

bool AMerchantStallActor::ExecutePurchase(
    const FString& ListingID,
    int32 PlayerGold,
    int32& OutRemainingGold,
    FString& OutPurchasedItemID,
    UOpenWorldMerchantSubsystem* InSubsystem)
{
    UOpenWorldMerchantSubsystem* MerchantSub = ResolveMerchantSubsystem(InSubsystem);
    if (!MerchantSub)
    {
        return false;
    }

    return MerchantSub->PurchaseMarketListing(ListingID, PlayerGold, OutRemainingGold, OutPurchasedItemID);
}

TArray<FMarketplaceTradeListing> AMerchantStallActor::GetAvailableListings(UOpenWorldMerchantSubsystem* InSubsystem) const
{
    UOpenWorldMerchantSubsystem* MerchantSub = ResolveMerchantSubsystem(InSubsystem);
    if (!MerchantSub)
    {
        return TArray<FMarketplaceTradeListing>();
    }

    return MerchantSub->GetTradeListings();
}
