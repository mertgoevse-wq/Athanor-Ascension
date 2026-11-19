// Copyright (c) 2026 Mert Cobanoglu. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/NoExportTypes.h"
#include "GameplayTagContainer.h"
#include "Safety/SafetyTypes.h"
#include "Safety/InjuryConditionTypes.h"
#include "Safety/SafetyStateComponent.h"
#include "EmergencyTriageSubsystem.generated.h"

/**
 * Result bundle returned after clinical triage stabilization and character evacuation.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FEmergencyEvacuationResult
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Triage")
	bool bEvacuationSuccessful = false;

	/** Strict No-Game-Over design guarantee: always false */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Triage")
	bool bTriggeredGameOver = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Triage")
	bool bCosmeticScarApplied = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Triage")
	FGameplayTag ScarZoneTag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Triage")
	float DeducedSkillXP = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Triage")
	FVector ClinicRespawnLocation = FVector(0.0f, 0.0f, 100.0f);
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnEmergencyEvacuationCompleted, const FEmergencyEvacuationResult&, Result);

/**
 * Subsystem governing the Automated Emergency Medical Evacuation and Clinical Triage Bay.
 * Enforces the strict No-Game-Over alchemical design guarantee (GDD §1.4, §3.10).
 */
UCLASS(BlueprintType, Blueprintable)
class LABCRAFT_API UEmergencyTriageSubsystem : public UObject
{
	GENERATED_BODY()

public:
	UEmergencyTriageSubsystem();

	/** Initialize or reset triage registry */
	UFUNCTION(BlueprintCallable, Category = "Safety|Triage")
	void InitializeSubsystem();

	/**
	 * Process emergency evacuation when character becomes incapacitated.
	 * Restores consciousness, stabilizes toxic/burn conditions, applies 10% unbanked XP penalty,
	 * records permanent cosmetic scar on injured zone, and relocates to clinic bed.
	 */
	UFUNCTION(BlueprintCallable, Category = "Safety|Triage")
	FEmergencyEvacuationResult ProcessEmergencyEvacuation(
		USafetyStateComponent* InSafetyComponent,
		const FGameplayTag& InPrimaryInjuredZone,
		float& InOutUnbankedSkillXP);

	/** Check if a body zone has a recorded procedural cosmetic scar */
	UFUNCTION(BlueprintPure, Category = "Safety|Triage")
	bool HasScarOnZone(const FGameplayTag& ZoneTag) const;

	/** Retrieve all recorded cosmetic scar zone tags */
	UFUNCTION(BlueprintCallable, Category = "Safety|Triage")
	const TArray<FGameplayTag>& GetRecordedPermanentScars() const { return RecordedPermanentScars; }

	// --- Delegates ---

	UPROPERTY(BlueprintAssignable, Category = "Safety|Events")
	FOnEmergencyEvacuationCompleted OnEmergencyEvacuationCompleted;

private:
	UPROPERTY(VisibleAnywhere, Category = "Safety|Triage")
	TArray<FGameplayTag> RecordedPermanentScars;
};
