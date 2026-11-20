// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GlasswareVesselComponent.generated.h"

class AChemBoxReactionChamberActor;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnVesselFracture, const FVector&, ImpactLocation);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnVesselOverheated, float, TemperatureKelvin);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnVesselPressureCritical, float, CurrentPressureBar, float, CriticalPressureBar);

/**
 * Glassware Vessel Component - manages the physical glassware vessel in the reaction chamber.
 * Handles vessel integrity, thermal stress, pressure limits, and fracture events.
 * Delegates actual physics calculations to LabcraftReactionEngine's FGlasswarePhysicalState.
 */
UCLASS(ClassGroup = (ChemBox), meta = (BlueprintSpawnableComponent))
class LABCRAFT_API UGlasswareVesselComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UGlasswareVesselComponent();

    virtual void BeginPlay() override;
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

    /** Set vessel volume in liters */
    UFUNCTION(BlueprintCallable, Category = "ChemBox|Vessel")
    void SetVolume(float VolumeLiters);

    /** Set vessel temperature in Kelvin */
    UFUNCTION(BlueprintCallable, Category = "ChemBox|Vessel")
    void SetTemperature(float TemperatureKelvin);

    /** Set vessel pressure in bar */
    UFUNCTION(BlueprintCallable, Category = "ChemBox|Vessel")
    void SetPressure(float PressureBar);

    /** Enable/disable God Mode (damage immunity) */
    UFUNCTION(BlueprintCallable, Category = "ChemBox|Vessel")
    void SetGodMode(bool bEnabled);

    /** Add reagent to vessel */
    UFUNCTION(BlueprintCallable, Category = "ChemBox|Vessel")
    void AddReagent(const FString& ReagentName, float AmountMoles);

    /** Get current vessel volume */
    UFUNCTION(BlueprintPure, Category = "ChemBox|Vessel")
    float GetVolume() const { return CurrentVolumeLiters; }

    /** Get current vessel temperature */
    UFUNCTION(BlueprintPure, Category = "ChemBox|Vessel")
    float GetTemperature() const { return CurrentTemperatureKelvin; }

    /** Get current vessel pressure */
    UFUNCTION(BlueprintPure, Category = "ChemBox|Vessel")
    float GetPressure() const { return CurrentPressureBar; }

    /** Check if vessel is intact */
    UFUNCTION(BlueprintPure, Category = "ChemBox|Vessel")
    bool IsIntact() const { return bIsIntact; }

    /** Get vessel integrity (0.0 = destroyed, 1.0 = pristine) */
    UFUNCTION(BlueprintPure, Category = "ChemBox|Vessel")
    float GetIntegrity() const { return VesselIntegrity; }

    // Configuration
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox|Vessel|Config", meta = (ClampMin = "0.001", ClampMax = "10000"))
    float MaxVolumeLiters = 10.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox|Vessel|Config", meta = (ClampMin = "0.1", ClampMax = "20000"))
    float MaxTemperatureKelvin = 2000.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox|Vessel|Config", meta = (ClampMin = "0.01", ClampMax = "1000"))
    float MaxPressureBar = 100.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox|Vessel|Config")
    float VesselWallThicknessMm = 2.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox|Vessel|Config")
    float VesselRadiusMm = 30.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox|Vessel|Config")
    float GlassYoungModulusGpa = 64.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox|Vessel|Config")
    float GlassPoissonRatio = 0.20f;

    // State
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ChemBox|Vessel|State")
    float CurrentVolumeLiters = 1.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ChemBox|Vessel|State")
    float CurrentTemperatureKelvin = 298.15f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ChemBox|Vessel|State")
    float CurrentPressureBar = 1.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ChemBox|Vessel|State")
    bool bIsIntact = true;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ChemBox|Vessel|State")
    float VesselIntegrity = 1.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ChemBox|Vessel|State")
    bool bGodModeEnabled = true;

    // Delegates
    UPROPERTY(BlueprintAssignable, Category = "ChemBox|Vessel|Events")
    FOnVesselFracture OnVesselFracture;

    UPROPERTY(BlueprintAssignable, Category = "ChemBox|Vessel|Events")
    FOnVesselOverheated OnVesselOverheated;

    UPROPERTY(BlueprintAssignable, Category = "ChemBox|Vessel|Events")
    FOnVesselPressureCritical OnVesselPressureCritical;

protected:
    /** Update vessel integrity based on current conditions */
    void UpdateVesselIntegrity(float DeltaTime);

    /** Check for thermal shock conditions */
    void CheckThermalShock();

    /** Check for pressure vessel failure */
    void CheckPressureFailure();

    /** Apply thermal stress to vessel */
    void ApplyThermalStress(float DeltaTempK, float DeltaTime);

    /** Calculate critical buckling pressure based on glass properties */
    float CalculateCriticalBucklingPressure() const;

    /** Fracture the vessel */
    void FractureVessel(const FVector& ImpactLocation);

private:
    float PreviousTemperatureKelvin = 298.15f;
    float ThermalStressAccumulator = 0.0f;
    float PressureStressAccumulator = 0.0f;
    TMap<FString, float> ContainedReagents; // Reagent name -> moles
};