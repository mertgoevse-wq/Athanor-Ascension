// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "LabcraftRPGTypes.generated.h"

/**
 * Three-vector scientific reputation alignment.
 */
UENUM(BlueprintType)
enum class EReputationFaction : uint8
{
	AcademicRigor         UMETA(DisplayName = "Academic Rigor (Peer-Reviewed Institutions)"),
	IndustrialCommercial  UMETA(DisplayName = "Industrial Commercialization (Corporate Scale)"),
	ClandestineDiscretion UMETA(DisplayName = "Clandestine Discretion (Unlicensed Underworld)")
};

/**
 * Physical motor dexterity, finger stamina, and procedural hand tremor parameters.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FCharacterDexterityState
{
	GENERATED_BODY()

	/** Fine motor finger fitness [0.0, 100.0] governing pipetting precision */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RPG|Dexterity")
	float FingerFitness = 100.0f;

	/** Grip stamina [0.0, 100.0] for holding heavy Dewars, lead pigs, or gas tanks */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RPG|Dexterity")
	float GripStamina = 100.0f;

	/** Base physiological tremor amplitude in millimeters */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RPG|Dexterity")
	float BaseTremorAmplitude_mm = 0.10f;

	/** Tremor oscillation frequency in Hz (typically 8-12 Hz physiological tremor) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RPG|Dexterity")
	float TremorFrequency_Hz = 10.0f;

	/** Current fatigue/injury jitter multiplier [1.0, 10.0] */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RPG|Dexterity")
	float JitterMultiplier = 1.0f;
};

/**
 * Three-dimensional scientific reputation tracking structure.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FScientificReputationProfile
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RPG|Reputation")
	float AcademicRigor = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RPG|Reputation")
	float IndustrialCommercial = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RPG|Reputation")
	float ClandestineDiscretion = 0.0f;
};
