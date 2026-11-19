// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "SkillProgressionTypes.generated.h"

/**
 * All 14 distinct scientific and alchemical disciplines in Athanor Ascension: Labcraft.
 */
UENUM(BlueprintType)
enum class EDisciplineSkillTree : uint8
{
	OrganicChemistry              UMETA(DisplayName = "Organic Chemistry"),
	InorganicSynthesis            UMETA(DisplayName = "Inorganic Synthesis"),
	PhysicalThermodynamics        UMETA(DisplayName = "Physical Thermodynamics"),
	AnalyticalSpectrometry        UMETA(DisplayName = "Analytical Spectrometry"),
	Biochemistry                  UMETA(DisplayName = "Biochemistry & Enzymology"),
	Radiochemistry                UMETA(DisplayName = "Radiochemistry & Nuclear"),
	Astrochemistry                UMETA(DisplayName = "Astrochemistry & High-Vacuum"),
	HighPressurePyrotechnics      UMETA(DisplayName = "High-Pressure & Pyrotechnics"),
	Microfluidics                 UMETA(DisplayName = "Microfluidics & Lab-on-a-Chip"),
	MaterialsScience              UMETA(DisplayName = "Materials Science & Nanotechnology"),
	ChemicalEngineering           UMETA(DisplayName = "Chemical Engineering & Process"),
	ComputationalCheminformatics  UMETA(DisplayName = "Computational Cheminformatics"),
	ArcheologicalAlchemy          UMETA(DisplayName = "Archeological Alchemy & Heritage"),
	SpagyricAlchemical            UMETA(DisplayName = "Spagyric & Hermetic Alchemy"),
	MAX                           UMETA(Hidden)
};

/**
 * 5 Monotonic Mastery Tiers representing institutional expertise.
 */
UENUM(BlueprintType)
enum class EDisciplineMasteryTier : uint8
{
	None        = 0 UMETA(Hidden),
	Novice      = 1 UMETA(DisplayName = "Tier 1: Novice"),
	Adept       = 2 UMETA(DisplayName = "Tier 2: Adept"),
	Expert      = 3 UMETA(DisplayName = "Tier 3: Expert"),
	Master      = 4 UMETA(DisplayName = "Tier 4: Master"),
	Grandmaster = 5 UMETA(DisplayName = "Tier 5: Grandmaster")
};

/**
 * Exponential threshold definitions and requirements for each mastery tier.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FDisciplineTierThresholds
{
	GENERATED_BODY()

	static constexpr double Tier1NoviceXP      = 1000.0;
	static constexpr double Tier2AdeptXP       = 5000.0;
	static constexpr double Tier3ExpertXP      = 25000.0;
	static constexpr double Tier4MasterXP      = 100000.0;
	static constexpr double Tier5GrandmasterXP = 500000.0;

	static double GetXPThresholdForTier(EDisciplineMasteryTier Tier)
	{
		switch (Tier)
		{
		case EDisciplineMasteryTier::Novice:      return Tier1NoviceXP;
		case EDisciplineMasteryTier::Adept:       return Tier2AdeptXP;
		case EDisciplineMasteryTier::Expert:      return Tier3ExpertXP;
		case EDisciplineMasteryTier::Master:      return Tier4MasterXP;
		case EDisciplineMasteryTier::Grandmaster: return Tier5GrandmasterXP;
		default:                                  return 0.0;
		}
	}
};

/**
 * Metadata record for a specific discipline and tier.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FDisciplineTierMetadata
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Progression|Tier")
	EDisciplineSkillTree Discipline = EDisciplineSkillTree::OrganicChemistry;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Progression|Tier")
	EDisciplineMasteryTier Tier = EDisciplineMasteryTier::Novice;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Progression|Tier")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Progression|Tier")
	FGameplayTag RequiredCredentialTag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Progression|Tier")
	int32 GrantedPerkPoints = 1;
};

/**
 * State record tracking progress in an individual discipline skill tree.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FDisciplineProgressRecord
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Progression")
	EDisciplineSkillTree Discipline = EDisciplineSkillTree::OrganicChemistry;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Progression")
	EDisciplineMasteryTier ActiveTier = EDisciplineMasteryTier::Novice;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Progression")
	double BankedXP = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Progression")
	double UnbankedXP = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Progression")
	int32 AvailablePerkPoints = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Progression")
	int32 TotalPerkPointsEarned = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Progression")
	TArray<FGameplayTag> UnlockedPerkTags;

	double GetTotalXP() const
	{
		return BankedXP + UnbankedXP;
	}

	bool HasPerk(const FGameplayTag& Tag) const
	{
		return UnlockedPerkTags.Contains(Tag);
	}
};
