// Copyright Epic Games, Inc. All Rights Reserved.

#include "ChemBox/ReagentContainerComponent.h"

UReagentContainerComponent::UReagentContainerComponent()
{
    PrimaryComponentTick.bCanEverTick = false;

    // Create default container
    Containers.Add(DefaultContainerId, FContainerData(DefaultContainerId, DefaultContainerCapacityMoles));
}

void UReagentContainerComponent::BeginPlay()
{
    Super::BeginPlay();
}

bool UReagentContainerComponent::AddReagent(
    const FString& ReagentName,
    float AmountMoles,
    float ConcentrationMolar,
    float PurityPercent,
    float TemperatureKelvin,
    const FString& ContainerId)
{
    if (!ValidateAmount(AmountMoles))
    {
        UE_LOG(LogTemp, Warning, TEXT("ReagentContainerComponent: Invalid amount %f for reagent %s"), AmountMoles, *ReagentName);
        return false;
    }

    FContainerData& Container = GetOrCreateContainer(ContainerId);

    // Check capacity
    if (!bAllowOverfill && !CheckCapacity(ContainerId, AmountMoles))
    {
        UE_LOG(LogTemp, Warning, TEXT("ReagentContainerComponent: Container %s at capacity, cannot add %f moles of %s"), *ContainerId, AmountMoles, *ReagentName);
        return false;
    }

    // Add or update reagent
    FReagentData& Reagent = Container.Reagents.FindOrAdd(ReagentName);
    if (Reagent.Name.IsEmpty())
    {
        Reagent = FReagentData(ReagentName, AmountMoles, ConcentrationMolar, PurityPercent, TemperatureKelvin);
    }
    else
    {
        // Weighted average for concentration and purity when mixing
        const float TotalMoles = Reagent.AmountMoles + AmountMoles;
        if (TotalMoles > 0.0f)
        {
            Reagent.ConcentrationMolar = (Reagent.ConcentrationMolar * Reagent.AmountMoles + ConcentrationMolar * AmountMoles) / TotalMoles;
            Reagent.PurityPercent = (Reagent.PurityPercent * Reagent.AmountMoles + PurityPercent * AmountMoles) / TotalMoles;
            Reagent.TemperatureKelvin = (Reagent.TemperatureKelvin * Reagent.AmountMoles + TemperatureKelvin * AmountMoles) / TotalMoles;
        }
        Reagent.AmountMoles = TotalMoles;
    }

    // Broadcast event
    OnReagentAdded.Broadcast(ReagentName, AmountMoles, ConcentrationMolar);

    UE_LOG(LogTemp, Log, TEXT("ReagentContainerComponent: Added %f moles of %s to container %s (Total: %f)"), AmountMoles, *ReagentName, *ContainerId, Reagent.AmountMoles);
    return true;
}

bool UReagentContainerComponent::RemoveReagent(
    const FString& ReagentName,
    float AmountMoles,
    float& OutActualAmountRemoved,
    float& OutActualConcentration,
    const FString& ContainerId)
{
    OutActualAmountRemoved = 0.0f;
    OutActualConcentration = 0.0f;

    if (!ValidateAmount(AmountMoles))
    {
        return false;
    }

    FContainerData* Container = const_cast<FContainerData*>(FindContainer(ContainerId));
    if (!Container)
    {
        UE_LOG(LogTemp, Warning, TEXT("ReagentContainerComponent: Container %s not found"), *ContainerId);
        return false;
    }

    FReagentData* Reagent = Container->Reagents.Find(ReagentName);
    if (!Reagent)
    {
        UE_LOG(LogTemp, Warning, TEXT("ReagentContainerComponent: Reagent %s not found in container %s"), *ReagentName, *ContainerId);
        return false;
    }

    // Check if enough reagent
    if (Reagent->AmountMoles < AmountMoles)
    {
        UE_LOG(LogTemp, Warning, TEXT("ReagentContainerComponent: Insufficient %s in container %s (Have: %f, Need: %f)"), *ReagentName, *ContainerId, Reagent->AmountMoles, AmountMoles);
        return false;
    }

    // Remove reagent
    Reagent->AmountMoles -= AmountMoles;
    OutActualAmountRemoved = AmountMoles;
    OutActualConcentration = Reagent->ConcentrationMolar;

    // If depleted, remove from container
    if (Reagent->AmountMoles <= 0.0f)
    {
        Container->Reagents.Remove(ReagentName);
        OnContainerEmpty.Broadcast(ContainerId);
    }

    // Broadcast event
    OnReagentRemoved.Broadcast(ReagentName);

    UE_LOG(LogTemp, Log, TEXT("ReagentContainerComponent: Removed %f moles of %s from container %s (Remaining: %f)"), AmountMoles, *ReagentName, *ContainerId, Reagent->AmountMoles);
    return true;
}

bool UReagentContainerComponent::HasReagent(const FString& ReagentName, float RequiredMoles, const FString& ContainerId) const
{
    const FContainerData* Container = FindContainer(ContainerId);
    if (!Container)
    {
        return false;
    }

    const FReagentData* Reagent = Container->Reagents.Find(ReagentName);
    return Reagent && Reagent->AmountMoles >= RequiredMoles;
}

float UReagentContainerComponent::GetReagentAmount(const FString& ReagentName, const FString& ContainerId) const
{
    const FContainerData* Container = FindContainer(ContainerId);
    if (!Container)
    {
        return 0.0f;
    }

    const FReagentData* Reagent = Container->Reagents.Find(ReagentName);
    return Reagent ? Reagent->AmountMoles : 0.0f;
}

float UReagentContainerComponent::GetReagentConcentration(const FString& ReagentName, const FString& ContainerId) const
{
    const FContainerData* Container = FindContainer(ContainerId);
    if (!Container)
    {
        return 0.0f;
    }

    const FReagentData* Reagent = Container->Reagents.Find(ReagentName);
    return Reagent ? Reagent->ConcentrationMolar : 0.0f;
}

float UReagentContainerComponent::GetReagentPurity(const FString& ReagentName, const FString& ContainerId) const
{
    const FContainerData* Container = FindContainer(ContainerId);
    if (!Container)
    {
        return 0.0f;
    }

    const FReagentData* Reagent = Container->Reagents.Find(ReagentName);
    return Reagent ? Reagent->PurityPercent : 0.0f;
}

float UReagentContainerComponent::GetReagentTemperature(const FString& ReagentName, const FString& ContainerId) const
{
    const FContainerData* Container = FindContainer(ContainerId);
    if (!Container)
    {
        return 0.0f;
    }

    const FReagentData* Reagent = Container->Reagents.Find(ReagentName);
    return Reagent ? Reagent->TemperatureKelvin : 0.0f;
}

TArray<FString> UReagentContainerComponent::ListReagents(const FString& ContainerId) const
{
    TArray<FString> ReagentNames;
    const FContainerData* Container = FindContainer(ContainerId);
    if (Container)
    {
        Container->Reagents.GetKeys(ReagentNames);
    }
    return ReagentNames;
}

TArray<FString> UReagentContainerComponent::ListContainers() const
{
    TArray<FString> ContainerIds;
    Containers.GetKeys(ContainerIds);
    return ContainerIds;
}

void UReagentContainerComponent::ClearContainer(const FString& ContainerId)
{
    FContainerData* Container = const_cast<FContainerData*>(FindContainer(ContainerId));
    if (Container)
    {
        Container->Reagents.Empty();
        OnContainerEmpty.Broadcast(ContainerId);
    }
}

void UReagentContainerComponent::ClearAllContainers()
{
    for (auto& Pair : Containers)
    {
        Pair.Value.Reagents.Empty();
        OnContainerEmpty.Broadcast(Pair.Key);
    }
}

int32 UReagentContainerComponent::GetTotalReagentCount() const
{
    TSet<FString> UniqueReagents;
    for (const auto& Pair : Containers)
    {
        for (const auto& ReagentPair : Pair.Value.Reagents)
        {
            UniqueReagents.Add(ReagentPair.Key);
        }
    }
    return UniqueReagents.Num();
}

void UReagentContainerComponent::SetContainerCapacity(const FString& ContainerId, float MaxMoles)
{
    FContainerData& Container = GetOrCreateContainer(ContainerId);
    Container.MaxCapacityMoles = FMath::Max(0.0f, MaxMoles);
}

float UReagentContainerComponent::GetContainerCapacity(const FString& ContainerId) const
{
    const FContainerData* Container = FindContainer(ContainerId);
    return Container ? Container->MaxCapacityMoles : 0.0f;
}

float UReagentContainerComponent::GetContainerFillLevel(const FString& ContainerId) const
{
    const FContainerData* Container = FindContainer(ContainerId);
    return Container ? Container->GetFillLevel() : 0.0f;
}

UReagentContainerComponent::FContainerData& UReagentContainerComponent::GetOrCreateContainer(const FString& ContainerId)
{
    FContainerData* Container = Containers.Find(ContainerId);
    if (!Container && bAutoCreateContainers)
    {
        Containers.Add(ContainerId, FContainerData(ContainerId, DefaultContainerCapacityMoles));
        Container = Containers.Find(ContainerId);
    }
    return *Container;
}

const UReagentContainerComponent::FContainerData* UReagentContainerComponent::FindContainer(const FString& ContainerId) const
{
    return Containers.Find(ContainerId);
}

bool UReagentContainerComponent::ValidateAmount(float AmountMoles) const
{
    return AmountMoles > 0.0f && FMath::IsFinite(AmountMoles);
}

bool UReagentContainerComponent::CheckCapacity(const FString& ContainerId, float AdditionalMoles) const
{
    const FContainerData* Container = FindContainer(ContainerId);
    if (!Container)
    {
        return true; // Will be created with default capacity
    }
    return Container->GetCurrentTotalMoles() + AdditionalMoles <= Container->MaxCapacityMoles;
}