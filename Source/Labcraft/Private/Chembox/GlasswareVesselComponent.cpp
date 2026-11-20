// Copyright Epic Games, Inc. All Rights Reserved.

#include "ChemBox/GlasswareVesselComponent.h"
#include "Engine/World.h"
#include "Math/UnrealMathUtility.h"

UGlasswareVesselComponent::UGlasswareVesselComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.TickInterval = 0.1f; // Update 10 times per second
}

void UGlasswareVesselComponent::BeginPlay()
{
    Super::BeginPlay();
    PreviousTemperatureKelvin = CurrentTemperatureKelvin;
}

void UGlasswareVesselComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

    if (!bGodModeEnabled && bIsIntact)
    {
        UpdateVesselIntegrity(DeltaTime);
    }
}

void UGlasswareVesselComponent::SetVolume(float VolumeLiters)
{
    CurrentVolumeLiters = FMath::Clamp(VolumeLiters, 0.001f, MaxVolumeLiters);

    // Pressure scales inversely with volume (Boyle's law approximation for gas phase)
    if (CurrentVolumeLiters > 0.0f && bIsIntact)
    {
        // Simplified: assume constant gas moles and temperature for pressure calculation
        // In reality this would be calculated by the kinetics solver
    }
}

void UGlasswareVesselComponent::SetTemperature(float TemperatureKelvin)
{
    const float DeltaTemp = FMath::Abs(TemperatureKelvin - PreviousTemperatureKelvin);
    PreviousTemperatureKelvin = CurrentTemperatureKelvin;
    CurrentTemperatureKelvin = FMath::Clamp(TemperatureKelvin, 0.1f, MaxTemperatureKelvin);

    if (!bGodModeEnabled && bIsIntact)
    {
        ApplyThermalStress(DeltaTemp, 0.1f);
        CheckThermalShock();
    }

    // Pressure increases with temperature (Gay-Lussac's law approximation)
    if (CurrentTemperatureKelvin > 0.0f && bIsIntact)
    {
        const float TempRatio = CurrentTemperatureKelvin / 298.15f;
        CurrentPressureBar = FMath::Clamp(CurrentPressureBar * TempRatio, 0.01f, MaxPressureBar);
        CheckPressureFailure();
    }
}

void UGlasswareVesselComponent::SetPressure(float PressureBar)
{
    CurrentPressureBar = FMath::Clamp(PressureBar, 0.01f, MaxPressureBar);

    if (!bGodModeEnabled && bIsIntact)
    {
        CheckPressureFailure();
    }
}

void UGlasswareVesselComponent::SetGodMode(bool bEnabled)
{
    bGodModeEnabled = bEnabled;
}

void UGlasswareVesselComponent::AddReagent(const FString& ReagentName, float AmountMoles)
{
    if (bIsIntact)
    {
        float& CurrentAmount = ContainedReagents.FindOrAdd(ReagentName);
        CurrentAmount += AmountMoles;

        // Adding reagents increases pressure (simplified)
        const float PressureIncrease = AmountMoles * 0.1f; // Rough approximation
        CurrentPressureBar = FMath::Clamp(CurrentPressureBar + PressureIncrease, 0.01f, MaxPressureBar);
        CheckPressureFailure();
    }
}

void UGlasswareVesselComponent::UpdateVesselIntegrity(float DeltaTime)
{
    float TotalStress = 0.0f;

    // Thermal stress contribution
    if (CurrentTemperatureKelvin > 500.0f)
    {
        const float ThermalOverload = (CurrentTemperatureKelvin - 500.0f) / (MaxTemperatureKelvin - 500.0f);
        TotalStress += ThermalOverload * 0.5f;
    }

    // Pressure stress contribution
    const float CriticalPressure = CalculateCriticalBucklingPressure();
    if (CurrentPressureBar > CriticalPressure * 0.5f)
    {
        const float PressureOverload = (CurrentPressureBar - CriticalPressure * 0.5f) / (CriticalPressure * 0.5f);
        TotalStress += FMath::Clamp(PressureOverload, 0.0f, 1.0f) * 0.5f;
    }

    // Accumulate stress over time
    ThermalStressAccumulator = FMath::Max(0.0f, ThermalStressAccumulator - DeltaTime * 0.1f); // Recovery
    PressureStressAccumulator = FMath::Max(0.0f, PressureStressAccumulator - DeltaTime * 0.1f);

    ThermalStressAccumulator += TotalStress * 0.5f * DeltaTime;
    PressureStressAccumulator += TotalStress * 0.5f * DeltaTime;

    // Update integrity (1.0 = pristine, 0.0 = destroyed)
    const float MaxStress = ThermalStressAccumulator + PressureStressAccumulator;
    VesselIntegrity = FMath::Clamp(1.0f - MaxStress, 0.0f, 1.0f);

    // Check for fracture
    if (VesselIntegrity <= 0.0f && bIsIntact)
    {
        FractureVessel(GetComponentLocation());
    }
    else if (VesselIntegrity < 0.3f && !OnVesselOverheated.IsBound() && CurrentTemperatureKelvin > 1000.0f)
    {
        OnVesselOverheated.Broadcast(CurrentTemperatureKelvin);
    }
    else if (CurrentPressureBar > CriticalPressure * 0.8f && !OnVesselPressureCritical.IsBound())
    {
        OnVesselPressureCritical.Broadcast(CurrentPressureBar, CriticalPressure);
    }
}

void UGlasswareVesselComponent::CheckThermalShock()
{
    // Rapid temperature changes cause thermal shock
    const float TempChangeRate = FMath::Abs(CurrentTemperatureKelvin - PreviousTemperatureKelvin) / 0.1f; // K/s

    if (TempChangeRate > 100.0f) // More than 100 K/s is thermal shock territory
    {
        // Thermal shock can cause immediate fracture
        if (!bGodModeEnabled && FMath::FRand() < 0.1f * (TempChangeRate / 1000.0f))
        {
            FractureVessel(GetComponentLocation());
        }
    }
}

void UGlasswareVesselComponent::CheckPressureFailure()
{
    const float CriticalPressure = CalculateCriticalBucklingPressure();

    if (CurrentPressureBar > CriticalPressure && !bGodModeEnabled)
    {
        // Pressure exceeds critical buckling pressure - vessel implodes
        FractureVessel(GetComponentLocation());
    }
    else if (CurrentPressureBar > CriticalPressure * 0.9f)
    {
        OnVesselPressureCritical.Broadcast(CurrentPressureBar, CriticalPressure);
    }
}

void UGlasswareVesselComponent::ApplyThermalStress(float DeltaTempK, float DeltaTime)
{
    // Thermal stress accumulates with rapid temperature changes
    if (DeltaTempK > 50.0f) // Significant temperature change
    {
        ThermalStressAccumulator += (DeltaTempK / 100.0f) * DeltaTime;
    }
}

float UGlasswareVesselComponent::CalculateCriticalBucklingPressure() const
{
    // Thin-shell elastic buckling formula for spherical/flask geometry
    // P_crit = (2 * E / (1 - nu^2)) * (t / D)^3 * ShapeFactor
    // Adapted from LabcraftReactionEngine's FGlasswarePhysicalState

    const float D = 2.0f * VesselRadiusMm; // Diameter in mm
    const float ThicknessRatio = VesselWallThicknessMm / D;
    const float E_bar = GlassYoungModulusGpa * 10000.0f; // GPa to bar
    const float Denom = 1.0f - (GlassPoissonRatio * GlassPoissonRatio);

    // Calibrated shape factor for real laboratory flask geometry
    constexpr float FlaskBucklingFactor = 0.208f;

    return (2.0f * E_bar / Denom) * FMath::Pow(ThicknessRatio, 3.0f) * FlaskBucklingFactor;
}

void UGlasswareVesselComponent::FractureVessel(const FVector& ImpactLocation)
{
    if (!bIsIntact)
    {
        return; // Already fractured
    }

    bIsIntact = false;
    VesselIntegrity = 0.0f;

    UE_LOG(LogTemp, Warning, TEXT("GlasswareVesselComponent: Vessel fractured at %s"), *ImpactLocation.ToString());

    // Broadcast fracture event
    OnVesselFracture.Broadcast(ImpactLocation);
}