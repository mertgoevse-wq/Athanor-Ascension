// Copyright (c) 2026 Mert Gövse. All Rights Reserved.

#include "Constructs/ConstructFabricationSubsystem.h"

UConstructFabricationSubsystem::UConstructFabricationSubsystem()
{
}

void UConstructFabricationSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    ActiveSessions.Empty();
}

void UConstructFabricationSubsystem::Deinitialize()
{
    ActiveSessions.Empty();
    Super::Deinitialize();
}

bool UConstructFabricationSubsystem::StartFabricationSession(FName WorkstationId, EAnimaConstructClass TargetClass)
{
    if (WorkstationId.IsNone())
    {
        return false;
    }

    FConstructAssemblyPipeline NewPipeline;
    NewPipeline.Initialize(TargetClass);
    ActiveSessions.Add(WorkstationId, NewPipeline);

    OnStageChanged.Broadcast(WorkstationId, EConstructFabricationStage::Unstarted);
    return true;
}

bool UConstructFabricationSubsystem::AdvanceSubstrates(FName WorkstationId, float SubstrateQuality, FString& OutError)
{
    FConstructAssemblyPipeline* Pipeline = ActiveSessions.Find(WorkstationId);
    if (!Pipeline)
    {
        OutError = FString::Printf(TEXT("No active fabrication session at workstation '%s'"), *WorkstationId.ToString());
        return false;
    }

    const bool bSuccess = Pipeline->AdvanceToSubstrateSynthesis(SubstrateQuality, OutError);
    if (bSuccess)
    {
        OnStageChanged.Broadcast(WorkstationId, Pipeline->GetCurrentStage());
    }
    return bSuccess;
}

bool UConstructFabricationSubsystem::AdvanceChassis(FName WorkstationId, float ChassisQuality, FName JointSpec, FString& OutError)
{
    FConstructAssemblyPipeline* Pipeline = ActiveSessions.Find(WorkstationId);
    if (!Pipeline)
    {
        OutError = FString::Printf(TEXT("No active fabrication session at workstation '%s'"), *WorkstationId.ToString());
        return false;
    }

    const bool bSuccess = Pipeline->AdvanceToChassisAssembly(ChassisQuality, JointSpec, OutError);
    if (bSuccess)
    {
        OnStageChanged.Broadcast(WorkstationId, Pipeline->GetCurrentStage());
    }
    return bSuccess;
}

bool UConstructFabricationSubsystem::AdvanceAnima(FName WorkstationId, float AnimaQuality, FString& OutError)
{
    FConstructAssemblyPipeline* Pipeline = ActiveSessions.Find(WorkstationId);
    if (!Pipeline)
    {
        OutError = FString::Printf(TEXT("No active fabrication session at workstation '%s'"), *WorkstationId.ToString());
        return false;
    }

    const bool bSuccess = Pipeline->AdvanceToAnimaInfusion(AnimaQuality, OutError);
    if (bSuccess)
    {
        OnStageChanged.Broadcast(WorkstationId, Pipeline->GetCurrentStage());
    }
    return bSuccess;
}

bool UConstructFabricationSubsystem::AdvanceCalibration(FName WorkstationId, float Resonance, float SealPressure, FString& OutError)
{
    FConstructAssemblyPipeline* Pipeline = ActiveSessions.Find(WorkstationId);
    if (!Pipeline)
    {
        OutError = FString::Printf(TEXT("No active fabrication session at workstation '%s'"), *WorkstationId.ToString());
        return false;
    }

    const bool bSuccess = Pipeline->AdvanceToOpticalCalibration(Resonance, SealPressure, OutError);
    if (bSuccess)
    {
        OnStageChanged.Broadcast(WorkstationId, Pipeline->GetCurrentStage());
    }
    return bSuccess;
}

bool UConstructFabricationSubsystem::FinalizeFabrication(FName WorkstationId, FConstructSpecification& OutConstruct, FString& OutError)
{
    FConstructAssemblyPipeline* Pipeline = ActiveSessions.Find(WorkstationId);
    if (!Pipeline)
    {
        OutError = FString::Printf(TEXT("No active fabrication session at workstation '%s'"), *WorkstationId.ToString());
        return false;
    }

    const bool bSuccess = Pipeline->FinalizeAssembly(OutConstruct, OutError);
    if (bSuccess)
    {
        OnStageChanged.Broadcast(WorkstationId, Pipeline->GetCurrentStage());
        OnFabricationCompleted.Broadcast(WorkstationId, OutConstruct);
        ActiveSessions.Remove(WorkstationId);
    }
    return bSuccess;
}

bool UConstructFabricationSubsystem::AbortFabrication(FName WorkstationId, TArray<FName>& OutRecoveredComponents, FString& OutReason)
{
    FConstructAssemblyPipeline* Pipeline = ActiveSessions.Find(WorkstationId);
    if (!Pipeline)
    {
        OutReason = FString::Printf(TEXT("No active fabrication session at workstation '%s'"), *WorkstationId.ToString());
        return false;
    }

    const bool bSuccess = Pipeline->AbortAssembly(OutRecoveredComponents, OutReason);
    if (bSuccess)
    {
        OnStageChanged.Broadcast(WorkstationId, Pipeline->GetCurrentStage());
        ActiveSessions.Remove(WorkstationId);
    }
    return bSuccess;
}

bool UConstructFabricationSubsystem::GetSessionPipeline(FName WorkstationId, FConstructAssemblyPipeline& OutPipeline) const
{
    const FConstructAssemblyPipeline* Pipeline = ActiveSessions.Find(WorkstationId);
    if (Pipeline)
    {
        OutPipeline = *Pipeline;
        return true;
    }
    return false;
}

bool UConstructFabricationSubsystem::HasActiveSession(FName WorkstationId) const
{
    return ActiveSessions.Contains(WorkstationId);
}
