// Copyright (c) 2026 Mert Cobanoglu. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "PPEBarrierTypes.generated.h"

/**
 * The eight authorized protection layers defined in GDD §7.
 */
UENUM(BlueprintType)
enum class EPPELayerType : uint8
{
	Gloves          UMETA(DisplayName = "1. Gloves"),
	Goggles         UMETA(DisplayName = "2. Goggles"),
	FaceShield      UMETA(DisplayName = "3. Face Shield"),
	LabCoat         UMETA(DisplayName = "4. Lab Coat"),
	Apron           UMETA(DisplayName = "5. Chemical Apron"),
	Respirator      UMETA(DisplayName = "6. Respirator"),
	FumeHood        UMETA(DisplayName = "7. Fume Hood"),
	BlastShield     UMETA(DisplayName = "8. Blast Shield")
};

/**
 * Authentic protective polymer and barrier material types.
 */
UENUM(BlueprintType)
enum class EPPEMaterialType : uint8
{
	Nitrile             UMETA(DisplayName = "Nitrile Rubber"),
	ButylRubber         UMETA(DisplayName = "Butyl Rubber"),
	Neoprene            UMETA(DisplayName = "Neoprene / Chloroprene"),
	NaturalLatex        UMETA(DisplayName = "Natural Latex"),
	Viton               UMETA(DisplayName = "Viton / Fluoroelastomer"),
	Polycarbonate       UMETA(DisplayName = "Polycarbonate Resin"),
	CottonTwill         UMETA(DisplayName = "Treated Cotton Twill"),
	Tyvek               UMETA(DisplayName = "Spunbond Polyethylene (Tyvek)")
};

/**
 * Operational extraction state of a laboratory fume hood.
 */
UENUM(BlueprintType)
enum class EFumeHoodState : uint8
{
	Operational     UMETA(DisplayName = "Operational (Active Laminar Extraction)"),
	Degraded        UMETA(DisplayName = "Degraded (Reduced Capture / Low Velocity)"),
	Failed          UMETA(DisplayName = "Failed (Exhaust Offline / Spillover)")
};

/**
 * Species-specific chemical compatibility and breakthrough rating for a protective material.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FChemicalCompatibilityEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|PPE")
	FName SpeciesIdentifier = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|PPE")
	double AttenuationRating = 0.90; // Chemical attenuation fraction [0.0, 1.0]

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|PPE")
	double BreakthroughTimeSeconds = 1800.0; // Time until breakthrough failure under continuous contact

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|PPE")
	double DegradationRatePerSecond = 0.0; // Durability decay per second of contact

	FChemicalCompatibilityEntry()
		: AttenuationRating(0.90)
		, BreakthroughTimeSeconds(1800.0)
		, DegradationRatePerSecond(0.0)
	{}
};

/**
 * State record of an equipped or deployed PPE layer.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FPPELayerState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|PPE")
	FName PPEIdentifier = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|PPE")
	EPPELayerType LayerType = EPPELayerType::Gloves;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|PPE")
	EPPEMaterialType MaterialType = EPPEMaterialType::Nitrile;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|PPE")
	FGameplayTag CoveredZoneTag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|PPE")
	double InitialDurabilitySeconds = 60.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|PPE")
	double CurrentDurabilitySeconds = 60.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|PPE")
	double BaseAttenuation = 0.90;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|PPE")
	double CurrentAttenuation = 0.90;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|PPE")
	bool bIsBreached = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|PPE")
	bool bIsEquipped = true;
};

/**
 * Control parameters and sensory readings of an active fume hood workstation.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FFumeHoodControlState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Engineering")
	EFumeHoodState HoodState = EFumeHoodState::Operational;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Engineering")
	double SashHeightCm = 20.0; // Working height: <= 30 cm, Warning: > 45 cm

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Engineering")
	double FaceVelocityMPerS = 0.50; // Nominal face velocity ~0.5 m/s (100 fpm)

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Engineering")
	double CrossDraftMPerS = 0.0; // Ambient room cross-draft velocity
};

/**
 * Structural and kinetic containment state of a portable/benchtop blast shield.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FBlastShieldState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Engineering")
	EPPEMaterialType MaterialType = EPPEMaterialType::Polycarbonate;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Engineering")
	double ThicknessMm = 12.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Engineering")
	double BurstPressureThresholdBar = 5.0; // Rated overpressure resistance in bar

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Engineering")
	bool bIsShattered = false;
};
