// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Character/OpenWorldProgressionTypes.h"
#include "Character/PsychometricRadarComponent.h"
#include "Character/OpenWorldMerchantSubsystem.h"
#include "MerchantStallActor.generated.h"

class UBoxComponent;
class UStaticMeshComponent;

/**
 * AMerchantStallActor
 * Physical in-world merchant stall placed in streaming open-world districts.
 * Evaluates player 8-axis psychometric radar profile against its guild faction.
 */
UCLASS()
class LABCRAFT_API AMerchantStallActor : public AActor
{
    GENERATED_BODY()

public:
    AMerchantStallActor();

    /**
     * Interacts with the merchant, evaluating dialogue and attitude from player's psychometric radar.
     */
    UFUNCTION(BlueprintCallable, Category = "Labcraft|Merchant")
    FMerchantDialogueResponse InteractWithMerchant(
        const FPsychometricRadarData& PlayerRadar,
        UOpenWorldMerchantSubsystem* InSubsystem = nullptr);

    /**
     * Executes a purchase transaction against the merchant market catalog.
     */
    UFUNCTION(BlueprintCallable, Category = "Labcraft|Merchant")
    bool ExecutePurchase(
        const FString& ListingID,
        int32 PlayerGold,
        int32& OutRemainingGold,
        FString& OutPurchasedItemID,
        UOpenWorldMerchantSubsystem* InSubsystem = nullptr);

    /**
     * Queries available trade listings from the merchant subsystem.
     */
    UFUNCTION(BlueprintPure, Category = "Labcraft|Merchant")
    TArray<FMarketplaceTradeListing> GetAvailableListings(UOpenWorldMerchantSubsystem* InSubsystem = nullptr) const;

    /**
     * Resolves active merchant subsystem.
     */
    UOpenWorldMerchantSubsystem* ResolveMerchantSubsystem(UOpenWorldMerchantSubsystem* InSubsystem = nullptr) const;

public:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<USceneComponent> RootSceneComponent;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<UStaticMeshComponent> StallMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<UBoxComponent> InteractionTrigger;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Merchant|Config")
    FString MerchantFaction;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Merchant|Config")
    FText MerchantName;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Merchant|UI")
    FText InteractionPrompt;
};
