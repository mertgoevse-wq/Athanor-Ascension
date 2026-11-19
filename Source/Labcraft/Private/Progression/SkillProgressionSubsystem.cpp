// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#include "Progression/SkillProgressionSubsystem.h"
#include "GameplayTagsManager.h"

USkillProgressionSubsystem::USkillProgressionSubsystem()
{
}

void USkillProgressionSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	InitializeProgression();
}

void USkillProgressionSubsystem::Deinitialize()
{
	DisciplineRecords.Empty();
	Super::Deinitialize();
}

void USkillProgressionSubsystem::InitializeProgression()
{
	DisciplineRecords.Empty();

	const uint8 TotalDisciplines = static_cast<uint8>(EDisciplineSkillTree::MAX);
	for (uint8 Idx = 0; Idx < TotalDisciplines; ++Idx)
	{
		const EDisciplineSkillTree Discipline = static_cast<EDisciplineSkillTree>(Idx);

		FDisciplineProgressRecord Record;
		Record.Discipline = Discipline;
		Record.ActiveTier = EDisciplineMasteryTier::Novice;
		Record.BankedXP = 0.0;
		Record.UnbankedXP = 0.0;
		Record.AvailablePerkPoints = 1;
		Record.TotalPerkPointsEarned = 1;

		DisciplineRecords.Add(Discipline, Record);
	}
}

bool USkillProgressionSubsystem::GetDisciplineRecord(EDisciplineSkillTree Discipline, FDisciplineProgressRecord& OutRecord) const
{
	if (const FDisciplineProgressRecord* Found = DisciplineRecords.Find(Discipline))
	{
		OutRecord = *Found;
		return true;
	}
	return false;
}

const FDisciplineProgressRecord* USkillProgressionSubsystem::FindDisciplineRecord(EDisciplineSkillTree Discipline) const
{
	return DisciplineRecords.Find(Discipline);
}

bool USkillProgressionSubsystem::CanAdvanceTier(EDisciplineSkillTree Discipline, EDisciplineMasteryTier TargetTier, const FGameplayTagContainer& PlayerCredentials) const
{
	const FDisciplineProgressRecord* Record = DisciplineRecords.Find(Discipline);
	if (!Record)
	{
		return false;
	}

	if (Record->ActiveTier == EDisciplineMasteryTier::Grandmaster)
	{
		return false; // Already at peak mastery
	}

	const uint8 CurrentTierNum = static_cast<uint8>(Record->ActiveTier);
	const uint8 TargetTierNum = static_cast<uint8>(TargetTier);

	// Monotonic requirement: Must advance strictly to the immediate next tier
	if (TargetTierNum != CurrentTierNum + 1)
	{
		return false;
	}

	// Verify required Banked XP threshold
	const double RequiredXP = FDisciplineTierThresholds::GetXPThresholdForTier(TargetTier);
	if (Record->BankedXP < RequiredXP)
	{
		return false;
	}

	// Verify institutional credential tag requirement if one is defined for this tier
	const FGameplayTag RequiredTag = GetRequiredCredentialTag(Discipline, TargetTier);
	if (RequiredTag.IsValid() && !PlayerCredentials.HasTag(RequiredTag))
	{
		return false;
	}

	return true;
}

bool USkillProgressionSubsystem::AdvanceTier(EDisciplineSkillTree Discipline, const FGameplayTagContainer& PlayerCredentials)
{
	FDisciplineProgressRecord* Record = DisciplineRecords.Find(Discipline);
	if (!Record)
	{
		return false;
	}

	const uint8 NextTierNum = static_cast<uint8>(Record->ActiveTier) + 1;
	const EDisciplineMasteryTier NextTier = static_cast<EDisciplineMasteryTier>(NextTierNum);

	if (!CanAdvanceTier(Discipline, NextTier, PlayerCredentials))
	{
		return false;
	}

	Record->ActiveTier = NextTier;
	Record->AvailablePerkPoints += 1;
	Record->TotalPerkPointsEarned += 1;

	OnDisciplineTierAdvanced.Broadcast(Discipline, NextTier, 1);
	return true;
}

void USkillProgressionSubsystem::AwardUnbankedXP(EDisciplineSkillTree Discipline, double Amount)
{
	if (!FMath::IsFinite(Amount) || Amount <= 0.0)
	{
		return;
	}

	FDisciplineProgressRecord* Record = DisciplineRecords.Find(Discipline);
	if (!Record)
	{
		return;
	}

	Record->UnbankedXP += Amount;
	OnDisciplineXPChanged.Broadcast(Discipline, Record->BankedXP, Record->UnbankedXP);
}

double USkillProgressionSubsystem::BankAllUnbankedXP(const FGameplayTagContainer& FacilityHazardTags)
{
	// Reject banking if catastrophic hazards exist in the facility
	static const FGameplayTag FireTag = FGameplayTag::RequestGameplayTag(FName("Hazard.Fire"), false);
	static const FGameplayTag CorrosiveTag = FGameplayTag::RequestGameplayTag(FName("Hazard.Corrosive"), false);
	static const FGameplayTag ToxicTag = FGameplayTag::RequestGameplayTag(FName("Hazard.ToxicVapor"), false);

	if ((FireTag.IsValid() && FacilityHazardTags.HasTag(FireTag)) ||
		(CorrosiveTag.IsValid() && FacilityHazardTags.HasTag(CorrosiveTag)) ||
		(ToxicTag.IsValid() && FacilityHazardTags.HasTag(ToxicTag)))
	{
		return 0.0;
	}

	double TotalTransmutedXP = 0.0;

	for (auto& Pair : DisciplineRecords)
	{
		FDisciplineProgressRecord& Record = Pair.Value;
		if (Record.UnbankedXP > 0.0)
		{
			Record.BankedXP += Record.UnbankedXP;
			TotalTransmutedXP += Record.UnbankedXP;
			Record.UnbankedXP = 0.0;

			OnDisciplineXPChanged.Broadcast(Pair.Key, Record.BankedXP, Record.UnbankedXP);
		}
	}

	return TotalTransmutedXP;
}

void USkillProgressionSubsystem::ApplyIncapacitationPenalty(double PenaltyFraction)
{
	const double ClampedFraction = FMath::Clamp(PenaltyFraction, 0.0, 1.0);

	for (auto& Pair : DisciplineRecords)
	{
		FDisciplineProgressRecord& Record = Pair.Value;
		if (Record.UnbankedXP > 0.0)
		{
			const double Loss = Record.UnbankedXP * ClampedFraction;
			Record.UnbankedXP = FMath::Max(0.0, Record.UnbankedXP - Loss);

			OnDisciplineXPChanged.Broadcast(Pair.Key, Record.BankedXP, Record.UnbankedXP);
		}
	}
}

bool USkillProgressionSubsystem::UnlockPerk(EDisciplineSkillTree Discipline, const FGameplayTag& PerkTag)
{
	if (!PerkTag.IsValid())
	{
		return false;
	}

	FDisciplineProgressRecord* Record = DisciplineRecords.Find(Discipline);
	if (!Record)
	{
		return false;
	}

	if (Record->AvailablePerkPoints <= 0 || Record->UnlockedPerkTags.Contains(PerkTag))
	{
		return false;
	}

	Record->AvailablePerkPoints -= 1;
	Record->UnlockedPerkTags.Add(PerkTag);
	return true;
}

bool USkillProgressionSubsystem::HasUnlockedPerk(EDisciplineSkillTree Discipline, const FGameplayTag& PerkTag) const
{
	const FDisciplineProgressRecord* Record = DisciplineRecords.Find(Discipline);
	if (!Record)
	{
		return false;
	}
	return Record->UnlockedPerkTags.Contains(PerkTag);
}

bool USkillProgressionSubsystem::RespecDiscipline(EDisciplineSkillTree Discipline)
{
	FDisciplineProgressRecord* Record = DisciplineRecords.Find(Discipline);
	if (!Record)
	{
		return false;
	}

	Record->UnlockedPerkTags.Empty();
	const int32 Refunded = Record->TotalPerkPointsEarned;
	Record->AvailablePerkPoints = Record->TotalPerkPointsEarned;

	OnDisciplineRespec.Broadcast(Discipline, Refunded);
	return true;
}

int32 USkillProgressionSubsystem::GetAvailablePerkPoints(EDisciplineSkillTree Discipline) const
{
	const FDisciplineProgressRecord* Record = DisciplineRecords.Find(Discipline);
	return Record ? Record->AvailablePerkPoints : 0;
}

FGameplayTag USkillProgressionSubsystem::GetRequiredCredentialTag(EDisciplineSkillTree Discipline, EDisciplineMasteryTier Tier) const
{
	// Resolve credential tag name dynamically: Credential.<Discipline>.<Tier>
	const UEnum* DisciplineEnum = StaticEnum<EDisciplineSkillTree>();
	const UEnum* TierEnum = StaticEnum<EDisciplineMasteryTier>();

	if (!DisciplineEnum || !TierEnum)
	{
		return FGameplayTag();
	}

	const FString DisciplineStr = DisciplineEnum->GetNameStringByValue(static_cast<int64>(Discipline));
	const FString TierStr = TierEnum->GetNameStringByValue(static_cast<int64>(Tier));

	const FName TagName = FName(*FString::Printf(TEXT("Credential.%s.%s"), *DisciplineStr, *TierStr));
	return FGameplayTag::RequestGameplayTag(TagName, false);
}
