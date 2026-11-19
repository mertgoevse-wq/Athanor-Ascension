#include "Spagyric/SpagyricSummoningSubsystem.h"

void USpagyricSummoningSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    ActiveConstructs.Empty();
}

void USpagyricSummoningSubsystem::Deinitialize()
{
    ActiveConstructs.Empty();
    Super::Deinitialize();
}

float USpagyricSummoningSubsystem::GetBaseUpkeepForClass(EAnimaConstructClass ConstructClass)
{
    switch (ConstructClass)
    {
    case EAnimaConstructClass::VitreousGlasswareCarrier: return 0.5f;
    case EAnimaConstructClass::CryoNixieCondenser:       return 0.8f;
    case EAnimaConstructClass::PyrosolSalamander:        return 1.2f;
    case EAnimaConstructClass::GalvanicClockworkGolem:   return 1.5f;
    case EAnimaConstructClass::AlkahestEtchSwarm:        return 1.8f;
    case EAnimaConstructClass::AstralSpectralSkryer:     return 0.7f;
    case EAnimaConstructClass::FulminatingChimera:       return 2.5f;
    case EAnimaConstructClass::QuintessenceTitan:        return 3.5f;
    default: return 1.0f;
    }
}

float USpagyricSummoningSubsystem::GetBaseCapacityForClass(EAnimaConstructClass ConstructClass)
{
    switch (ConstructClass)
    {
    case EAnimaConstructClass::VitreousGlasswareCarrier: return 500.0f;
    case EAnimaConstructClass::CryoNixieCondenser:       return 800.0f;
    case EAnimaConstructClass::PyrosolSalamander:        return 1200.0f;
    case EAnimaConstructClass::GalvanicClockworkGolem:   return 1500.0f;
    case EAnimaConstructClass::AlkahestEtchSwarm:        return 1000.0f;
    case EAnimaConstructClass::AstralSpectralSkryer:     return 700.0f;
    case EAnimaConstructClass::FulminatingChimera:       return 2000.0f;
    case EAnimaConstructClass::QuintessenceTitan:        return 5000.0f;
    default: return 1000.0f;
    }
}

bool USpagyricSummoningSubsystem::SynthesizeMatrixFlask(
    const FSpagyricPrimeConcentration& InPrimes,
    EAnimaConstructClass TargetClass,
    int32 PlayerSpagyricSkillLevel,
    FAnimaMatrixFlask& OutFlask,
    FString& OutErrorMessage)
{
    // Validate minimum stoichiometry requirements per class
    bool bStoichiometryValid = false;

    switch (TargetClass)
    {
    case EAnimaConstructClass::VitreousGlasswareCarrier:
        bStoichiometryValid = (InPrimes.AstralesVitriolsalzMoles >= 2.0f && InPrimes.RotesQuecksilberMoles >= 1.0f);
        break;
    case EAnimaConstructClass::CryoNixieCondenser:
        bStoichiometryValid = (InPrimes.AetherischerAzothMoles >= 2.0f && InPrimes.RotesQuecksilberMoles >= 1.5f);
        break;
    case EAnimaConstructClass::PyrosolSalamander:
        bStoichiometryValid = (InPrimes.AzurschwefelMoles >= 3.0f && InPrimes.RotesQuecksilberMoles >= 1.0f);
        break;
    case EAnimaConstructClass::GalvanicClockworkGolem:
        bStoichiometryValid = (InPrimes.TerraDamnataMoles >= 3.0f && InPrimes.AstralesVitriolsalzMoles >= 2.0f);
        break;
    case EAnimaConstructClass::AlkahestEtchSwarm:
        bStoichiometryValid = (InPrimes.AetherischerAzothMoles >= 2.5f && InPrimes.AzurschwefelMoles >= 2.0f);
        break;
    case EAnimaConstructClass::AstralSpectralSkryer:
        bStoichiometryValid = (InPrimes.RotesQuecksilberMoles >= 2.5f && InPrimes.AetherischerAzothMoles >= 1.5f);
        break;
    case EAnimaConstructClass::FulminatingChimera:
        bStoichiometryValid = (InPrimes.AzurschwefelMoles >= 3.0f && InPrimes.TerraDamnataMoles >= 2.0f && InPrimes.RotesQuecksilberMoles >= 1.5f);
        break;
    case EAnimaConstructClass::QuintessenceTitan:
        bStoichiometryValid = (InPrimes.AzurschwefelMoles >= 2.0f &&
                               InPrimes.RotesQuecksilberMoles >= 2.0f &&
                               InPrimes.AstralesVitriolsalzMoles >= 2.0f &&
                               InPrimes.AetherischerAzothMoles >= 2.0f &&
                               InPrimes.TerraDamnataMoles >= 2.0f);
        break;
    }

    if (!bStoichiometryValid)
    {
        OutErrorMessage = TEXT("Stoichiometric deficit: Insufficient alchemical prime moles for requested construct matrix.");
        return false;
    }

    // Capacity scales quadratically with purity: R_max = B_class * (P / 100)^2 * (1.0 + 0.01 * L)
    const float BaseCap = GetBaseCapacityForClass(TargetClass);
    const float NormalizedPurity = FMath::Clamp(InPrimes.AveragePurityPercentage / 100.0f, 0.1f, 1.0f);
    const float SkillFactor = 1.0f + (0.01f * static_cast<float>(PlayerSpagyricSkillLevel));
    const float CalculatedMaxResonance = BaseCap * FMath::Square(NormalizedPurity) * SkillFactor;

    OutFlask.MatrixGuid = FGuid::NewGuid();
    OutFlask.TargetClass = TargetClass;
    OutFlask.PrimeComposition = InPrimes;
    OutFlask.MaxResonance = CalculatedMaxResonance;
    OutFlask.CurrentResonance = CalculatedMaxResonance;
    OutFlask.BaseUpkeepPerSecond = GetBaseUpkeepForClass(TargetClass);
    OutFlask.bIsSealed = true;

    return true;
}

int32 USpagyricSummoningSubsystem::CalculateMaxArmyCapacity(int32 PlayerSpagyricSkillLevel, bool bHasGrandmasterPerk) const
{
    // N_active = 1 + floor(L / 20) + Perk [max 6]
    int32 BaseCapacity = 1 + (PlayerSpagyricSkillLevel / 20);
    if (bHasGrandmasterPerk)
    {
        BaseCapacity += 1;
    }
    return FMath::Clamp(BaseCapacity, 1, 6);
}

bool USpagyricSummoningSubsystem::CanSummonConstruct(int32 PlayerSpagyricSkillLevel, bool bHasGrandmasterPerk, FString& OutFailReason) const
{
    const int32 MaxCap = CalculateMaxArmyCapacity(PlayerSpagyricSkillLevel, bHasGrandmasterPerk);
    if (ActiveConstructs.Num() >= MaxCap)
    {
        OutFailReason = FString::Printf(TEXT("Auxiliary army capacity reached (%d / %d active entities). Dissolve an active construct first."), ActiveConstructs.Num(), MaxCap);
        return false;
    }
    return true;
}

bool USpagyricSummoningSubsystem::RegisterSummonedConstruct(
    const FAnimaMatrixFlask& InFlask,
    int32 PlayerSpagyricSkillLevel,
    bool bHasGrandmasterPerk,
    FGuid& OutConstructGuid)
{
    FString FailReason;
    if (!CanSummonConstruct(PlayerSpagyricSkillLevel, bHasGrandmasterPerk, FailReason))
    {
        return false;
    }

    FConstructRuntimeState NewState;
    NewState.ConstructGuid = FGuid::NewGuid();
    NewState.ConstructClass = InFlask.TargetClass;
    NewState.CurrentResonance = InFlask.CurrentResonance;
    NewState.MaxResonance = InFlask.MaxResonance;

    // Decay rate: mu_eff = mu_base * (1.0 - L / 200.0)
    const float DecayReductionFactor = FMath::Clamp(1.0f - (static_cast<float>(PlayerSpagyricSkillLevel) / 200.0f), 0.5f, 1.0f);
    NewState.EffectiveDecayRatePerSecond = InFlask.BaseUpkeepPerSecond * DecayReductionFactor;
    NewState.CurrentOrder = EConstructCommandOrder::FollowAndGuard;
    NewState.bIsDissolving = false;

    ActiveConstructs.Add(NewState);
    OutConstructGuid = NewState.ConstructGuid;

    OnConstructSummoned.Broadcast(NewState);
    return true;
}

void USpagyricSummoningSubsystem::TickResonanceDecay(float DeltaTime, int32 PlayerSpagyricSkillLevel)
{
    if (DeltaTime <= 0.0f)
    {
        return;
    }

    const float DecayReductionFactor = FMath::Clamp(1.0f - (static_cast<float>(PlayerSpagyricSkillLevel) / 200.0f), 0.5f, 1.0f);

    for (int32 i = ActiveConstructs.Num() - 1; i >= 0; --i)
    {
        FConstructRuntimeState& State = ActiveConstructs[i];
        const float BaseUpkeep = GetBaseUpkeepForClass(State.ConstructClass);
        State.EffectiveDecayRatePerSecond = BaseUpkeep * DecayReductionFactor;

        State.CurrentResonance -= (State.EffectiveDecayRatePerSecond * DeltaTime);

        if (State.CurrentResonance <= 0.0f)
        {
            State.CurrentResonance = 0.0f;
            State.bIsDissolving = true;
            const FGuid DeadGuid = State.ConstructGuid;
            ActiveConstructs.RemoveAt(i);
            OnConstructDissolved.Broadcast(DeadGuid);
        }
    }
}

bool USpagyricSummoningSubsystem::RechargeResonance(const FGuid& ConstructGuid, float ReagentPurity, float ReagentVolumeML)
{
    for (FConstructRuntimeState& State : ActiveConstructs)
    {
        if (State.ConstructGuid == ConstructGuid)
        {
            // Energy delta: dR = Volume * (Purity / 100.0) * 10.0
            const float RestoredResonance = ReagentVolumeML * (FMath::Clamp(ReagentPurity, 0.0f, 100.0f) / 100.0f) * 10.0f;
            State.CurrentResonance = FMath::Clamp(State.CurrentResonance + RestoredResonance, 0.0f, State.MaxResonance);
            return true;
        }
    }
    return false;
}

bool USpagyricSummoningSubsystem::IssueCommandOrder(const FGuid& ConstructGuid, EConstructCommandOrder NewOrder)
{
    for (FConstructRuntimeState& State : ActiveConstructs)
    {
        if (State.ConstructGuid == ConstructGuid)
        {
            State.CurrentOrder = NewOrder;
            OnConstructOrderChanged.Broadcast(ConstructGuid, NewOrder);
            return true;
        }
    }
    return false;
}

void USpagyricSummoningSubsystem::BroadcastCommandToAll(EConstructCommandOrder NewOrder)
{
    for (FConstructRuntimeState& State : ActiveConstructs)
    {
        State.CurrentOrder = NewOrder;
        OnConstructOrderChanged.Broadcast(State.ConstructGuid, NewOrder);
    }
}

bool USpagyricSummoningSubsystem::DissolveConstruct(const FGuid& ConstructGuid)
{
    for (int32 i = 0; i < ActiveConstructs.Num(); ++i)
    {
        if (ActiveConstructs[i].ConstructGuid == ConstructGuid)
        {
            ActiveConstructs.RemoveAt(i);
            OnConstructDissolved.Broadcast(ConstructGuid);
            return true;
        }
    }
    return false;
}

TArray<FConstructRuntimeState> USpagyricSummoningSubsystem::GetActiveConstructStates() const
{
    return ActiveConstructs;
}
