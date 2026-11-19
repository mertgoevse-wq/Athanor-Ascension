// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Laboratories/LabWorkstationTypes.h"
#include "Laboratories/LabWorkstationActor.h"
#include "SpecializedApparatusActor.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnApparatusStateChangedSignature, const FString&, ApparatusID, bool, bIsActive);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnApparatusEmergencyTripSignature, const FString&, ApparatusID, const FString&, Reason);

/**
 * Universal base actor class for physical laboratory hardware: heaters, magnetic stirrers,
 * vacuum pumps, peristaltic dosing units, and pyrolyzers.
 */
UCLASS()
class LABCRAFT_API ASpecializedApparatusActor : public AActor
{
	GENERATED_BODY()

public:
	ASpecializedApparatusActor();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Apparatus|Properties")
	FString ApparatusID = TEXT("APP-GENERIC-001");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Apparatus|Properties")
	FText ApparatusName;

	/** Bitmask of required utility lines to run */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Apparatus|Utilities")
	EWorkstationUtilityFlags RequiredUtilities = EWorkstationUtilityFlags::ElectricalPower;

	/** Active electrical power consumption in Watts */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Apparatus|Utilities")
	float PowerRatingWatts = 450.0f;

	/** Current operational power status */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Apparatus|State")
	bool bIsPoweredOn = false;

	/** Target operating setpoint (e.g. 500 RPM, 180 C, 2.5 mL/min) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Apparatus|Operation")
	float TargetOperatingValue = 0.0f;

	/** Real-time current operating value smoothly approaching target */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Apparatus|Operation")
	float CurrentOperatingValue = 0.0f;

	/** Maximum operating physical limit */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Apparatus|Operation")
	float MaxOperatingValue = 1000.0f;

	/** Safety trip threshold (exceeding triggers emergency shutdown) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Apparatus|Safety")
	float MaxSafeOperatingValue = 900.0f;

	/** Emergency trip state */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Apparatus|Safety")
	bool bEmergencyShutdownTripped = false;

	/** Activates apparatus, checking required utilities and registering electrical load */
	UFUNCTION(BlueprintCallable, Category = "Apparatus|Control")
	bool TurnOn(ALabWorkstationActor* ParentWorkstation);

	/** Deactivates apparatus and unregisters electrical load */
	UFUNCTION(BlueprintCallable, Category = "Apparatus|Control")
	void TurnOff(ALabWorkstationActor* ParentWorkstation);

	/** Sets new target operational setpoint */
	UFUNCTION(BlueprintCallable, Category = "Apparatus|Control")
	void SetTargetOperatingValue(float NewTarget);

	/** Advances physical simulation of apparatus (smoothing to target, safety limits) */
	UFUNCTION(BlueprintCallable, Category = "Apparatus|Simulation")
	void UpdateApparatusState(float DeltaTime, ALabWorkstationActor* ParentWorkstation);

	UFUNCTION(BlueprintPure, Category = "Apparatus|Query")
	bool IsRunning() const { return bIsPoweredOn && !bEmergencyShutdownTripped; }

	UPROPERTY(BlueprintAssignable, Category = "Apparatus|Events")
	FOnApparatusStateChangedSignature OnApparatusStateChanged;

	UPROPERTY(BlueprintAssignable, Category = "Apparatus|Events")
	FOnApparatusEmergencyTripSignature OnApparatusEmergencyTrip;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> RootSceneComponent;
};
