// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Character/PsychometricRadarComponent.h"
#include "Character/OpenWorldMerchantSubsystem.h"
#include "RPG/LabcraftQuestSubsystem.h"
#include "BountyBoardActor.generated.h"

class UBoxComponent;
class UStaticMeshComponent;

/**
 * ABountyBoardActor
 * Physical municipal notice board placed in open-world city hubs.
 * Fetches dynamic adaptive bounty recommendations and registers objectives with ULabcraftQuestSubsystem.
 */
UCLASS()
class LABCRAFT_API ABountyBoardActor : public AActor
{
    GENERATED_BODY()

public:
    ABountyBoardActor();

    /**
     * Fetches dynamic bounty recommendations tailored to the player's psychometric radar profile.
     */
    UFUNCTION(BlueprintCallable, Category = "Labcraft|Bounty")
    TArray<FAdaptiveQuestRecommendation> QueryAvailableBounties(
        const FPsychometricRadarData& PlayerRadar,
        UOpenWorldMerchantSubsystem* InMerchantSub = nullptr);

    /**
     * Accepts a bounty from the board and registers it into the canonical quest subsystem.
     * Enforces the 5 active quest concurrency limit.
     */
    UFUNCTION(BlueprintCallable, Category = "Labcraft|Bounty")
    bool AcceptBounty(
        const FAdaptiveQuestRecommendation& Bounty,
        ULabcraftQuestSubsystem* InQuestSub = nullptr);

    /**
     * Submits analytical verification for an active bounty.
     */
    UFUNCTION(BlueprintCallable, Category = "Labcraft|Bounty")
    bool SubmitBountyVerification(
        const FString& QuestID,
        const FString& CompoundName,
        float PurityScore,
        const FString& SpectralData,
        ULabcraftQuestSubsystem* InQuestSub = nullptr);

    /**
     * Returns the number of currently active quest objectives.
     */
    UFUNCTION(BlueprintPure, Category = "Labcraft|Bounty")
    int32 GetActiveBountyCount(ULabcraftQuestSubsystem* InQuestSub = nullptr) const;

    /**
     * Checks if a specific bounty objective is completed.
     */
    UFUNCTION(BlueprintPure, Category = "Labcraft|Bounty")
    bool IsBountyCompleted(const FString& QuestID, ULabcraftQuestSubsystem* InQuestSub = nullptr) const;

    /**
     * Resolves subsystems.
     */
    UOpenWorldMerchantSubsystem* ResolveMerchantSubsystem(UOpenWorldMerchantSubsystem* InSubsystem = nullptr) const;
    ULabcraftQuestSubsystem* ResolveQuestSubsystem(ULabcraftQuestSubsystem* InSubsystem = nullptr) const;

public:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<USceneComponent> RootSceneComponent;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<UStaticMeshComponent> BoardMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<UBoxComponent> InteractionTrigger;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bounty|Config")
    FText BoardTitle;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bounty|Config")
    int32 MaxActiveQuests = 5;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bounty|UI")
    FText InteractionPrompt;
};
