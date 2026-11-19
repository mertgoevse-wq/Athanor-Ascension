// Copyright (c) 2026 Mert Gövse. All Rights Reserved.

#include "Constructs/ConstructBehaviorComponent.h"
#include "GameFramework/Actor.h"

UConstructBehaviorComponent::UConstructBehaviorComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

void UConstructBehaviorComponent::BeginPlay()
{
    Super::BeginPlay();
    Arbiter.Initialize();
}

void UConstructBehaviorComponent::ScanEnvironmentalHazards(const TArray<FConstructPerceivedHazard>& InWorldHazards, TArray<FConstructPerceivedHazard>& OutPerceived)
{
    const FVector ConstructLoc = GetOwner() ? GetOwner()->GetActorLocation() : FVector::ZeroVector;
    Scanner.ScanHazards(ConstructLoc, InWorldHazards, OutPerceived);
}

bool UConstructBehaviorComponent::EvaluateAndDispatchTriage(const TArray<FConstructPerceivedHazard>& PerceivedHazards, FConstructTriageDecision& OutDecision)
{
    // Tactical commands strictly preempt ambient remediation
    if (Arbiter.GetAutonomyMode() == EConstructAutonomyMode::CommandDirect)
    {
        OutDecision = FConstructTriageDecision();
        OutDecision.bIsTacticalOverride = true;
        return false;
    }

    const bool bFound = Scanner.SelectHighestPriorityHazard(PerceivedHazards, OutDecision);
    if (bFound)
    {
        Arbiter.SetActiveTriageDecision(OutDecision);
        OnTriageDecisionDispatched.Broadcast(OutDecision);
    }
    else
    {
        Arbiter.SetActiveTriageDecision(FConstructTriageDecision());
    }

    return bFound;
}

bool UConstructBehaviorComponent::IssueTacticalCommand(EConstructCommandOrder InCommand)
{
    const bool bSuccess = Arbiter.IssueTacticalCommand(InCommand);
    if (bSuccess)
    {
        OnAutonomyModeChanged.Broadcast(EConstructAutonomyMode::CommandDirect);
        OnTacticalCommandIssued.Broadcast(InCommand);
    }
    return bSuccess;
}

void UConstructBehaviorComponent::ReleaseTacticalCommand()
{
    Arbiter.ReleaseTacticalCommand();
    OnAutonomyModeChanged.Broadcast(EConstructAutonomyMode::AutonomousAssist);
}
