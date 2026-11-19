// Copyright (c) 2026 Mert Gövse. All Rights Reserved.

#include "VFX/NiagaraConstructVFXComponent.h"
#include "VFX/NiagaraConstructVFXTypes.h"

// =============================================================================
// FConstructVFXDescriptor Implementation
// =============================================================================

FConstructVFXDescriptor FConstructVFXDescriptor::CreateStandardFivePrimesDescriptor()
{
    FConstructVFXDescriptor Desc;
    Desc.GlobalParticleClampLimit = 50000.0f;

    // 1. Vulkanischer Azurschwefel (Blue-flame vortex, 2200 K)
    FPrimeEmitterProfile Azurschwefel;
    Azurschwefel.PrimeName = TEXT("Azurschwefel");
    Azurschwefel.PrimaryColor = FLinearColor(0.05f, 0.45f, 1.0f, 1.0f);     // Electric cobalt blue
    Azurschwefel.SecondaryColor = FLinearColor(0.0f, 0.9f, 0.95f, 1.0f);    // Cyan core
    Azurschwefel.MaxParticles = 12000;
    Azurschwefel.BaseSpawnRatePerSecond = 3500.0f;
    Azurschwefel.CurlNoiseScale = 220.0f;
    Azurschwefel.MinLifetimeSeconds = 0.3f;
    Azurschwefel.MaxLifetimeSeconds = 1.2f;
    Azurschwefel.ThermalBlackbodyTempKelvin = 2200.0f;
    Azurschwefel.bHasGravitationalFalloff = false;
    Desc.PrimeProfiles.Add(Azurschwefel.PrimeName, Azurschwefel);

    // 2. Rotes Quecksilber (Ferrofluidic droplets)
    FPrimeEmitterProfile Quecksilber;
    Quecksilber.PrimeName = TEXT("RotesQuecksilber");
    Quecksilber.PrimaryColor = FLinearColor(0.95f, 0.05f, 0.1f, 1.0f);     // Deep crimson cinnabar
    Quecksilber.SecondaryColor = FLinearColor(0.35f, 0.0f, 0.05f, 1.0f);    // Metallic dark specular
    Quecksilber.MaxParticles = 8000;
    Quecksilber.BaseSpawnRatePerSecond = 2000.0f;
    Quecksilber.CurlNoiseScale = 90.0f;
    Quecksilber.MinLifetimeSeconds = 0.5f;
    Quecksilber.MaxLifetimeSeconds = 2.0f;
    Quecksilber.ThermalBlackbodyTempKelvin = 450.0f;
    Quecksilber.bHasGravitationalFalloff = true;
    Desc.PrimeProfiles.Add(Quecksilber.PrimeName, Quecksilber);

    // 3. Astrales Vitriolsalz der Weisen (Hexagonal crystalline precipitation)
    FPrimeEmitterProfile Vitriolsalz;
    Vitriolsalz.PrimeName = TEXT("Vitriolsalz");
    Vitriolsalz.PrimaryColor = FLinearColor(0.1f, 0.95f, 0.4f, 1.0f);      // Emerald vitriol green
    Vitriolsalz.SecondaryColor = FLinearColor(0.85f, 1.0f, 0.9f, 1.0f);     // Salt facet highlight
    Vitriolsalz.MaxParticles = 6000;
    Vitriolsalz.BaseSpawnRatePerSecond = 1500.0f;
    Vitriolsalz.CurlNoiseScale = 45.0f;
    Vitriolsalz.MinLifetimeSeconds = 0.8f;
    Vitriolsalz.MaxLifetimeSeconds = 2.5f;
    Vitriolsalz.ThermalBlackbodyTempKelvin = 300.0f;
    Vitriolsalz.bHasGravitationalFalloff = true;
    Desc.PrimeProfiles.Add(Vitriolsalz.PrimeName, Vitriolsalz);

    // 4. Ätherischer Azoth (Quantum-phase aurora ribbons)
    FPrimeEmitterProfile Azoth;
    Azoth.PrimeName = TEXT("Azoth");
    Azoth.PrimaryColor = FLinearColor(0.7f, 0.2f, 0.95f, 1.0f);             // Ethereal violet
    Azoth.SecondaryColor = FLinearColor(0.95f, 0.85f, 1.0f, 1.0f);         // Prismatic white
    Azoth.MaxParticles = 10000;
    Azoth.BaseSpawnRatePerSecond = 2800.0f;
    Azoth.CurlNoiseScale = 310.0f;
    Azoth.MinLifetimeSeconds = 0.6f;
    Azoth.MaxLifetimeSeconds = 1.8f;
    Azoth.ThermalBlackbodyTempKelvin = 6000.0f;
    Azoth.bHasGravitationalFalloff = false;
    Desc.PrimeProfiles.Add(Azoth.PrimeName, Azoth);

    // 5. Terra Damnata (Heavy gravitational slag plumes)
    FPrimeEmitterProfile TerraDamnata;
    TerraDamnata.PrimeName = TEXT("TerraDamnata");
    TerraDamnata.PrimaryColor = FLinearColor(0.25f, 0.15f, 0.08f, 1.0f);    // Umber calcination earth
    TerraDamnata.SecondaryColor = FLinearColor(0.1f, 0.08f, 0.05f, 1.0f);   // Dense ash
    TerraDamnata.MaxParticles = 8000;
    TerraDamnata.BaseSpawnRatePerSecond = 1800.0f;
    TerraDamnata.CurlNoiseScale = 60.0f;
    TerraDamnata.MinLifetimeSeconds = 1.0f;
    TerraDamnata.MaxLifetimeSeconds = 3.2f;
    TerraDamnata.ThermalBlackbodyTempKelvin = 800.0f;
    TerraDamnata.bHasGravitationalFalloff = true;
    Desc.PrimeProfiles.Add(TerraDamnata.PrimeName, TerraDamnata);

    // Calculate sum of budgets
    Desc.TotalAllocatedBudget = 0;
    for (const auto& Pair : Desc.PrimeProfiles)
    {
        Desc.TotalAllocatedBudget += Pair.Value.MaxParticles;
    }

    return Desc;
}

bool FConstructVFXDescriptor::ValidateParticleBudgets(FString& OutErrorMessage) const
{
    int32 SumParticles = 0;
    for (const auto& Pair : PrimeProfiles)
    {
        const FPrimeEmitterProfile& Profile = Pair.Value;
        if (Profile.MaxParticles <= 0)
        {
            OutErrorMessage = FString::Printf(TEXT("Prime '%s' has non-positive particle limit: %d"), *Pair.Key, Profile.MaxParticles);
            return false;
        }
        if (Profile.MinLifetimeSeconds <= 0.0f || Profile.MaxLifetimeSeconds < Profile.MinLifetimeSeconds)
        {
            OutErrorMessage = FString::Printf(TEXT("Prime '%s' has invalid lifetime bounds: [%.2f, %.2f]"), *Pair.Key, Profile.MinLifetimeSeconds, Profile.MaxLifetimeSeconds);
            return false;
        }
        SumParticles += Profile.MaxParticles;
    }

    if (SumParticles > GlobalParticleClampLimit)
    {
        OutErrorMessage = FString::Printf(TEXT("Total descriptor particle budget %d exceeds safety clamp limit %f"), SumParticles, GlobalParticleClampLimit);
        return false;
    }

    return true;
}

float FConstructVFXDescriptor::ComputeDistanceLODMultiplier(float DistanceCentimeters)
{
    // Distance thresholds:
    // <= 25.0m (2500 cm): Full quality (1.0)
    // 25.0m to 50.0m (2500 - 5000 cm): 50% spawn rate (0.50)
    // > 50.0m (5000 cm): Low frequency billboard impostors (0.15)
    if (DistanceCentimeters <= 2500.0f)
    {
        return 1.0f;
    }
    else if (DistanceCentimeters <= 5000.0f)
    {
        float Alpha = (DistanceCentimeters - 2500.0f) / 2500.0f;
        return FMath::Lerp(1.0f, 0.50f, Alpha);
    }
    else
    {
        return 0.15f;
    }
}

// =============================================================================
// UNiagaraConstructVFXComponent Implementation
// =============================================================================

UNiagaraConstructVFXComponent::UNiagaraConstructVFXComponent()
    : CurrentBudgetScaleFactor(1.0f)
    , CurrentLODMultiplier(1.0f)
    , CurrentActiveConstructs(1)
    , CachedDistanceCentimeters(500.0f)
{
    PrimaryComponentTick.bCanEverTick = true;
    VFXDescriptor = FConstructVFXDescriptor::CreateStandardFivePrimesDescriptor();
}

void UNiagaraConstructVFXComponent::BeginPlay()
{
    Super::BeginPlay();
    UpdateParticleBudget(1, 500.0f);
}

void UNiagaraConstructVFXComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
}

void UNiagaraConstructVFXComponent::InitializeVFXProfile(EAnimaConstructClass InConstructClass)
{
    VFXDescriptor = FConstructVFXDescriptor::CreateStandardFivePrimesDescriptor();
    VFXDescriptor.ConstructClass = InConstructClass;
    UpdateParticleBudget(CurrentActiveConstructs, CachedDistanceCentimeters);
}

void UNiagaraConstructVFXComponent::UpdateParticleBudget(int32 TotalActiveConstructs, float DistanceToObserverCentimeters)
{
    CurrentActiveConstructs = FMath::Max(1, TotalActiveConstructs);
    CachedDistanceCentimeters = FMath::Max(0.0f, DistanceToObserverCentimeters);

    CurrentBudgetScaleFactor = CalculateGlobalScaleFactor(CurrentActiveConstructs, VFXDescriptor.GlobalParticleClampLimit);
    CurrentLODMultiplier = FConstructVFXDescriptor::ComputeDistanceLODMultiplier(CachedDistanceCentimeters);
}

float UNiagaraConstructVFXComponent::GetEffectiveSpawnRate(const FString& PrimeName) const
{
    if (const FPrimeEmitterProfile* Profile = VFXDescriptor.PrimeProfiles.Find(PrimeName))
    {
        return Profile->BaseSpawnRatePerSecond * CurrentBudgetScaleFactor * CurrentLODMultiplier;
    }
    return 0.0f;
}

int32 UNiagaraConstructVFXComponent::GetEstimatedParticleCount() const
{
    float TotalParticles = 0.0f;
    for (const auto& Pair : VFXDescriptor.PrimeProfiles)
    {
        TotalParticles += static_cast<float>(Pair.Value.MaxParticles);
    }
    return FMath::RoundToInt(TotalParticles * CurrentBudgetScaleFactor * CurrentLODMultiplier);
}

float UNiagaraConstructVFXComponent::CalculateGlobalScaleFactor(int32 ActiveConstructCount, float MaxBudget)
{
    if (ActiveConstructCount <= 1)
    {
        return 1.0f;
    }

    // Single construct total base budget is 44,000 particles
    const float SingleConstructBudget = 44000.0f;
    const float TotalDemand = static_cast<float>(ActiveConstructCount) * SingleConstructBudget;

    if (TotalDemand > MaxBudget)
    {
        return MaxBudget / TotalDemand;
    }

    return 1.0f;
}
