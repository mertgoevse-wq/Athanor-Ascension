// Copyright (c) 2026 Mert Gövse. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Spagyric/SpagyricSummoningTypes.h"
#include "NiagaraConstructVFXTypes.generated.h"

/**
 * Optical and physical emission configuration for an Elemental Prime Niagara system
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FPrimeEmitterProfile
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|VFX")
    FString PrimeName;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|VFX")
    FLinearColor PrimaryColor;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|VFX")
    FLinearColor SecondaryColor;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|VFX")
    int32 MaxParticles;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|VFX")
    float BaseSpawnRatePerSecond;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|VFX")
    float CurlNoiseScale;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|VFX")
    float MinLifetimeSeconds;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|VFX")
    float MaxLifetimeSeconds;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|VFX")
    float ThermalBlackbodyTempKelvin;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|VFX")
    bool bHasGravitationalFalloff;

    FPrimeEmitterProfile()
        : PrimeName(TEXT("StandardPrime"))
        , PrimaryColor(FLinearColor(0.2f, 0.5f, 1.0f, 1.0f))
        , SecondaryColor(FLinearColor(0.1f, 0.2f, 0.6f, 1.0f))
        , MaxParticles(10000)
        , BaseSpawnRatePerSecond(2500.0f)
        , CurlNoiseScale(150.0f)
        , MinLifetimeSeconds(0.4f)
        , MaxLifetimeSeconds(1.8f)
        , ThermalBlackbodyTempKelvin(1200.0f)
        , bHasGravitationalFalloff(false)
    {
    }
};

/**
 * Complete visual descriptor for Spagyric Constructs managing multi-prime blending
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FConstructVFXDescriptor
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|VFX")
    EAnimaConstructClass ConstructClass;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|VFX")
    TMap<FString, FPrimeEmitterProfile> PrimeProfiles;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|VFX")
    int32 TotalAllocatedBudget;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|VFX")
    float GlobalParticleClampLimit;

    FConstructVFXDescriptor()
        : ConstructClass(EAnimaConstructClass::VitreousGlasswareCarrier)
        , TotalAllocatedBudget(0)
        , GlobalParticleClampLimit(50000.0f)
    {
    }

    /** Creates and validates the standard 5-prime elemental profile suite */
    static FConstructVFXDescriptor CreateStandardFivePrimesDescriptor();

    /** Validates that profile settings do not violate hardware safety budgets */
    bool ValidateParticleBudgets(FString& OutErrorMessage) const;

    /** Computes distance-attenuated particle spawn rate multiplier */
    static float ComputeDistanceLODMultiplier(float DistanceCentimeters);
};
