// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "AttributeSet.h"
#include "LabcraftCharacterAttributes.generated.h"

/**
 * Camera perspective mode for the player character.
 */
UENUM(BlueprintType)
enum class EPlayerViewPerspective : uint8
{
	FirstPersonImmersion UMETA(DisplayName = "First-Person Precision Lab Mode"),
	ThirdPersonRPG UMETA(DisplayName = "Third-Person RPG Field Exploration")
};

/**
 * Equipment and laboratory kit tiers unlocking progressively higher precision tools.
 */
UENUM(BlueprintType)
enum class EEquipmentTier : uint8
{
	Tier1_ApprenticeKit UMETA(DisplayName = "Tier 1: Apprentice Soda-Lime Glass & Spirit Lamp (10 Slots)"),
	Tier2_JourneymanFieldKit UMETA(DisplayName = "Tier 2: Borosilicate 24/40 Joint Kit & Heating Mantle (20 Slots)"),
	Tier3_MasterSchlenkKit UMETA(DisplayName = "Tier 3: Inert Gas Schlenk Line & High-Vacuum Rig (28 Slots)"),
	Tier4_AlchemicalArchitect UMETA(DisplayName = "Tier 4: Automated Preparative HPLC & Beamline Module (40 Slots)")
};

/**
 * Elemental alchemical creature manifestations summoned through mastery quests.
 */
UENUM(BlueprintType)
enum class EAlchemicalManifestation : uint8
{
	None,
	PyrosolPhoenix UMETA(DisplayName = "Pyrosol Phoenix (Exothermic Catalytic Synthesis)"),
	VitriolicDrake UMETA(DisplayName = "Vitriolic Drake (Heavy Acid & Mineral Calcination)"),
	ChrysopeiaChimera UMETA(DisplayName = "Chrysopeia Chimera (Noble Metal Transmutation)")
};

/**
 * RPG character attributes, skill levels, reputation, and inventory capacities.
 * Derives from UAttributeSet for Gameplay Ability System (GAS) integration per ADR-0003.
 */
UCLASS()
class LABCRAFT_API ULabcraftCharacterAttributes : public UAttributeSet
{
	GENERATED_BODY()

public:
	ULabcraftCharacterAttributes();

	virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;
	virtual void PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data) override;

	// View perspective
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RPG|Perspective")
	EPlayerViewPerspective ViewPerspective;

	// Health and Vitality
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RPG|Vitals", meta = (AllowPrivateAccess = "true"))
	float CurrentHealth;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RPG|Vitals", meta = (AllowPrivateAccess = "true"))
	float MaxHealth;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RPG|Vitals", meta = (AllowPrivateAccess = "true"))
	float CurrentStamina;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RPG|Vitals", meta = (AllowPrivateAccess = "true"))
	float MaxStamina;

	// Core Skill Levels (Level 1 - 99, Rune-style progression)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RPG|Skills", meta = (AllowPrivateAccess = "true"))
	int32 FingerFitnessDexterity;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RPG|Skills", meta = (AllowPrivateAccess = "true"))
	float FingerFitnessXP;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RPG|Skills", meta = (AllowPrivateAccess = "true"))
	int32 ChemicalIntuition;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RPG|Skills", meta = (AllowPrivateAccess = "true"))
	float ChemicalIntuitionXP;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RPG|Skills", meta = (AllowPrivateAccess = "true"))
	int32 ReagentPilferingTheft;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RPG|Skills", meta = (AllowPrivateAccess = "true"))
	float ReagentPilferingXP;

	// Honor and Scientific Reputation (-100 to +100)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RPG|Reputation", meta = (AllowPrivateAccess = "true"))
	float ScientificHonor;

	// Suspicion index in populated areas (0 to 100)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RPG|Reputation", meta = (AllowPrivateAccess = "true"))
	float LocalSuspicion;

	// Equipment and Inventory Tier
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RPG|Inventory", meta = (AllowPrivateAccess = "true"))
	EEquipmentTier EquipmentTier;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RPG|Inventory", meta = (AllowPrivateAccess = "true"))
	int32 InventorySlotCapacity;

	// Active Alchemical Manifestation
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RPG|Manifestations", meta = (AllowPrivateAccess = "true"))
	EAlchemicalManifestation ActiveManifestation;

	// GAS Attribute Accessors
	ATTRIBUTE_ACCESSORS(ULabcraftCharacterAttributes, CurrentHealth)
	ATTRIBUTE_ACCESSORS(ULabcraftCharacterAttributes, MaxHealth)
	ATTRIBUTE_ACCESSORS(ULabcraftCharacterAttributes, CurrentStamina)
	ATTRIBUTE_ACCESSORS(ULabcraftCharacterAttributes, MaxStamina)
	ATTRIBUTE_ACCESSORS(ULabcraftCharacterAttributes, FingerFitnessDexterity)
	ATTRIBUTE_ACCESSORS(ULabcraftCharacterAttributes, FingerFitnessXP)
	ATTRIBUTE_ACCESSORS(ULabcraftCharacterAttributes, ChemicalIntuition)
	ATTRIBUTE_ACCESSORS(ULabcraftCharacterAttributes, ChemicalIntuitionXP)
	ATTRIBUTE_ACCESSORS(ULabcraftCharacterAttributes, ReagentPilferingTheft)
	ATTRIBUTE_ACCESSORS(ULabcraftCharacterAttributes, ReagentPilferingXP)
	ATTRIBUTE_ACCESSORS(ULabcraftCharacterAttributes, ScientificHonor)
	ATTRIBUTE_ACCESSORS(ULabcraftCharacterAttributes, LocalSuspicion)

	/**
	 * Adds experience to a skill and checks for level-ups (Level 1 to 99).
	 */
	UFUNCTION(BlueprintCallable, Category = "RPG|Progression")
	void AddSkillXP(const FString& SkillName, float AmountXP);

	/**
	 * Calculates required XP for a given level using Rune-style polynomial curve:
	 * XP = floor(1/4 * sum(L + 300 * 2^(L/7)))
	 */
	UFUNCTION(BlueprintPure, Category = "RPG|Progression")
	static float CalculateXPForLevel(int32 TargetLevel);

	/**
	 * Evaluates success of pilfering reagents from institutional storerooms.
	 * If successful, gains item and theft XP; if failed, triggers suspicion and honor loss.
	 */
	UFUNCTION(BlueprintCallable, Category = "RPG|Theft")
	bool AttemptReagentPilfering(float DifficultyRating, float ItemValueHonorPenalty);

	/**
	 * Modifies honor and updates academic vs clandestine access privileges.
	 */
	UFUNCTION(BlueprintCallable, Category = "RPG|Reputation")
	void ModifyScientificHonor(float DeltaHonor);

	/**
	 * Upgrades equipment tier upon reaching milestone skill levels.
	 */
	UFUNCTION(BlueprintCallable, Category = "RPG|Inventory")
	void UpgradeEquipmentTier(EEquipmentTier NewTier);

	/**
	 * Summons unlocked alchemical creature avatar.
	 */
	UFUNCTION(BlueprintCallable, Category = "RPG|Manifestations")
	bool SummonAlchemicalManifestation(EAlchemicalManifestation ManifestationToSummon);

	/**
	 * Toggles between First-Person precision lab view and Third-Person RPG view.
	 */
	UFUNCTION(BlueprintCallable, Category = "RPG|Perspective")
	void TogglePerspective();
};
