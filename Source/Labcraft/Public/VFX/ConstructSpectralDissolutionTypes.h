// Copyright (c) 2026 Mert Gövse. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Spagyric/SpagyricSummoningTypes.h"
#include "ConstructSpectralDissolutionTypes.generated.h"

/**
 * Encapsulates timeline state and parameters for 3D procedural construct dissolution
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FConstructDissolutionState
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|VFX|Dissolution")
    bool bIsDissolving;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|VFX|Dissolution")
    bool bIsComplete;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|VFX|Dissolution")
    float ElapsedTimeSeconds;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|VFX|Dissolution")
    float TotalDurationSeconds;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|VFX|Dissolution")
    float DissolutionProgress;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|VFX|Dissolution")
    float EmissiveEdgeWidth;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|VFX|Dissolution")
    float EmissiveIntensityCandela;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|VFX|Dissolution")
    FLinearColor EmissiveBurnColor;

    FConstructDissolutionState()
        : bIsDissolving(false)
        , bIsComplete(false)
        , ElapsedTimeSeconds(0.0f)
        , TotalDurationSeconds(1.5f)
        , DissolutionProgress(0.0f)
        , EmissiveEdgeWidth(0.08f)
        , EmissiveIntensityCandela(5000.0f)
        , EmissiveBurnColor(FLinearColor(0.1f, 0.6f, 1.0f, 1.0f))
    {
    }

    /** Initiates dissolution timeline */
    void StartDissolution(float InDuration = 1.5f, const FLinearColor& InBurnColor = FLinearColor(0.1f, 0.6f, 1.0f, 1.0f))
    {
        bIsDissolving = true;
        bIsComplete = false;
        ElapsedTimeSeconds = 0.0f;
        TotalDurationSeconds = FMath::Max(0.01f, InDuration);
        DissolutionProgress = 0.0f;
        EmissiveBurnColor = InBurnColor;
    }

    /** Advances timeline by DeltaTime and computes smoothed normalized progress */
    bool TickDissolution(float DeltaTime)
    {
        if (!bIsDissolving || bIsComplete)
        {
            return bIsComplete;
        }

        ElapsedTimeSeconds += DeltaTime;
        float Normalized = FMath::Clamp(ElapsedTimeSeconds / TotalDurationSeconds, 0.0f, 1.0f);

        // Smoothstep interpolation for organic dissolution feel: 3x^2 - 2x^3
        DissolutionProgress = Normalized * Normalized * (3.0f - 2.0f * Normalized);

        if (ElapsedTimeSeconds >= TotalDurationSeconds)
        {
            DissolutionProgress = 1.0f;
            bIsComplete = true;
            bIsDissolving = false;
        }

        return bIsComplete;
    }
};

/**
 * Optical thin-film spectral parameters for opalescent construct shading
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FSpectralShadingParameters
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|VFX|Spectral")
    float ThinFilmThicknessNanometers;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|VFX|Spectral")
    float FilmRefractiveIndex;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|VFX|Spectral")
    float IridescenceIntensity;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|VFX|Spectral")
    float BaseFresnelReflectance;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|VFX|Spectral")
    FLinearColor DominantSpectralHue;

    FSpectralShadingParameters()
        : ThinFilmThicknessNanometers(380.0f)
        , FilmRefractiveIndex(1.35f)
        , IridescenceIntensity(0.75f)
        , BaseFresnelReflectance(0.04f)
        , DominantSpectralHue(FLinearColor(0.3f, 0.7f, 1.0f, 1.0f))
    {
    }

    /** Computes wavelength-shifted optical interference color based on incident angle */
    FLinearColor EvaluateSpectralInterference(float CosTheta, float ResonanceRatio = 1.0f) const
    {
        // 2 * n * d * cos(theta_t) phase difference approximation
        float EffectiveThickness = ThinFilmThicknessNanometers * (1.0f + 0.2f * (1.0f - ResonanceRatio));
        float PhaseShift = (EffectiveThickness / 500.0f) * (1.0f - CosTheta * 0.4f);

        float R = FMath::Clamp(FMath::Sin(PhaseShift * 2.0f * PI) * 0.5f + 0.5f, 0.0f, 1.0f);
        float G = FMath::Clamp(FMath::Sin((PhaseShift + 0.33f) * 2.0f * PI) * 0.5f + 0.5f, 0.0f, 1.0f);
        float B = FMath::Clamp(FMath::Sin((PhaseShift + 0.67f) * 2.0f * PI) * 0.5f + 0.5f, 0.0f, 1.0f);

        FLinearColor Interference(R, G, B, 1.0f);
        return FLinearColor::LerpUsingHSV(DominantSpectralHue, Interference, IridescenceIntensity * ResonanceRatio);
    }
};

/**
 * Pre-allocated pool of Dynamic Material Instances for zero-GC construct instantiation
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FConstructMaterialPool
{
    GENERATED_BODY()

    UPROPERTY()
    int32 MaxPooledInstances;

    UPROPERTY()
    int32 ActiveInUseCount;

    UPROPERTY()
    int32 PeakAllocationCount;

    FConstructMaterialPool()
        : MaxPooledInstances(16)
        , ActiveInUseCount(0)
        , PeakAllocationCount(0)
    {
    }

    void InitializePool(int32 PoolSize = 16)
    {
        MaxPooledInstances = PoolSize;
        ActiveInUseCount = 0;
        PeakAllocationCount = 0;
    }

    /** Simulates acquiring a pooled material instance */
    bool AcquireInstanceIndex(int32& OutInstanceId)
    {
        if (ActiveInUseCount < MaxPooledInstances)
        {
            OutInstanceId = ActiveInUseCount;
            ActiveInUseCount++;
            PeakAllocationCount = FMath::Max(PeakAllocationCount, ActiveInUseCount);
            return true;
        }
        return false;
    }

    /** Releases an acquired instance back to pool */
    bool ReleaseInstanceIndex(int32 InstanceId)
    {
        if (ActiveInUseCount > 0)
        {
            ActiveInUseCount--;
            return true;
        }
        return false;
    }
};
