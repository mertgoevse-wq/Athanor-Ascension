// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "LabWorkstationTypes.generated.h"

/**
 * Utility supplies provided by laboratory benches and specialized infrastructure.
 */
UENUM(BlueprintType, meta = (Bitflags, UseEnumValuesAsMaskValuesInEditor = "true"))
enum class EWorkstationUtilityFlags : uint8
{
	None                    = 0,
	ElectricalPower         = 1 << 0, // 230V / 400V 3-Phase AC power
	DemineralizedWater      = 1 << 1, // Ultrapure Type 1 / 18.2 MOhm*cm water
	ChilledCoolantLine      = 1 << 2, // Closed-loop glycol chiller line (-20 C to +20 C)
	HighVacuumLine          = 1 << 3, // Central roughing or turbomolecular vacuum line
	InertArgonGas           = 1 << 4, // 99.999% Ultra-pure Argon line
	DryNitrogenGas          = 1 << 5, // Cryogenic boil-off Dry N2 line
	ExhaustFumeScrubber     = 1 << 6, // Acid / base wet scrubber fume exhaust
	EmergencyQuenchLine     = 1 << 7  // Liquid CO2 / Halon fire suppression injection
};
ENUM_CLASS_FLAGS(EWorkstationUtilityFlags)

/**
 * Atmosphere containment and purge states within gloveboxes, Schlenk lines, and vacuum chambers.
 */
UENUM(BlueprintType)
enum class EAtmospherePurgeState : uint8
{
	AmbientAir,             // Standard atmospheric composition (78% N2, 21% O2, 1% Ar, ~50% RH)
	PurgingActive,          // Gas exchange purge or vacuum pull in progress
	InertNitrogenPurged,    // O2 < 10 ppm, H2O < 1 ppm N2 blanket
	InertArgonPurged,       // O2 < 0.1 ppm, H2O < 0.1 ppm Ar blanket (Heavy noble gas)
	UltraHighVacuum,        // Pressure < 10^-8 mbar
	HazardousContaminated   // Toxic / corrosive / radioactive plume trapped inside
};

/**
 * Real-time monitoring state of utilities connected to a laboratory workstation.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FWorkstationUtilityState
{
	GENERATED_BODY()

	/** Bitmask of active utility connections */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Workstation|Utilities")
	int32 ActiveUtilitiesMask = 0;

	/** Current power draw in Watts */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Workstation|Utilities")
	float PowerDrawWatts = 0.0f;

	/** Maximum rated power before breaker trip in Watts (Default: 3500 W / 16A) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Workstation|Utilities")
	float MaxRatedPowerWatts = 3680.0f;

	/** Circuit breaker trip state */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Workstation|Utilities")
	bool bCircuitBreakerTripped = false;

	/** Vacuum line pressure in millibar (1013.25 mbar = ambient) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Workstation|Utilities")
	float VacuumPressure_mbar = 1013.25f;

	/** Inert gas supply pressure in bar gauge */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Workstation|Utilities")
	float InertGasPressure_bar = 2.0f;

	/** Coolant temperature in Celsius */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Workstation|Utilities")
	float CoolantTemperature_C = 15.0f;
};

/**
 * Snap mounting slot for attaching specialized apparatus onto laboratory benches.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FWorkstationSnapSlot
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Workstation|Slot")
	FName SlotID;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Workstation|Slot")
	FTransform RelativeTransform;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Workstation|Slot")
	TArray<FString> CompatibleApparatusClasses;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Workstation|Slot")
	TObjectPtr<AActor> MountedApparatus = nullptr;

	bool IsOccupied() const { return MountedApparatus != nullptr; }
};
