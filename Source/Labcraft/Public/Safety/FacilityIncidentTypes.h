// Copyright (c) 2026 Mert Cobanoglu. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "FacilityIncidentTypes.generated.h"

/**
 * Five primary facility incident types tracked in laboratory environments (GDD §1.3, §3.8, §3.9).
 */
UENUM(BlueprintType)
enum class EFacilityIncidentType : uint8
{
	GlasswareRupture        UMETA(DisplayName = "Glassware Overpressure Rupture"),
	FumeHoodFailure         UMETA(DisplayName = "Fume Hood Exhaust Failure"),
	WorksurfaceCorrosion    UMETA(DisplayName = "Worksurface Chemical Corrosion"),
	FloorSpillPuddle        UMETA(DisplayName = "Floor Spill Puddle"),
	ThermalRunawayFire      UMETA(DisplayName = "Thermal Runaway Fire")
};

/**
 * Deterministic lifecycle states for all facility incidents.
 * IgnitionOrEmission -> Active -> Contained -> Neutralized -> Repaired -> VerifiedClean
 */
UENUM(BlueprintType)
enum class EIncidentLifecycleState : uint8
{
	IgnitionOrEmission      UMETA(DisplayName = "Ignition / Emission"),
	Active                  UMETA(DisplayName = "Active Incident"),
	Contained               UMETA(DisplayName = "Contained / Suppressed"),
	Neutralized             UMETA(DisplayName = "Neutralized / Decontaminated"),
	Repaired                UMETA(DisplayName = "Repaired Apparatus"),
	VerifiedClean           UMETA(DisplayName = "Verified Clean / QA Certified")
};

/**
 * Fire extinguisher agent types for laboratory safety remediation (GDD §3.9).
 */
UENUM(BlueprintType)
enum class EExtinguisherAgentType : uint8
{
	Water                   UMETA(DisplayName = "Class A Water (Pressurized)"),
	CarbonDioxide           UMETA(DisplayName = "Class B/C Carbon Dioxide"),
	DryPowderClassABC       UMETA(DisplayName = "Class ABC Monoammonium Phosphate Dry Powder"),
	ClassDFireSand          UMETA(DisplayName = "Class D Dry Sand (Pyrophoric Metals)")
};

/**
 * Input parameters when initiating a facility incident.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FFacilityIncidentParams
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Incident")
	EFacilityIncidentType IncidentType = EFacilityIncidentType::FloorSpillPuddle;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Incident")
	FVector Location = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Incident")
	FName ChemicalSpecies = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Incident")
	double VolumeMl = 100.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Incident")
	double ConcentrationMolar = 1.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Incident")
	double TemperatureKelvin = 298.15;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Incident")
	double InitialThermalKw = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Incident")
	double FireRadiusMeters = 0.25;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Incident")
	double InitialPH = 7.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Incident")
	FGameplayTag ZoneTag;
};

/**
 * Authoritative record of an active or resolved facility incident node.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FFacilityIncidentRecord
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Incident")
	FGuid IncidentId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Incident")
	EFacilityIncidentType IncidentType = EFacilityIncidentType::FloorSpillPuddle;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Incident")
	EIncidentLifecycleState CurrentState = EIncidentLifecycleState::Active;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Incident")
	FVector Location = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Incident")
	FName ChemicalSpecies = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Incident")
	double RemainingVolumeMl = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Incident")
	double CurrentTemperatureKelvin = 298.15;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Incident")
	double CurrentThermalKw = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Incident")
	double FireRadiusMeters = 0.25;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Incident")
	double ReignitionProbability = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Incident")
	double CurrentPH = 7.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Incident")
	bool bIsBurning = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Incident")
	TArray<FName> HazardTags;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Incident")
	FDateTime TimestampCreated;
};
