// Copyright (c) 2026 Mert Gövse. All Rights Reserved.

#include "VFX/ConstructSpectralDissolutionComponent.h"
#include "GameFramework/Actor.h"

UConstructSpectralDissolutionComponent::UConstructSpectralDissolutionComponent()
    : CurrentResonanceRatio(1.0f)
    , bAutoDestroyOwnerOnComplete(true)
{
    PrimaryComponentTick.bCanEverTick = true;
}

void UConstructSpectralDissolutionComponent::BeginPlay()
{
    Super::BeginPlay();
}

void UConstructSpectralDissolutionComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

    if (DissolutionState.bIsDissolving)
    {
        bool bFinished = DissolutionState.TickDissolution(DeltaTime);
        if (bFinished)
        {
            OnDissolutionCompleted.Broadcast(GetOwner());

            if (bAutoDestroyOwnerOnComplete && GetOwner())
            {
                GetOwner()->Destroy();
            }
        }
    }
}

void UConstructSpectralDissolutionComponent::TriggerDissolution(float DurationSeconds, FLinearColor BurnColor)
{
    DissolutionState.StartDissolution(DurationSeconds, BurnColor);
}

void UConstructSpectralDissolutionComponent::UpdateResonanceShading(float CurrentResonance, float MaxResonance)
{
    if (MaxResonance > 0.0f)
    {
        CurrentResonanceRatio = FMath::Clamp(CurrentResonance / MaxResonance, 0.0f, 1.0f);
    }
    else
    {
        CurrentResonanceRatio = 0.0f;
    }

    // If resonance hits zero and construct is not already dissolving, begin dissolution automatically
    if (CurrentResonanceRatio <= 0.0f && !DissolutionState.bIsDissolving && !DissolutionState.bIsComplete)
    {
        TriggerDissolution(1.5f, SpectralParameters.DominantSpectralHue);
    }
}

float UConstructSpectralDissolutionComponent::EvaluateSmoothDissolutionProgress(float ElapsedTime, float TotalDuration)
{
    if (TotalDuration <= 0.0f)
    {
        return 1.0f;
    }
    float N = FMath::Clamp(ElapsedTime / TotalDuration, 0.0f, 1.0f);
    return N * N * (3.0f - 2.0f * N);
}
