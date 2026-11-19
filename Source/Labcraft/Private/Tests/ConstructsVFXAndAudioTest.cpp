// Copyright (c) 2026 Mert Gövse. All Rights Reserved.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "VFX/NiagaraConstructVFXTypes.h"
#include "VFX/NiagaraConstructVFXComponent.h"
#include "VFX/ConstructSpectralDissolutionTypes.h"
#include "VFX/ConstructSpectralDissolutionComponent.h"
#include "Audio/LabAcousticsMetaSoundTypes.h"
#include "Audio/LabAcousticsMetaSoundSubsystem.h"

#if WITH_DEV_AUTOMATION_TESTS

// =============================================================================
// Story 007-1 Test 1: Niagara VFX Descriptor Validation Test
// =============================================================================
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNiagaraVFXDescriptorValidationTest,
    "Labcraft.VFX.NiagaraDescriptorValidation",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FNiagaraVFXDescriptorValidationTest::RunTest(const FString& Parameters)
{
    FConstructVFXDescriptor Desc = FConstructVFXDescriptor::CreateStandardFivePrimesDescriptor();

    // Verify all 5 primes exist in profile
    TestTrue(TEXT("Contains Azurschwefel"), Desc.PrimeProfiles.Contains(TEXT("Azurschwefel")));
    TestTrue(TEXT("Contains RotesQuecksilber"), Desc.PrimeProfiles.Contains(TEXT("RotesQuecksilber")));
    TestTrue(TEXT("Contains Vitriolsalz"), Desc.PrimeProfiles.Contains(TEXT("Vitriolsalz")));
    TestTrue(TEXT("Contains Azoth"), Desc.PrimeProfiles.Contains(TEXT("Azoth")));
    TestTrue(TEXT("Contains TerraDamnata"), Desc.PrimeProfiles.Contains(TEXT("TerraDamnata")));

    // Verify individual particle limits
    TestEqual(TEXT("Azurschwefel max particles"), Desc.PrimeProfiles[TEXT("Azurschwefel")].MaxParticles, 12000);
    TestEqual(TEXT("Quecksilber max particles"), Desc.PrimeProfiles[TEXT("RotesQuecksilber")].MaxParticles, 8000);
    TestEqual(TEXT("Vitriolsalz max particles"), Desc.PrimeProfiles[TEXT("Vitriolsalz")].MaxParticles, 6000);
    TestEqual(TEXT("Azoth max particles"), Desc.PrimeProfiles[TEXT("Azoth")].MaxParticles, 10000);
    TestEqual(TEXT("TerraDamnata max particles"), Desc.PrimeProfiles[TEXT("TerraDamnata")].MaxParticles, 8000);

    // Verify total budget is 44,000 (< 50,000)
    TestEqual(TEXT("Total allocated budget"), Desc.TotalAllocatedBudget, 44000);
    TestTrue(TEXT("Total budget is strictly within 50,000 limit"), Desc.TotalAllocatedBudget <= 50000);

    FString ErrorMsg;
    TestTrue(TEXT("Descriptor passes budget validation"), Desc.ValidateParticleBudgets(ErrorMsg));

    // Test rejection of invalid profile with negative particles
    FConstructVFXDescriptor BadDesc = Desc;
    BadDesc.PrimeProfiles[TEXT("Azurschwefel")].MaxParticles = -500;
    TestFalse(TEXT("Negative particle limit fails validation"), BadDesc.ValidateParticleBudgets(ErrorMsg));
    TestTrue(TEXT("Error message populated"), ErrorMsg.Len() > 0);

    return true;
}

// =============================================================================
// Story 007-1 Test 2: Niagara Particle Budget & Distance LOD Scaling Test
// =============================================================================
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNiagaraParticleBudgetScalingTest,
    "Labcraft.VFX.NiagaraParticleBudgetScaling",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FNiagaraParticleBudgetScalingTest::RunTest(const FString& Parameters)
{
    // Test Distance LOD multipliers:
    // <= 25m: 1.0
    float LOD_Close = FConstructVFXDescriptor::ComputeDistanceLODMultiplier(1000.0f); // 10m
    TestEqual(TEXT("10m LOD multiplier is 1.0"), LOD_Close, 1.0f);

    // 37.5m (midpoint between 25m and 50m): 0.75
    float LOD_Mid = FConstructVFXDescriptor::ComputeDistanceLODMultiplier(3750.0f);
    TestNearlyEqual(TEXT("37.5m LOD multiplier is 0.75"), LOD_Mid, 0.75f, 0.01f);

    // 60m (> 50m): 0.15 (low frequency billboard)
    float LOD_Far = FConstructVFXDescriptor::ComputeDistanceLODMultiplier(6000.0f);
    TestEqual(TEXT("60m LOD multiplier is 0.15"), LOD_Far, 0.15f);

    // Test multi-construct global budget scaling
    // Single construct: scale factor is 1.0
    float Scale1 = UNiagaraConstructVFXComponent::CalculateGlobalScaleFactor(1, 50000.0f);
    TestEqual(TEXT("Single construct has scale factor 1.0"), Scale1, 1.0f);

    // 6 active constructs: 6 * 44,000 = 264,000 demand vs 50,000 cap
    float Scale6 = UNiagaraConstructVFXComponent::CalculateGlobalScaleFactor(6, 50000.0f);
    float ExpectedScale6 = 50000.0f / 264000.0f;
    TestNearlyEqual(TEXT("6 active constructs scaled gracefully to 50k cap"), Scale6, ExpectedScale6, 0.001f);

    // Verify UNiagaraConstructVFXComponent integrates these scaling factors
    UNiagaraConstructVFXComponent* Component = NewObject<UNiagaraConstructVFXComponent>();
    Component->UpdateParticleBudget(6, 1000.0f); // 6 constructs, close distance (10m)
    int32 EstimatedParticles = Component->GetEstimatedParticleCount();
    TestTrue(TEXT("Single entity particle allocation under 6 summons is clamped"), EstimatedParticles <= 8500);

    return true;
}

// =============================================================================
// Story 007-2 Test 1: Construct Dissolution Timeline Test
// =============================================================================
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FConstructDissolutionTimelineTest,
    "Labcraft.VFX.ConstructDissolutionTimeline",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FConstructDissolutionTimelineTest::RunTest(const FString& Parameters)
{
    FConstructDissolutionState State;
    State.StartDissolution(1.5f, FLinearColor(0.2f, 0.8f, 1.0f, 1.0f));

    TestTrue(TEXT("State is dissolving"), State.bIsDissolving);
    TestFalse(TEXT("State is not yet complete"), State.bIsComplete);
    TestEqual(TEXT("Initial progress is 0.0"), State.DissolutionProgress, 0.0f);

    // Advance by 0.75 seconds (50% elapsed)
    State.TickDissolution(0.75f);
    TestNearlyEqual(TEXT("At 0.75s, progress is 0.50 via smoothstep"), State.DissolutionProgress, 0.50f, 0.01f);
    TestFalse(TEXT("Still incomplete at 0.75s"), State.bIsComplete);

    // Advance by another 0.75 seconds (1.5s total elapsed)
    bool bDone = State.TickDissolution(0.75f);
    TestTrue(TEXT("Returns true on completion"), bDone);
    TestTrue(TEXT("State marked complete"), State.bIsComplete);
    TestFalse(TEXT("State no longer dissolving"), State.bIsDissolving);
    TestEqual(TEXT("Final progress is 1.0"), State.DissolutionProgress, 1.0f);

    return true;
}

// =============================================================================
// Story 007-2 Test 2: Construct Material Pool Allocation Test
// =============================================================================
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FConstructMaterialPoolAllocationTest,
    "Labcraft.VFX.ConstructMaterialPoolAllocation",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FConstructMaterialPoolAllocationTest::RunTest(const FString& Parameters)
{
    FConstructMaterialPool Pool;
    Pool.InitializePool(16);

    TestEqual(TEXT("Initial active count is 0"), Pool.ActiveInUseCount, 0);

    // Acquire 16 instances successfully
    TArray<int32> AllocatedIds;
    for (int32 i = 0; i < 16; ++i)
    {
        int32 Id = -1;
        bool bAcquired = Pool.AcquireInstanceIndex(Id);
        TestTrue(TEXT("Acquired pooled instance"), bAcquired);
        AllocatedIds.Add(Id);
    }

    TestEqual(TEXT("Active in use is 16"), Pool.ActiveInUseCount, 16);
    TestEqual(TEXT("Peak allocation is 16"), Pool.PeakAllocationCount, 16);

    // 17th acquisition must fail (pool exhausted)
    int32 OverflowId = -1;
    bool bOverflow = Pool.AcquireInstanceIndex(OverflowId);
    TestFalse(TEXT("Overflow acquisition rejected"), bOverflow);

    // Release 4 instances back to pool
    for (int32 i = 0; i < 4; ++i)
    {
        bool bReleased = Pool.ReleaseInstanceIndex(AllocatedIds[i]);
        TestTrue(TEXT("Released instance back to pool"), bReleased);
    }
    TestEqual(TEXT("Active in use reduced to 12"), Pool.ActiveInUseCount, 12);

    return true;
}

// =============================================================================
// Story 007-3 Test 1: Glassware Modal Resonance Frequency Derivation Test
// =============================================================================
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGlasswareResonanceFrequencyTest,
    "Labcraft.Audio.GlasswareResonanceFrequency",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGlasswareResonanceFrequencyTest::RunTest(const FString& Parameters)
{
    FGlasswareAcousticParameters Params;
    Params.DryResonantFrequencyHz = 1200.0f;
    Params.CapacityVolumeML = 500.0f;
    Params.CurrentFluidVolumeML = 0.0f;

    // Dry flask: 1200 Hz
    float FreqDry = Params.CalculateResonantFrequency();
    TestNearlyEqual(TEXT("Dry flask resonant frequency is 1200 Hz"), FreqDry, 1200.0f, 1.0f);

    // Half full (250 mL): ~850 Hz (+/- 10 Hz)
    Params.CurrentFluidVolumeML = 250.0f;
    float FreqHalf = Params.CalculateResonantFrequency();
    TestNearlyEqual(TEXT("Half-full flask resonant frequency is ~850 Hz"), FreqHalf, 850.0f, 10.0f);

    // Completely full (500 mL): ~620 Hz (+/- 10 Hz)
    Params.CurrentFluidVolumeML = 500.0f;
    float FreqFull = Params.CalculateResonantFrequency();
    TestNearlyEqual(TEXT("Full flask resonant frequency is ~620 Hz"), FreqFull, 620.0f, 10.0f);

    // Test bubbling rate calculation
    FReactionAcousticParameters ReactionParams;
    ReactionParams.GasEvolutionRateMolesPerSec = 0.05f;
    ReactionParams.TemperatureKelvin = 298.15f;
    float BubbleRate = ReactionParams.ComputeBubblingRateHz();
    // 0.05 * 500 * (298.15 / 298.15) = 25.0 Hz
    TestNearlyEqual(TEXT("Reaction bubbling rate is 25 Hz"), BubbleRate, 25.0f, 0.5f);

    return true;
}

// =============================================================================
// Story 007-3 Test 2: MetaSound Voice Concurrency Clamp Test
// =============================================================================
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMetaSoundVoiceConcurrencyClampTest,
    "Labcraft.Audio.MetaSoundVoiceConcurrencyClamp",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FMetaSoundVoiceConcurrencyClampTest::RunTest(const FString& Parameters)
{
    ULabAcousticsMetaSoundSubsystem* Subsystem = NewObject<ULabAcousticsMetaSoundSubsystem>();
    Subsystem->Initialize(FSubsystemCollectionBase());

    // Register 48 audio events with varying priorities and distances
    TArray<FGuid> VoiceGuids;
    for (int32 i = 0; i < 48; ++i)
    {
        FGuid OutGuid;
        // High index = farther distance
        float Distance = 2.0f + static_cast<float>(i) * 1.5f;
        float Priority = (i < 10) ? 5.0f : 1.0f; // First 10 are high priority
        Subsystem->RegisterAudioVoice(FName(*FString::Printf(TEXT("VesselAudio_%d"), i)), Priority, Distance, OutGuid);
        VoiceGuids.Add(OutGuid);
    }

    TestEqual(TEXT("Total registered voices is 48"), Subsystem->GetTotalRegisteredVoiceCount(), 48);

    // Active physical voices must strictly clamp to 32
    int32 ActivePhysical = Subsystem->GetActivePhysicalVoiceCount();
    TestEqual(TEXT("Active physical voices clamped to exactly 32"), ActivePhysical, 32);

    // High priority, close voices (first 10) must NOT be virtualized
    for (int32 i = 0; i < 10; ++i)
    {
        TestFalse(TEXT("High priority close voice is audible"), Subsystem->IsVoiceVirtualized(VoiceGuids[i]));
    }

    // Farthest voices (e.g. index 45..47) MUST be virtualized
    TestTrue(TEXT("Distant low-priority voice is virtualized"), Subsystem->IsVoiceVirtualized(VoiceGuids[47]));
    TestTrue(TEXT("Distant low-priority voice is virtualized"), Subsystem->IsVoiceVirtualized(VoiceGuids[46]));

    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
