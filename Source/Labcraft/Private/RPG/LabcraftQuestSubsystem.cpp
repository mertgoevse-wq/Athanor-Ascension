// Copyright Epic Games, Inc. All Rights Reserved.

#include "RPG/LabcraftQuestSubsystem.h"

ULabcraftQuestSubsystem::ULabcraftQuestSubsystem()
{
}

void ULabcraftQuestSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	// Pre-populate standard campaign synthesis objectives
	RegisterObjective(TEXT("QUEST_ASPIRIN_SYNTHESIS"), TEXT("Verify Aspirin Structure and Purity"), TEXT("Acetylsalicylic Acid"), 95.0f);
	RegisterObjective(TEXT("QUEST_PARACETAMOL_SYNTHESIS"), TEXT("Elucidate Acetaminophen Product"), TEXT("Paracetamol"), 95.0f);
	RegisterObjective(TEXT("QUEST_CAFFEINE_EXTRACTION"), TEXT("Purify Natural Alkaloid Extract"), TEXT("Caffeine"), 90.0f);
}

void ULabcraftQuestSubsystem::Deinitialize()
{
	RegisteredObjectives.Empty();
	Super::Deinitialize();
}

void ULabcraftQuestSubsystem::RegisterObjective(const FString& ObjectiveId, const FString& Title, const FString& TargetCompound, float MinimumPurity)
{
	if (ObjectiveId.IsEmpty())
	{
		return;
	}

	FAnalyticalQuestObjective Objective(ObjectiveId, Title, TargetCompound, MinimumPurity);
	RegisteredObjectives.Add(ObjectiveId, Objective);
}

bool ULabcraftQuestSubsystem::RecordAnalyticalVerification(const FString& ObjectiveId, const FString& CompoundName, float PurityScore, const FString& SerializedSpectralData)
{
	FAnalyticalQuestObjective* Objective = RegisteredObjectives.Find(ObjectiveId);
	if (!Objective)
	{
		// Auto-register on-the-fly if matching a known format
		FAnalyticalQuestObjective NewObjective(ObjectiveId, FString::Printf(TEXT("Analyze %s"), *CompoundName), CompoundName, 95.0f);
		Objective = &RegisteredObjectives.Add(ObjectiveId, NewObjective);
	}

	Objective->RecordedPurity = PurityScore;
	Objective->SerializedResult = SerializedSpectralData;

	const bool bNameMatches = Objective->TargetCompound.IsEmpty() || Objective->TargetCompound.Equals(CompoundName, ESearchCase::IgnoreCase);
	const bool bPurityMet = PurityScore >= Objective->MinimumPurity;

	if (bNameMatches && bPurityMet)
	{
		Objective->bIsCompleted = true;
		OnObjectiveCompleted.Broadcast(ObjectiveId, CompoundName, PurityScore);
		return true;
	}

	return false;
}

bool ULabcraftQuestSubsystem::IsObjectiveCompleted(const FString& ObjectiveId) const
{
	const FAnalyticalQuestObjective* Objective = RegisteredObjectives.Find(ObjectiveId);
	return Objective ? Objective->bIsCompleted : false;
}

bool ULabcraftQuestSubsystem::GetObjective(const FString& ObjectiveId, FAnalyticalQuestObjective& OutObjective) const
{
	const FAnalyticalQuestObjective* Objective = RegisteredObjectives.Find(ObjectiveId);
	if (Objective)
	{
		OutObjective = *Objective;
		return true;
	}
	return false;
}
