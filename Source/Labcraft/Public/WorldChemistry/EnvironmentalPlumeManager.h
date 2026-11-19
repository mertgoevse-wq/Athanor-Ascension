// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "WorldChemistry/WorldChemistryTypes.h"
#include "EnvironmentalPlumeManager.generated.h"

/**
 * Record of an atmospheric toxic gas puff advecting and expanding in 3D space.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FAtmosphericGasPuff
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plume|Puff")
	FString ChemicalVaporID = TEXT("CHEM-NO2-GAS");

	/** Current 3D centroid location in world space (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plume|Puff")
	FVector Centroid = FVector::ZeroVector;

	/** Advection drift velocity (cm/s) driven by drafts and HVAC */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plume|Puff")
	FVector DriftVelocity = FVector::ZeroVector;

	/** Current remaining moles of chemical toxicant */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plume|Puff")
	float RemainingMoles = 5.0f;

	/** Initial puff dispersion radius (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plume|Puff")
	float InitialSigma_cm = 25.0f;

	/** Turbulent eddy diffusion coefficient D in cm^2/s */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plume|Puff")
	float EddyDiffusion_cm2_per_s = 200.0f;

	/** Elapsed time since release in seconds */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plume|Puff")
	float ElapsedTime_s = 0.0f;

	/** Molecular weight in g/mol for ppm conversion */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plume|Puff")
	float MolecularWeight_g_per_mol = 46.0f;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnToxicGasThresholdExceededSignature, const FString&, VaporID, FVector, Location, float, Concentration_PPM);

/**
 * World subsystem simulating atmospheric dispersion of toxic plumes, chemical vapors,
 * and airborne aerosols via analytical 3D Gaussian puff transport.
 */
UCLASS()
class LABCRAFT_API UEnvironmentalPlumeManager : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Releases a new localized toxic gas puff into the world */
	UFUNCTION(BlueprintCallable, Category = "Plume|Atmosphere")
	void ReleaseGasPuff(const FString& VaporID, const FVector& Origin, float ReleasedMoles, const FVector& InitialVelocity, float MolecularWeight = 46.0f);

	/** Steps the advection, Gaussian dispersion, and HVAC air exchange */
	UFUNCTION(BlueprintCallable, Category = "Plume|Simulation")
	void StepPlumeSimulation(float DeltaTimeSeconds);

	/** Computes the toxic vapor concentration at a given sample point in parts-per-million (PPM) */
	UFUNCTION(BlueprintPure, Category = "Plume|Query")
	float SampleConcentrationPPM(const FVector& SampleLocation, const FString& VaporID) const;

	/** Computes the toxic vapor concentration at a given sample point in mol/m^3 */
	UFUNCTION(BlueprintPure, Category = "Plume|Query")
	float SampleConcentrationMolar(const FVector& SampleLocation, const FString& VaporID) const;

	/** Sets laboratory HVAC air exchange rate in air changes per hour (ACH) */
	UFUNCTION(BlueprintCallable, Category = "Plume|HVAC")
	void SetHVACAirChangesPerHour(float NewACH);

	/** Returns active puff count */
	UFUNCTION(BlueprintPure, Category = "Plume|Query")
	int32 GetActivePuffCount() const { return ActivePuffs.Num(); }

	/** Clears all active atmospheric plumes */
	UFUNCTION(BlueprintCallable, Category = "Plume|Admin")
	void ClearAllPlumes();

	UPROPERTY(BlueprintAssignable, Category = "Plume|Events")
	FOnToxicGasThresholdExceededSignature OnToxicThresholdExceeded;

protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plume|Config")
	float HVAC_AirChangesPerHour = 8.0f; // Standard chemical lab ACH: 8 to 12

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plume|Config")
	float AmbientWindSpeed_cm_s = 15.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plume|Config")
	FVector AmbientDraftDirection = FVector(1.0f, 0.0f, 0.0f);

	UPROPERTY()
	TArray<FAtmosphericGasPuff> ActivePuffs;
};
