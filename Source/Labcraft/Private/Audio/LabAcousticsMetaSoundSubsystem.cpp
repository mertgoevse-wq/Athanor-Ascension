// Copyright (c) 2026 Mert Gövse. All Rights Reserved.

#include "Audio/LabAcousticsMetaSoundSubsystem.h"

// =============================================================================
// FMetaSoundLabAcoustics Implementation
// =============================================================================

void FMetaSoundLabAcoustics::VirtualizeVoices(TArray<FVirtualAudioVoice>& InOutVoices, int32 MaxVoices)
{
    if (InOutVoices.Num() <= MaxVoices)
    {
        for (FVirtualAudioVoice& Voice : InOutVoices)
        {
            Voice.bIsVirtualized = false;
        }
        return;
    }

    // Sort voices by perceptual importance: Higher priority and closer distance wins
    // Priority score: Priority / (1.0 + 0.05 * Distance)
    InOutVoices.Sort([](const FVirtualAudioVoice& A, const FVirtualAudioVoice& B) {
        float ScoreA = A.Priority / (1.0f + 0.05f * A.DistanceToListenerMeters);
        float ScoreB = B.Priority / (1.0f + 0.05f * B.DistanceToListenerMeters);
        return ScoreA > ScoreB;
    });

    for (int32 Index = 0; Index < InOutVoices.Num(); ++Index)
    {
        InOutVoices[Index].bIsVirtualized = (Index >= MaxVoices);
    }
}

// =============================================================================
// ULabAcousticsMetaSoundSubsystem Implementation
// =============================================================================

void ULabAcousticsMetaSoundSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    ActiveVoices.Empty();
}

void ULabAcousticsMetaSoundSubsystem::Deinitialize()
{
    ActiveVoices.Empty();
    Super::Deinitialize();
}

bool ULabAcousticsMetaSoundSubsystem::RegisterAudioVoice(FName SourceTag, float Priority, float DistanceMeters, FGuid& OutVoiceGuid)
{
    FVirtualAudioVoice NewVoice;
    NewVoice.VoiceGuid = FGuid::NewGuid();
    NewVoice.SoundSourceTag = SourceTag;
    NewVoice.Priority = FMath::Max(0.01f, Priority);
    NewVoice.DistanceToListenerMeters = FMath::Max(0.0f, DistanceMeters);
    NewVoice.bIsVirtualized = false;

    ActiveVoices.Add(NewVoice);
    RefreshVoiceVirtualization();

    OutVoiceGuid = NewVoice.VoiceGuid;
    return true;
}

bool ULabAcousticsMetaSoundSubsystem::UnregisterAudioVoice(const FGuid& VoiceGuid)
{
    int32 Removed = ActiveVoices.RemoveAll([&VoiceGuid](const FVirtualAudioVoice& V) {
        return V.VoiceGuid == VoiceGuid;
    });

    if (Removed > 0)
    {
        RefreshVoiceVirtualization();
        return true;
    }
    return false;
}

bool ULabAcousticsMetaSoundSubsystem::UpdateVoiceDistance(const FGuid& VoiceGuid, float DistanceMeters)
{
    for (FVirtualAudioVoice& Voice : ActiveVoices)
    {
        if (Voice.VoiceGuid == VoiceGuid)
        {
            Voice.DistanceToListenerMeters = FMath::Max(0.0f, DistanceMeters);
            RefreshVoiceVirtualization();
            return true;
        }
    }
    return false;
}

int32 ULabAcousticsMetaSoundSubsystem::GetActivePhysicalVoiceCount() const
{
    int32 Count = 0;
    for (const FVirtualAudioVoice& Voice : ActiveVoices)
    {
        if (!Voice.bIsVirtualized)
        {
            Count++;
        }
    }
    return Count;
}

bool ULabAcousticsMetaSoundSubsystem::IsVoiceVirtualized(const FGuid& VoiceGuid) const
{
    for (const FVirtualAudioVoice& Voice : ActiveVoices)
    {
        if (Voice.VoiceGuid == VoiceGuid)
        {
            return Voice.bIsVirtualized;
        }
    }
    return false;
}

float ULabAcousticsMetaSoundSubsystem::ComputeGlasswareResonantFrequency(float DryFrequencyHz, float CapacityML, float CurrentFluidML) const
{
    FGlasswareAcousticParameters Params;
    Params.DryResonantFrequencyHz = DryFrequencyHz;
    Params.CapacityVolumeML = CapacityML;
    Params.CurrentFluidVolumeML = CurrentFluidML;
    return Params.CalculateResonantFrequency();
}

float ULabAcousticsMetaSoundSubsystem::ComputeReactionBubblingRate(float GasEvolutionRate, float TempKelvin) const
{
    FReactionAcousticParameters Params;
    Params.GasEvolutionRateMolesPerSec = GasEvolutionRate;
    Params.TemperatureKelvin = TempKelvin;
    return Params.ComputeBubblingRateHz();
}

void ULabAcousticsMetaSoundSubsystem::RefreshVoiceVirtualization()
{
    FMetaSoundLabAcoustics::VirtualizeVoices(ActiveVoices, FMetaSoundLabAcoustics::MAX_PHYSICAL_VOICES);
}
