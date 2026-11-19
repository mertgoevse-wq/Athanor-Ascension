// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#include "RPG/BountyBoardActor.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"

ABountyBoardActor::ABountyBoardActor()
{
    PrimaryActorTick.bCanEverTick = false;

    RootSceneComponent = CreateDefaultSubobject<USceneComponent>(TEXT("RootSceneComponent"));
    RootComponent = RootSceneComponent;

    BoardMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BoardMesh"));
    BoardMesh->SetupAttachment(RootComponent);

    InteractionTrigger = CreateDefaultSubobject<UBoxComponent>(TEXT("InteractionTrigger"));
    InteractionTrigger->SetupAttachment(RootComponent);
    InteractionTrigger->SetBoxExtent(FVector(120.0f, 120.0f, 150.0f));

    BoardTitle = FText::FromString(TEXT("Municipal Commission Board"));
    MaxActiveQuests = 5;
    InteractionPrompt = FText::FromString(TEXT("Examine Reagent Commissions"));
}

UOpenWorldMerchantSubsystem* ABountyBoardActor::ResolveMerchantSubsystem(UOpenWorldMerchantSubsystem* InSubsystem) const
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

ULabcraftQuestSubsystem* ABountyBoardActor::ResolveQuestSubsystem(ULabcraftQuestSubsystem* InSubsystem) const
{
    if (InSubsystem)
    {
        return InSubsystem;
    }

    UGameInstance* GameInstance = UGameplayStatics::GetGameInstance(this);
    if (GameInstance)
    {
        return GameInstance->GetSubsystem<ULabcraftQuestSubsystem>();
    }

    return nullptr;
}

TArray<FAdaptiveQuestRecommendation> ABountyBoardActor::QueryAvailableBounties(
    const FPsychometricRadarData& PlayerRadar,
    UOpenWorldMerchantSubsystem* InMerchantSub)
{
    UOpenWorldMerchantSubsystem* MerchantSub = ResolveMerchantSubsystem(InMerchantSub);
    if (!MerchantSub)
    {
        return TArray<FAdaptiveQuestRecommendation>();
    }

    return MerchantSub->GenerateAdaptiveQuests(PlayerRadar);
}

bool ABountyBoardActor::AcceptBounty(
    const FAdaptiveQuestRecommendation& Bounty,
    ULabcraftQuestSubsystem* InQuestSub)
{
    ULabcraftQuestSubsystem* QuestSub = ResolveQuestSubsystem(InQuestSub);
    if (!QuestSub)
    {
        return false;
    }

    // Enforce 5 active quest limit
    int32 ActiveCount = 0;
    const TMap<FString, FAnalyticalQuestObjective>& AllObjectives = QuestSub->GetAllObjectives();
    for (const auto& Pair : AllObjectives)
    {
        if (!Pair.Value.bIsCompleted)
        {
            ActiveCount++;
        }
    }

    if (ActiveCount >= MaxActiveQuests)
    {
        return false;
    }

    // Register objective in canonical quest subsystem
    const FString TitleStr = Bounty.QuestTitle.ToString();
    const FString TargetCompound = Bounty.AssociatedTraitName.IsEmpty() ? TEXT("REAGENT_GENERAL") : Bounty.AssociatedTraitName;

    QuestSub->RegisterObjective(Bounty.QuestID, TitleStr, TargetCompound, 95.0f);
    return true;
}

bool ABountyBoardActor::SubmitBountyVerification(
    const FString& QuestID,
    const FString& CompoundName,
    float PurityScore,
    const FString& SpectralData,
    ULabcraftQuestSubsystem* InQuestSub)
{
    ULabcraftQuestSubsystem* QuestSub = ResolveQuestSubsystem(InQuestSub);
    if (!QuestSub)
    {
        return false;
    }

    return QuestSub->RecordAnalyticalVerification(QuestID, CompoundName, PurityScore, SpectralData);
}

int32 ABountyBoardActor::GetActiveBountyCount(ULabcraftQuestSubsystem* InQuestSub) const
{
    ULabcraftQuestSubsystem* QuestSub = ResolveQuestSubsystem(InQuestSub);
    if (!QuestSub)
    {
        return 0;
    }

    int32 ActiveCount = 0;
    for (const auto& Pair : QuestSub->GetAllObjectives())
    {
        if (!Pair.Value.bIsCompleted)
        {
            ActiveCount++;
        }
    }

    return ActiveCount;
}

bool ABountyBoardActor::IsBountyCompleted(const FString& QuestID, ULabcraftQuestSubsystem* InQuestSub) const
{
    ULabcraftQuestSubsystem* QuestSub = ResolveQuestSubsystem(InQuestSub);
    if (!QuestSub)
    {
        return false;
    }

    return QuestSub->IsObjectiveCompleted(QuestID);
}
