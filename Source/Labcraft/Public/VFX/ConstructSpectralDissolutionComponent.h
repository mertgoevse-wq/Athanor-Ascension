// Copyright (c) 2026 Mert Gövse. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "VFX/ConstructSpectralDissolutionTypes.h"
#include "ConstructSpectralDissolutionComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnConstructDissolutionCompletedSignature, AActor*, DissolvedActor);

/**
 * UConstructSpectralDissolutionComponent
 * Controls the opalescent thin-film optical interference shading and
 * 3D procedural temporal dither dissolution for alchemical constructs.
 */
UCLASS(ClassGroup=(Labcraft), meta=(BlueprintSpawnableComponent))
class LABCRAFT_API UConstructSpectralDissolutionComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UConstructSpectralDissolutionComponent();

    virtual void BeginPlay() override;
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

    /** Triggers 1.5-second organic procedural dissolution when Anima Resonance depletes */
    UFUNCTION(BlueprintCallable, Category = "Labcraft|VFX|Dissolution")
    void TriggerDissolution(float DurationSeconds = 1.5f, FLinearColor BurnColor = FLinearColor(0.1f, 0.6f, 1.0f, 1.0f));

    /** Updates spectral shading based on active resonance ratio */
    UFUNCTION(BlueprintCallable, Category = "Labcraft|VFX|Spectral")
    void UpdateResonanceShading(float CurrentResonance, float MaxResonance);

    /** Queries active dissolution state */
    UFUNCTION(BlueprintPure, Category = "Labcraft|VFX|Dissolution")
    const FConstructDissolutionState& GetDissolutionState() const { return DissolutionState; }

    /** Queries active spectral shading parameters */
    UFUNCTION(BlueprintPure, Category = "Labcraft|VFX|Spectral")
    const FSpectralShadingParameters& GetSpectralParameters() const { return SpectralParameters; }

    /** Delegate fired upon completion of dissolution prior to destruction */
    UPROPERTY(BlueprintAssignable, Category = "Labcraft|VFX|Dissolution")
    FOnConstructDissolutionCompletedSignature OnDissolutionCompleted;

    /** Static helper to evaluate normalized dissolution timeline progress */
    UFUNCTION(BlueprintPure, Category = "Labcraft|VFX|Dissolution")
    static float EvaluateSmoothDissolutionProgress(float ElapsedTime, float TotalDuration);

protected:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Labcraft|VFX|Dissolution")
    FConstructDissolutionState DissolutionState;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|VFX|Spectral")
    FSpectralShadingParameters SpectralParameters;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Labcraft|VFX|Spectral")
    float CurrentResonanceRatio;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|VFX|Dissolution")
    bool bAutoDestroyOwnerOnComplete;
};
