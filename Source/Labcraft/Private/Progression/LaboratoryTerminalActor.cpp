// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#include "Progression/LaboratoryTerminalActor.h"

ALaboratoryTerminalActor::ALaboratoryTerminalActor()
{
	PrimaryActorTick.bCanEverTick = false;

	RootSceneComponent = CreateDefaultSubobject<USceneComponent>(TEXT("RootSceneComponent"));
	RootComponent = RootSceneComponent;
}

bool ALaboratoryTerminalActor::CanPerformBanking() const
{
	if (!bIsOperational)
	{
		return false;
	}

	static const FGameplayTag FireTag = FGameplayTag::RequestGameplayTag(FName("Hazard.Fire"), false);
	static const FGameplayTag CorrosiveTag = FGameplayTag::RequestGameplayTag(FName("Hazard.Corrosive"), false);
	static const FGameplayTag ToxicTag = FGameplayTag::RequestGameplayTag(FName("Hazard.ToxicVapor"), false);

	if ((FireTag.IsValid() && ActiveRoomHazards.HasTag(FireTag)) ||
		(CorrosiveTag.IsValid() && ActiveRoomHazards.HasTag(CorrosiveTag)) ||
		(ToxicTag.IsValid() && ActiveRoomHazards.HasTag(ToxicTag)))
	{
		return false;
	}

	return true;
}

bool ALaboratoryTerminalActor::InteractBankXP(USkillProgressionSubsystem* ProgressionSubsystem, double& OutBankedXP)
{
	OutBankedXP = 0.0;

	if (!ProgressionSubsystem)
	{
		return false;
	}

	if (!CanPerformBanking())
	{
		OnTerminalBankingBlockedByHazard.Broadcast(TerminalID, ActiveRoomHazards);
		return false;
	}

	OutBankedXP = ProgressionSubsystem->BankAllUnbankedXP(ActiveRoomHazards);
	OnTerminalBankingCompleted.Broadcast(TerminalID, OutBankedXP);
	return true;
}

bool ALaboratoryTerminalActor::InteractRespec(USkillProgressionSubsystem* ProgressionSubsystem, EDisciplineSkillTree Discipline)
{
	if (!ProgressionSubsystem || !bIsOperational)
	{
		return false;
	}

	return ProgressionSubsystem->RespecDiscipline(Discipline);
}

void ALaboratoryTerminalActor::SetRoomHazardActive(const FGameplayTag& HazardTag, bool bActive)
{
	if (!HazardTag.IsValid())
	{
		return;
	}

	if (bActive)
	{
		ActiveRoomHazards.AddTag(HazardTag);
	}
	else
	{
		ActiveRoomHazards.RemoveTag(HazardTag);
	}
}
