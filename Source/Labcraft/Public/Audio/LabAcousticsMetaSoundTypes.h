// Copyright (c) 2026 Mert Gövse. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "LabAcousticsMetaSoundTypes.generated.h"

/**
 * Procedural parameters for modal glassware acoustic resonance
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FGlasswareAcousticParameters
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|Audio|Glassware")
    float DryResonantFrequencyHz;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|Audio|Glassware")
    float CapacityVolumeML;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|Audio|Glassware")
    float CurrentFluidVolumeML;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|Audio|Glassware")
    float FluidViscosityCentipoise;

    FGlasswareAcousticParameters()
        : DryResonantFrequencyHz(1200.0f)
        , CapacityVolumeML(500.0f)
        , CurrentFluidVolumeML(0.0f)
        , FluidViscosityCentipoise(1.0f)
    {
    }

    /**
     * Calculates fundamental modal resonance frequency f_0 as liquid fills the vessel.
     * Calibrated to ASTM 500 mL borosilicate flasks:
     * f(0) = 1200 Hz, f(250) = 850 Hz, f(500) = 620 Hz
     */
    float CalculateResonantFrequency() const
    {
        if (CapacityVolumeML <= 0.0f)
        {
            return DryResonantFrequencyHz;
        }

        float x = FMath::Clamp(CurrentFluidVolumeML / CapacityVolumeML, 0.0f, 1.0f);
        // Quadratic polynomial derivation matching modal mass participation:
        // f(x) = f_dry * (1.0 - 0.683333 * x + 0.20 * x^2)
        float Factor = 1.0f - (0.6833333f * x) + (0.20f * x * x);
        return DryResonantFrequencyHz * Factor;
    }
};

/**
 * Reaction acoustic parameters driving bubbling, effervescence, and exotherm boiling
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FReactionAcousticParameters
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|Audio|Reaction")
    float GasEvolutionRateMolesPerSec;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|Audio|Reaction")
    float TemperatureKelvin;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|Audio|Reaction")
    float EnthalpyDeltaKiloJoules;

    FReactionAcousticParameters()
        : GasEvolutionRateMolesPerSec(0.0f)
        , TemperatureKelvin(298.15f)
        , EnthalpyDeltaKiloJoules(0.0f)
    {
    }

    /** Computes bubble generation frequency (bubbles/sec) */
    float ComputeBubblingRateHz() const
    {
        float TempFactor = TemperatureKelvin / 298.15f;
        return FMath::Clamp(GasEvolutionRateMolesPerSec * 500.0f * TempFactor, 0.0f, 120.0f);
    }
};

/**
 * Audio voice descriptor for concurrency virtualization
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FVirtualAudioVoice
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|Audio|Voice")
    FGuid VoiceGuid;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|Audio|Voice")
    FName SoundSourceTag;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|Audio|Voice")
    float Priority;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|Audio|Voice")
    float DistanceToListenerMeters;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|Audio|Voice")
    bool bIsVirtualized;

    FVirtualAudioVoice()
        : VoiceGuid(FGuid::NewGuid())
        , SoundSourceTag(NAME_None)
        , Priority(1.0f)
        , DistanceToListenerMeters(0.0f)
        , bIsVirtualized(false)
    {
    }
};

/**
 * Pure C++ acoustics math and voice budget evaluator
 */
class LABCRAFT_API FMetaSoundLabAcoustics
{
public:
    static const int32 MAX_PHYSICAL_VOICES = 32;

    /** Evaluates voice virtualization across a set of active audio emitters */
    static void VirtualizeVoices(TArray<FVirtualAudioVoice>& InOutVoices, int32 MaxVoices = MAX_PHYSICAL_VOICES);
};
