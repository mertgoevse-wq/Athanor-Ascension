// Copyright (c) 2026 Mert Gövse. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "VFX/NiagaraConstructVFXTypes.h"
#include "NiagaraConstructVFXComponent.generated.h"

class UNiagaraComponent;
class UNiagaraSystem;

/**
 * UNiagaraConstructVFXComponent
 * Manages Niagara GPU emitter systems for the Five Alchemical Primes.
 * Enforces global particle clamping (<= 50,000 particles globally),
 * dynamic distance LOD attenuation, and parameter binding.
 */
UCLASS(ClassGroup=(Labcraft), meta=(BlueprintSpawnableComponent))
class LABCRAFT_API UNiagaraConstructVFXComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UNiagaraConstructVFXComponent();

    virtual void BeginPlay() override;
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

    /** Initializes component with a specific construct class and VFX descriptor */
    UFUNCTION(BlueprintCallable, Category = "Labcraft|VFX")
    void InitializeVFXProfile(EAnimaConstructClass InConstructClass);

    /** Updates active particle emission based on distance to camera and global construct count */
    UFUNCTION(BlueprintCallable, Category = "Labcraft|VFX")
    void UpdateParticleBudget(int32 TotalActiveConstructs, float DistanceToObserverCentimeters);

    /** Queries effective spawn rate for a specific prime taking budgeting and LOD into account */
    UFUNCTION(BlueprintPure, Category = "Labcraft|VFX")
    float GetEffectiveSpawnRate(const FString& PrimeName) const;

    /** Gets the descriptor configuration */
    UFUNCTION(BlueprintPure, Category = "Labcraft|VFX")
    const FConstructVFXDescriptor& GetVFXDescriptor() const { return VFXDescriptor; }

    /** Computes total particles currently active across all emitters in this component */
    UFUNCTION(BlueprintPure, Category = "Labcraft|VFX")
    int32 GetEstimatedParticleCount() const;

    /** Global registry helper to clamp particle allocations across multiple summons */
    UFUNCTION(BlueprintCallable, Category = "Labcraft|VFX")
    static float CalculateGlobalScaleFactor(int32 ActiveConstructCount, float MaxBudget = 50000.0f);

protected:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Labcraft|VFX")
    FConstructVFXDescriptor VFXDescriptor;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Labcraft|VFX")
    float CurrentBudgetScaleFactor;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Labcraft|VFX")
    float CurrentLODMultiplier;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Labcraft|VFX")
    int32 CurrentActiveConstructs;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Labcraft|VFX")
    float CachedDistanceCentimeters;
};
