// Copyright (c) 2026 Mert Cobanoglu. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Safety/SafetyTypes.h"
#include "Safety/SafetyStateComponent.h"
#include "EmergencyStationActor.generated.h"

/**
 * Fixture type for emergency decontamination flush stations (GDD §3.9, ANSI Z358.1).
 */
UENUM(BlueprintType)
enum class EEmergencyStationType : uint8
{
	SafetyShower UMETA(DisplayName = "Deluge Emergency Safety Shower"),
	Eyewash      UMETA(DisplayName = "Dual-Stream Eyewash Fountain")
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnEmergencyStationActivated, EEmergencyStationType, StationType);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnEmergencyStationDeactivated);

/**
 * Interactive emergency safety shower or eyewash station actor.
 * Delivers continuous water dilution flush decaying dermal/ocular contamination by 85% per 10s.
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class LABCRAFT_API AEmergencyStationActor : public AActor
{
	GENERATED_BODY()

public:
	AEmergencyStationActor();

	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Station")
	EEmergencyStationType StationType = EEmergencyStationType::Eyewash;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Station")
	bool bIsActive = false;

	/** Water flow rate in L/min (ANSI Z358.1: Shower >= 75.7 L/min, Eyewash >= 1.5 L/min) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Safety|Station")
	double WaterFlowRateLPerMin = 75.0;

	/** Total flush elapsed time in seconds */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Safety|Station")
	double CurrentFlushDurationSeconds = 0.0;

	/** Activate emergency flush station on target entity */
	UFUNCTION(BlueprintCallable, Category = "Safety|Station")
	void ActivateStation(USafetyStateComponent* TargetComponent);

	/** Deactivate emergency station */
	UFUNCTION(BlueprintCallable, Category = "Safety|Station")
	void DeactivateStation();

	/** Simulate continuous flush dilution tick */
	UFUNCTION(BlueprintCallable, Category = "Safety|Station")
	void TickFlush(USafetyStateComponent* TargetComponent, double DeltaTimeSeconds);

	// --- Delegates ---

	UPROPERTY(BlueprintAssignable, Category = "Safety|Events")
	FOnEmergencyStationActivated OnStationActivated;

	UPROPERTY(BlueprintAssignable, Category = "Safety|Events")
	FOnEmergencyStationDeactivated OnStationDeactivated;
};
