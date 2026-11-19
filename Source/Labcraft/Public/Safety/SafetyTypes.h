// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "SafetyTypes.generated.h"

/**
 * High-level category of safety incident trigger.
 */
UENUM(BlueprintType)
enum class ESafetyEventType : uint8
{
	ChemicalSplash                  UMETA(DisplayName = "Chemical Splash"),
	VaporEmission                   UMETA(DisplayName = "Vapor Emission"),
	GlasswareBurstOverpressure      UMETA(DisplayName = "Glassware Burst Overpressure"),
	ThermalFlash                    UMETA(DisplayName = "Thermal Flash"),
	SpillContact                    UMETA(DisplayName = "Spill Contact"),
	ExhaustVentFailure              UMETA(DisplayName = "Exhaust Vent Failure")
};

/**
 * Three strictly isolated categories of contamination (Track 1).
 */
UENUM(BlueprintType)
enum class EContaminationCategory : uint8
{
	Chemical        UMETA(DisplayName = "Chemical Residue"),
	Biological      UMETA(DisplayName = "Biological Pathogen / Toxin"),
	Radiological    UMETA(DisplayName = "Radiological Salt / Isotope")
};

/** Alias for three-track contamination simulation */
using EContaminationTrack = EContaminationCategory;

/**
 * Discrete steps in the 7-step atomic safety transaction pipeline.
 */
UENUM(BlueprintType)
enum class ESafetyTransactionStep : uint8
{
	None                    UMETA(DisplayName = "None"),
	PayloadValidation       UMETA(DisplayName = "1. Payload Validation"),
	ProtectionSnapshot      UMETA(DisplayName = "2. Protection Snapshot"),
	FacilityIncidents       UMETA(DisplayName = "3. Facility Incidents"),
	ContaminationDeposits   UMETA(DisplayName = "4. Contamination Deposits"),
	InjuryCandidates        UMETA(DisplayName = "5. Injury Candidates"),
	InventoryRequests       UMETA(DisplayName = "6. Inventory Requests"),
	Notifications           UMETA(DisplayName = "7. Notifications")
};

/**
 * Snapshot of equipped PPE barrier protecting a specific body zone.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FPPEBarrierSnapshot
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|PPE")
	FName PPEIdentifier = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|PPE")
	FGameplayTag CoveredZoneTag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|PPE")
	double ChemicalAttenuation = 0.0; // 0.0 (no protection) to 1.0 (impenetrable)

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|PPE")
	double ThermalInsulationK = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|PPE")
	double CurrentDurabilitySeconds = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|PPE")
	bool bIsEquipped = true;
};

/**
 * A discrete record of localized contamination residing on an entity or surface.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FContaminationDeposit
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Contamination")
	FGuid DepositId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Contamination")
	FGameplayTag ZoneTag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Contamination")
	EContaminationCategory Category = EContaminationCategory::Chemical;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Contamination")
	FName SpeciesIdentifier = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Contamination")
	FString ChemicalFormula;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Contamination")
	double ContaminantMoles = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Contamination")
	double ContaminantMassGrams = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Contamination")
	double ActivityBecquerels = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Contamination")
	double TimestampSeconds = 0.0;

	FContaminationDeposit()
		: DepositId(FGuid::NewGuid())
		, TimestampSeconds(0.0)
	{}
};

/**
 * The incoming event payload describing a hazardous release or reaction event.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FSafetyEventPayload
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Event")
	FGuid EventId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Event")
	double TimestampSeconds = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Event")
	ESafetyEventType EventType = ESafetyEventType::ChemicalSplash;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Event")
	FVector OriginLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Event")
	FGameplayTag TargetZoneTag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Event")
	FName SpeciesIdentifier = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Event")
	FString ChemicalFormula;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Event")
	EContaminationCategory Category = EContaminationCategory::Chemical;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Event")
	double Moles = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Event")
	double VolumeMilliliters = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Event")
	double TemperatureKelvin = 298.15;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Event")
	double ConcentrationMolar = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Event")
	double CorrosiveIndex = 0.0; // 0 (benign) to 100 (extreme acid/base)

	FSafetyEventPayload()
		: EventId(FGuid::NewGuid())
	{}
};

/**
 * Candidate injury structure generated during Step 5 of safety resolution.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FInjuryCandidate
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Injury")
	FName ConditionType = NAME_None; // e.g. ChemicalBurn, ThermalBurn, InhalationInjury

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Injury")
	FGameplayTag TargetZoneTag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Injury")
	double CalculatedSeverityDelta = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Injury")
	double ExposureDurationSeconds = 0.0;
};

/**
 * Result structure emitted by the 7-step atomic transaction pipeline.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FSafetyTransactionResult
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Transaction")
	FGuid TransactionId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Transaction")
	bool bSuccess = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Transaction")
	bool bWasQuarantined = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Transaction")
	ESafetyTransactionStep CompletedStep = ESafetyTransactionStep::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Transaction")
	FString ErrorMessage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Transaction")
	double ResidualPenetrationFraction = 1.0;

	FSafetyTransactionResult()
		: TransactionId(FGuid::NewGuid())
	{}
};
