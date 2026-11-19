// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Laboratories/LabWorkstationTypes.h"
#include "ContainmentAtmosphereVolume.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnAtmosphereStateChangedSignature, EAtmospherePurgeState, NewState);

/**
 * Volume managing local atmosphere inside gloveboxes, vacuum chambers, cleanrooms, and hot cells.
 */
UCLASS()
class LABCRAFT_API AContainmentAtmosphereVolume : public AActor
{
	GENERATED_BODY()

public:
	AContainmentAtmosphereVolume();

	/** Volume identification tag (e.g. "VOL-GLOVEBOX-001") */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Atmosphere|Properties")
	FString VolumeID = TEXT("VOL-ATMOS-001");

	/** Current purge and containment state */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Atmosphere|State")
	EAtmospherePurgeState PurgeState = EAtmospherePurgeState::AmbientAir;

	/** Internal pressure in millibar (1013.25 mbar = ambient) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Atmosphere|State")
	float Pressure_mbar = 1013.25f;

	/** Internal oxygen concentration in parts-per-million (ppm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Atmosphere|State")
	float OxygenContent_ppm = 209500.0f; // ~20.95% atmospheric O2

	/** Internal moisture concentration in parts-per-million (ppm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Atmosphere|State")
	float MoistureContent_ppm = 12000.0f; // ~50% RH @ 20C

	/** Internal temperature in Kelvin (Default: 293.15 K / 20 C) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Atmosphere|State")
	float Temperature_Kelvin = 293.15f;

	/** Lead glass / steel shielding thickness in millimeters */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Atmosphere|Shielding")
	float LeadShielding_mm = 0.0f;

	/** Purges the volume with an inert gas supply (Argon or Nitrogen) */
	UFUNCTION(BlueprintCallable, Category = "Atmosphere|Actions")
	void PurgeInertGas(EWorkstationUtilityFlags GasType, float DurationSeconds);

	/** Evacuates volume using high-vacuum or turbomolecular pumping */
	UFUNCTION(BlueprintCallable, Category = "Atmosphere|Actions")
	void EvacuateVacuum(float TargetPressure_mbar, float PumpSpeed_Lps);

	/** Vents volume back to ambient atmospheric conditions */
	UFUNCTION(BlueprintCallable, Category = "Atmosphere|Actions")
	void VentToAtmosphere();

	/** Returns true if oxygen and moisture are below strict glovebox limits (< 1.0 ppm) */
	UFUNCTION(BlueprintPure, Category = "Atmosphere|Query")
	bool IsInertAtmosphere() const;

	/** Returns true if pressure is in the high or ultra-high vacuum regime (< 10^-5 mbar) */
	UFUNCTION(BlueprintPure, Category = "Atmosphere|Query")
	bool IsUltraHighVacuum() const;

	/** Computes attenuated radiation dose through lead containment shielding */
	UFUNCTION(BlueprintPure, Category = "Atmosphere|Shielding")
	float ComputeAttenuatedDose(float UnshieldedDoseRate_mSv) const;

	UPROPERTY(BlueprintAssignable, Category = "Atmosphere|Events")
	FOnAtmosphereStateChangedSignature OnAtmosphereStateChanged;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> RootSceneComponent;
};
