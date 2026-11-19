// Copyright (c) 2026 Mert Gövse. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Audio/LabAcousticsMetaSoundTypes.h"
#include "LabAcousticsMetaSoundSubsystem.generated.h"

/**
 * ULabAcousticsMetaSoundSubsystem
 * Subsystem managing procedural laboratory acoustics, glassware modal resonance,
 * reaction bubbling, and voice virtualization clamped to 32 concurrent voices.
 */
UCLASS()
class LABCRAFT_API ULabAcousticsMetaSoundSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;

    /** Registers a new audio event emitter */
    UFUNCTION(BlueprintCallable, Category = "Labcraft|Audio")
    bool RegisterAudioVoice(FName SourceTag, float Priority, float DistanceMeters, FGuid& OutVoiceGuid);

    /** Unregisters an audio event emitter upon playback completion */
    UFUNCTION(BlueprintCallable, Category = "Labcraft|Audio")
    bool UnregisterAudioVoice(const FGuid& VoiceGuid);

    /** Updates distance from listener for dynamic attenuation and virtualization */
    UFUNCTION(BlueprintCallable, Category = "Labcraft|Audio")
    bool UpdateVoiceDistance(const FGuid& VoiceGuid, float DistanceMeters);

    /** Returns count of physical audible voices executing DSP (capped at 32) */
    UFUNCTION(BlueprintPure, Category = "Labcraft|Audio")
    int32 GetActivePhysicalVoiceCount() const;

    /** Returns total count of tracked voices including virtualized */
    UFUNCTION(BlueprintPure, Category = "Labcraft|Audio")
    int32 GetTotalRegisteredVoiceCount() const { return ActiveVoices.Num(); }

    /** Checks whether a specific voice is currently virtualized (silent logic tracking) */
    UFUNCTION(BlueprintPure, Category = "Labcraft|Audio")
    bool IsVoiceVirtualized(const FGuid& VoiceGuid) const;

    /** Computes dynamic glassware modal resonant frequency */
    UFUNCTION(BlueprintPure, Category = "Labcraft|Audio")
    float ComputeGlasswareResonantFrequency(float DryFrequencyHz, float CapacityML, float CurrentFluidML) const;

    /** Computes reaction effervescence bubbling rate */
    UFUNCTION(BlueprintPure, Category = "Labcraft|Audio")
    float ComputeReactionBubblingRate(float GasEvolutionRate, float TempKelvin) const;

protected:
    UPROPERTY()
    TArray<FVirtualAudioVoice> ActiveVoices;

    void RefreshVoiceVirtualization();
};
