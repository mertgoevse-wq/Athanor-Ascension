// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "GameplayTagContainer.h"
#include "Progression/SkillProgressionTypes.h"
#include "SkillProgressionSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnDisciplineTierAdvanced, EDisciplineSkillTree, Discipline, EDisciplineMasteryTier, NewTier, int32, GrantedPerkPoints);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnDisciplineXPChanged, EDisciplineSkillTree, Discipline, double, NewBankedXP, double, NewUnbankedXP);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnDisciplineRespec, EDisciplineSkillTree, Discipline, int32, RefundedPerkPoints);

/**
 * GameInstance subsystem managing progression, mastery tiers, and credential hierarchies across all 14 disciplines.
 */
UCLASS()
class LABCRAFT_API USkillProgressionSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	USkillProgressionSubsystem();

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Resets and initializes all 14 disciplines to Tier 1 (Novice) with 0.0 XP */
	UFUNCTION(BlueprintCallable, Category = "Progression|Core")
	void InitializeProgression();

	/** Retrieves the progress record for a specific discipline */
	UFUNCTION(BlueprintPure, Category = "Progression|Query")
	bool GetDisciplineRecord(EDisciplineSkillTree Discipline, FDisciplineProgressRecord& OutRecord) const;

	/** Returns pointer to internal record (C++ only) */
	const FDisciplineProgressRecord* FindDisciplineRecord(EDisciplineSkillTree Discipline) const;

	/** Evaluates whether a discipline can advance to the target tier */
	UFUNCTION(BlueprintPure, Category = "Progression|Validation")
	bool CanAdvanceTier(EDisciplineSkillTree Discipline, EDisciplineMasteryTier TargetTier, const FGameplayTagContainer& PlayerCredentials) const;

	/** Advances a discipline to its next sequential tier if requirements are met */
	UFUNCTION(BlueprintCallable, Category = "Progression|Action")
	bool AdvanceTier(EDisciplineSkillTree Discipline, const FGameplayTagContainer& PlayerCredentials);

	/** Awards newly earned experimental XP to the unbanked buffer */
	UFUNCTION(BlueprintCallable, Category = "Progression|XP")
	void AwardUnbankedXP(EDisciplineSkillTree Discipline, double Amount);

	/** Transmutes 100% of unbanked XP into banked XP across all disciplines if no critical facility hazards exist */
	UFUNCTION(BlueprintCallable, Category = "Progression|XP")
	double BankAllUnbankedXP(const FGameplayTagContainer& FacilityHazardTags);

	/** Applies emergency clinic triage penalty (default 10% deduction from unbanked XP) */
	UFUNCTION(BlueprintCallable, Category = "Progression|XP")
	void ApplyIncapacitationPenalty(double PenaltyFraction = 0.10);

	/** Unlocks a specific perk tag within a discipline, consuming 1 perk point */
	UFUNCTION(BlueprintCallable, Category = "Progression|Perks")
	bool UnlockPerk(EDisciplineSkillTree Discipline, const FGameplayTag& PerkTag);

	/** Queries whether a specific perk has been unlocked */
	UFUNCTION(BlueprintPure, Category = "Progression|Perks")
	bool HasUnlockedPerk(EDisciplineSkillTree Discipline, const FGameplayTag& PerkTag) const;

	/** Resets all allocated perks in a discipline, refunding 100% of perk points */
	UFUNCTION(BlueprintCallable, Category = "Progression|Perks")
	bool RespecDiscipline(EDisciplineSkillTree Discipline);

	/** Returns available unspent perk points for a discipline */
	UFUNCTION(BlueprintPure, Category = "Progression|Perks")
	int32 GetAvailablePerkPoints(EDisciplineSkillTree Discipline) const;

	/** Event broadcast when a discipline advances tier */
	UPROPERTY(BlueprintAssignable, Category = "Progression|Events")
	FOnDisciplineTierAdvanced OnDisciplineTierAdvanced;

	/** Event broadcast when banked or unbanked XP changes */
	UPROPERTY(BlueprintAssignable, Category = "Progression|Events")
	FOnDisciplineXPChanged OnDisciplineXPChanged;

	/** Event broadcast when a discipline is respecified */
	UPROPERTY(BlueprintAssignable, Category = "Progression|Events")
	FOnDisciplineRespec OnDisciplineRespec;

private:
	/** Internal storage for the 14 disciplines */
	UPROPERTY()
	TMap<EDisciplineSkillTree, FDisciplineProgressRecord> DisciplineRecords;

	/** Helper to resolve required credential tag for a given discipline and tier */
	FGameplayTag GetRequiredCredentialTag(EDisciplineSkillTree Discipline, EDisciplineMasteryTier Tier) const;
};
