// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Spagyric/SpagyricSummoningTypes.h"
#include "Spagyric/SpagyricPrimeProperties.h"
#include "AnimaConstructCharacter.generated.h"

class UMaterialInstanceDynamic;

/**
 * Physical 3D in-world pawn/character representation of a summoned Spagyric Anima Construct.
 * Manages physical apparatus transport, vibration dampening, thermal coupling, and elemental VFX glows.
 */
UCLASS()
class LABCRAFT_API AAnimaConstructCharacter : public ACharacter
{
    GENERATED_BODY()

public:
    AAnimaConstructCharacter();

    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;

    /** Initializes construct physical stats from class archetype and flask matrix */
    UFUNCTION(BlueprintCallable, Category = "Labcraft|Spagyric|Construct")
    void InitializeFromMatrixFlask(const FAnimaMatrixFlask& InFlask, int32 PlayerSkillLevel);

    /** Updates tactical command order */
    UFUNCTION(BlueprintCallable, Category = "Labcraft|Spagyric|Construct")
    void SetCommandOrder(EConstructCommandOrder NewOrder);

    /** Returns current runtime state */
    UFUNCTION(BlueprintPure, Category = "Labcraft|Spagyric|Construct")
    const FConstructRuntimeState& GetRuntimeState() const { return RuntimeState; }

    /** Returns current construct class archetype */
    UFUNCTION(BlueprintPure, Category = "Labcraft|Spagyric|Construct")
    EAnimaConstructClass GetConstructClass() const { return ConstructClass; }

    /** Returns physical carrying capacity (kg) */
    UFUNCTION(BlueprintPure, Category = "Labcraft|Spagyric|Construct")
    float GetCarryingCapacityKg() const { return CarryingCapacityKg; }

    /** Returns current glassware vibration dampening factor [0.0 = shaky, 1.0 = vibration-free] */
    UFUNCTION(BlueprintPure, Category = "Labcraft|Spagyric|Construct")
    float GetVibrationStabilizationFactor() const { return VibrationStabilizationFactor; }

    /** Glassware carrier transport helper: returns true if breakage/spill risk is completely eliminated */
    UFUNCTION(BlueprintPure, Category = "Labcraft|Spagyric|Construct")
    bool IsGlasswareTransportImmune() const
    {
        return ConstructClass == EAnimaConstructClass::VitreousGlasswareCarrier && VibrationStabilizationFactor >= 0.99f;
    }

    /** Cryo-Nixie thermal sink: absorbs heat from a reaction mantle or vessel (Kelvin reduction per second) */
    UFUNCTION(BlueprintCallable, Category = "Labcraft|Spagyric|Construct")
    float AbsorbThermalEnergy(float SourceTemperatureKelvin, float TargetTemperatureKelvin, float DeltaSeconds);

    /** Pyrosol Salamander heating: provides stable pyrolysis flame to adjacent reaction vessels */
    UFUNCTION(BlueprintCallable, Category = "Labcraft|Spagyric|Construct")
    float ProvidePyrolysisHeat(float CurrentTemperatureKelvin, float TargetTemperatureKelvin, float DeltaSeconds);

    /** Updates dynamic elemental material instances (emissive aura and resonance pulse) */
    UFUNCTION(BlueprintCallable, Category = "Labcraft|Spagyric|Visual")
    void UpdateDynamicMaterialParameters();

    /** Applies resonance decay and handles dissolution when resonance depletes */
    UFUNCTION(BlueprintCallable, Category = "Labcraft|Spagyric|Construct")
    void ApplyResonanceDelta(float DeltaResonance);

protected:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Spagyric|State")
    FConstructRuntimeState RuntimeState;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Spagyric|Archetype")
    EAnimaConstructClass ConstructClass = EAnimaConstructClass::VitreousGlasswareCarrier;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Spagyric|Movement")
    float BaseWalkSpeed = 450.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Spagyric|Physics")
    float CarryingCapacityKg = 15.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Spagyric|Physics")
    float VibrationStabilizationFactor = 1.0f; // 1.0 for Glassware carrier

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Spagyric|Thermodynamics")
    float ThermalCoolingRateKelvinPerSec = 25.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Spagyric|Thermodynamics")
    float ThermalHeatingRateKelvinPerSec = 35.0f;

    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> DynamicAuraMaterial;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Spagyric|Visual")
    FLinearColor PrimaryAuraColor = FLinearColor(0.05f, 0.45f, 1.0f, 1.0f);

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Spagyric|Visual")
    FLinearColor SecondaryAuraColor = FLinearColor(0.85f, 0.05f, 0.15f, 1.0f);
};
