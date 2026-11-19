// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#include "Spagyric/AnimaConstructCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/CapsuleComponent.h"

AAnimaConstructCharacter::AAnimaConstructCharacter()
{
    PrimaryActorTick.bCanEverTick = true;

    // Default capsule and collision settings for smooth laboratory navigation
    GetCapsuleComponent()->InitCapsuleSize(35.0f, 75.0f);
    GetCapsuleComponent()->SetCollisionProfileName(TEXT("Pawn"));

    bUseControllerRotationYaw = false;
    if (GetCharacterMovement())
    {
        GetCharacterMovement()->bOrientRotationToMovement = true;
        GetCharacterMovement()->RotationRate = FRotator(0.0f, 540.0f, 0.0f);
        GetCharacterMovement()->MaxWalkSpeed = BaseWalkSpeed;
    }
}

void AAnimaConstructCharacter::BeginPlay()
{
    Super::BeginPlay();
    UpdateDynamicMaterialParameters();
}

void AAnimaConstructCharacter::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    if (RuntimeState.bIsDissolving)
    {
        // Smoothly fade out dynamic emissive pulse during dissolution
        if (DynamicAuraMaterial)
        {
            DynamicAuraMaterial->SetScalarParameterValue(TEXT("ResonanceIntensity"), 0.0f);
        }
        return;
    }

    // Dynamic resonance pulsing based on remaining resonance percentage
    if (DynamicAuraMaterial && RuntimeState.MaxResonance > 0.0f)
    {
        const float Ratio = FMath::Clamp(RuntimeState.CurrentResonance / RuntimeState.MaxResonance, 0.0f, 1.0f);
        DynamicAuraMaterial->SetScalarParameterValue(TEXT("ResonanceIntensity"), Ratio);
    }
}

void AAnimaConstructCharacter::InitializeFromMatrixFlask(const FAnimaMatrixFlask& InFlask, int32 PlayerSkillLevel)
{
    ConstructClass = InFlask.TargetClass;

    RuntimeState.ConstructGuid = InFlask.MatrixGuid.IsValid() ? InFlask.MatrixGuid : FGuid::NewGuid();
    RuntimeState.ConstructClass = ConstructClass;
    RuntimeState.CurrentResonance = InFlask.CurrentResonance;
    RuntimeState.MaxResonance = InFlask.MaxResonance;
    RuntimeState.EffectiveDecayRatePerSecond = InFlask.BaseUpkeepPerSecond;
    RuntimeState.CurrentOrder = EConstructCommandOrder::FollowAndGuard;
    RuntimeState.bIsDissolving = false;

    // Configure class-specific physics, capacities, and visual color palettes
    switch (ConstructClass)
    {
    case EAnimaConstructClass::VitreousGlasswareCarrier:
        BaseWalkSpeed = 420.0f;
        CarryingCapacityKg = 25.0f;
        VibrationStabilizationFactor = 1.0f; // 100% vibration-free, 0% drop or breakage risk
        PrimaryAuraColor = FLinearColor(0.2f, 0.7f, 0.9f, 1.0f);
        SecondaryAuraColor = FLinearColor(0.8f, 0.1f, 0.2f, 1.0f);
        break;

    case EAnimaConstructClass::CryoNixieCondenser:
        BaseWalkSpeed = 480.0f;
        CarryingCapacityKg = 10.0f;
        VibrationStabilizationFactor = 0.85f;
        ThermalCoolingRateKelvinPerSec = 75.0f; // Rapid endothermic heat absorption
        PrimaryAuraColor = FLinearColor(0.1f, 0.85f, 0.95f, 1.0f); // Teal Cryo frost
        SecondaryAuraColor = FLinearColor(0.9f, 0.95f, 1.0f, 1.0f);
        break;

    case EAnimaConstructClass::PyrosolSalamander:
        BaseWalkSpeed = 460.0f;
        CarryingCapacityKg = 12.0f;
        VibrationStabilizationFactor = 0.75f;
        ThermalHeatingRateKelvinPerSec = 85.0f; // Rapid pyrolysis blue heating
        PrimaryAuraColor = FLinearColor(0.05f, 0.40f, 1.0f, 1.0f); // Vivid Azure blue flame
        SecondaryAuraColor = FLinearColor(1.0f, 0.35f, 0.05f, 1.0f);
        break;

    case EAnimaConstructClass::GalvanicClockworkGolem:
        BaseWalkSpeed = 320.0f;
        CarryingCapacityKg = 120.0f; // Heavy apparatus cargo transport
        VibrationStabilizationFactor = 0.90f;
        PrimaryAuraColor = FLinearColor(0.95f, 0.75f, 0.1f, 1.0f); // Galvanic bronze spark
        SecondaryAuraColor = FLinearColor(0.1f, 0.1f, 0.15f, 1.0f);
        break;

    case EAnimaConstructClass::AlkahestEtchSwarm:
        BaseWalkSpeed = 580.0f;
        CarryingCapacityKg = 5.0f;
        VibrationStabilizationFactor = 0.5f;
        PrimaryAuraColor = FLinearColor(0.3f, 0.95f, 0.2f, 1.0f); // Acidic Alkahest green
        SecondaryAuraColor = FLinearColor(0.95f, 0.9f, 1.0f, 1.0f);
        break;

    case EAnimaConstructClass::AstralSpectralSkryer:
        BaseWalkSpeed = 540.0f;
        CarryingCapacityKg = 4.0f;
        VibrationStabilizationFactor = 0.95f;
        PrimaryAuraColor = FLinearColor(0.7f, 0.3f, 0.95f, 1.0f); // Astral Violet
        SecondaryAuraColor = FLinearColor(0.1f, 0.8f, 0.95f, 1.0f);
        break;

    case EAnimaConstructClass::FulminatingChimera:
        BaseWalkSpeed = 510.0f;
        CarryingCapacityKg = 30.0f;
        VibrationStabilizationFactor = 0.80f;
        PrimaryAuraColor = FLinearColor(1.0f, 0.4f, 0.05f, 1.0f); // Detonation flash
        SecondaryAuraColor = FLinearColor(0.85f, 0.05f, 0.15f, 1.0f);
        break;

    case EAnimaConstructClass::QuintessenceTitan:
        BaseWalkSpeed = 340.0f;
        CarryingCapacityKg = 200.0f; // Alchemical juggernaut
        VibrationStabilizationFactor = 0.99f;
        PrimaryAuraColor = FLinearColor(1.0f, 0.95f, 0.8f, 1.0f); // Pure Quintessence Opal
        SecondaryAuraColor = FLinearColor(0.05f, 0.4f, 1.0f, 1.0f);
        break;
    }

    if (GetCharacterMovement())
    {
        GetCharacterMovement()->MaxWalkSpeed = BaseWalkSpeed;
    }

    UpdateDynamicMaterialParameters();
}

void AAnimaConstructCharacter::SetCommandOrder(EConstructCommandOrder NewOrder)
{
    RuntimeState.CurrentOrder = NewOrder;

    switch (NewOrder)
    {
    case EConstructCommandOrder::FollowAndGuard:
        if (GetCharacterMovement()) GetCharacterMovement()->MaxWalkSpeed = BaseWalkSpeed;
        break;

    case EConstructCommandOrder::OffensivePerimeter:
        if (GetCharacterMovement()) GetCharacterMovement()->MaxWalkSpeed = BaseWalkSpeed * 1.25f;
        break;

    case EConstructCommandOrder::AssistChemicalReaction:
    case EConstructCommandOrder::TransportApparatus:
        // Slow down to ensure gentle apparatus handling
        if (GetCharacterMovement()) GetCharacterMovement()->MaxWalkSpeed = BaseWalkSpeed * 0.85f;
        break;

    case EConstructCommandOrder::DissolveAndCondense:
        ApplyResonanceDelta(-RuntimeState.CurrentResonance);
        break;
    }
}

float AAnimaConstructCharacter::AbsorbThermalEnergy(float SourceTemperatureKelvin, float TargetTemperatureKelvin, float DeltaSeconds)
{
    if (ConstructClass != EAnimaConstructClass::CryoNixieCondenser || SourceTemperatureKelvin <= TargetTemperatureKelvin)
    {
        return SourceTemperatureKelvin;
    }

    const float MaxCoolingDelta = ThermalCoolingRateKelvinPerSec * DeltaSeconds;
    const float NewTemp = FMath::FInterpConstantTo(SourceTemperatureKelvin, TargetTemperatureKelvin, DeltaSeconds, ThermalCoolingRateKelvinPerSec);
    return NewTemp;
}

float AAnimaConstructCharacter::ProvidePyrolysisHeat(float CurrentTemperatureKelvin, float TargetTemperatureKelvin, float DeltaSeconds)
{
    if (ConstructClass != EAnimaConstructClass::PyrosolSalamander || CurrentTemperatureKelvin >= TargetTemperatureKelvin)
    {
        return CurrentTemperatureKelvin;
    }

    const float NewTemp = FMath::FInterpConstantTo(CurrentTemperatureKelvin, TargetTemperatureKelvin, DeltaSeconds, ThermalHeatingRateKelvinPerSec);
    return NewTemp;
}

void AAnimaConstructCharacter::UpdateDynamicMaterialParameters()
{
    if (GetMesh())
    {
        if (!DynamicAuraMaterial)
        {
            DynamicAuraMaterial = GetMesh()->CreateAndSetMaterialInstanceDynamic(0);
        }

        if (DynamicAuraMaterial)
        {
            DynamicAuraMaterial->SetVectorParameterValue(TEXT("PrimaryAuraColor"), PrimaryAuraColor);
            DynamicAuraMaterial->SetVectorParameterValue(TEXT("SecondaryAuraColor"), SecondaryAuraColor);
            DynamicAuraMaterial->SetScalarParameterValue(TEXT("ResonanceIntensity"), 1.0f);
        }
    }
}

void AAnimaConstructCharacter::ApplyResonanceDelta(float DeltaResonance)
{
    RuntimeState.CurrentResonance += DeltaResonance;
    if (RuntimeState.CurrentResonance <= 0.0f)
    {
        RuntimeState.CurrentResonance = 0.0f;
        RuntimeState.bIsDissolving = true;
    }
}
