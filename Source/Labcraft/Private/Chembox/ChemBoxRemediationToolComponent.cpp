// Copyright Epic Games, Inc. All Rights Reserved.

#include "ChemBox/ChemBoxRemediationToolComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/Actor.h"

UChemBoxRemediationToolComponent::UChemBoxRemediationToolComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

void UChemBoxRemediationToolComponent::BeginPlay()
{
    Super::BeginPlay();

    CachedWorld = GetWorld();

    // Auto-discover hazard classes if enabled
    if (bAutoRegisterHazards)
    {
        // Find all actors that look like hazards and register their classes
        FindAllHazards();
    }

    // Also add explicitly configured classes
    for (TSubclassOf<AActor> HazardClass : HazardClassesToTrack)
    {
        if (HazardClass)
        {
            TrackedHazardClasses.Add(HazardClass);
        }
    }
}

void UChemBoxRemediationToolComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    TrackedHazards.Empty();
    TrackedHazardClasses.Empty();
    CachedWorld.Reset();
    Super::EndPlay(EndPlayReason);
}

void UChemBoxRemediationToolComponent::ClearAllHazards()
{
    if (!CachedWorld.IsValid())
    {
        UE_LOG(LogTemp, Warning, TEXT("ChemBoxRemediation: No valid world to clear hazards from"));
        OnRemediationComplete.Broadcast();
        return;
    }

    int32 ClearedCount = 0;

    // First, clear tracked hazards
    for (TWeakObjectPtr<AActor>& HazardPtr : TrackedHazards)
    {
        if (AActor* Hazard = HazardPtr.Get())
        {
            if (Hazard->IsValidLowLevel() && !Hazard->IsPendingKill())
            {
                DestroyHazard(Hazard);
                ClearedCount++;
            }
        }
    }
    TrackedHazards.Empty();

    // Then find and clear any remaining hazards by class
    if (!TrackedHazardClasses.IsEmpty())
    {
        for (TSubclassOf<AActor> HazardClass : TrackedHazardClasses)
        {
            if (!HazardClass)
            {
                continue;
            }

            TArray<AActor*> FoundActors;
            UGameplayStatics::GetAllActorsOfClass(CachedWorld.Get(), HazardClass, FoundActors);

            for (AActor* Actor : FoundActors)
            {
                if (Actor && Actor->IsValidLowLevel() && !Actor->IsPendingKill())
                {
                    DestroyHazard(Actor);
                    ClearedCount++;
                }
            }
        }
    }

    UE_LOG(LogTemp, Log, TEXT("ChemBoxRemediation: Cleared %d hazards"), ClearedCount);
    OnRemediationComplete.Broadcast();
}

void UChemBoxRemediationToolComponent::ClearHazardsOfType(TSubclassOf<AActor> HazardClass)
{
    if (!HazardClass || !CachedWorld.IsValid())
    {
        return;
    }

    int32 ClearedCount = 0;

    // Clear from tracked
    TArray<TWeakObjectPtr<AActor>> ToRemove;
    for (TWeakObjectPtr<AActor>& HazardPtr : TrackedHazards)
    {
        if (AActor* Hazard = HazardPtr.Get())
        {
            if (Hazard->IsA(HazardClass) && Hazard->IsValidLowLevel() && !Hazard->IsPendingKill())
            {
                DestroyHazard(Hazard);
                ToRemove.Add(HazardPtr);
                ClearedCount++;
            }
        }
    }

    for (const TWeakObjectPtr<AActor>& Ptr : ToRemove)
    {
        TrackedHazards.Remove(Ptr);
    }

    // Find and clear any others of this class
    TArray<AActor*> FoundActors;
    UGameplayStatics::GetAllActorsOfClass(CachedWorld.Get(), HazardClass, FoundActors);

    for (AActor* Actor : FoundActors)
    {
        if (Actor && Actor->IsValidLowLevel() && !Actor->IsPendingKill())
        {
            DestroyHazard(Actor);
            ClearedCount++;
        }
    }

    UE_LOG(LogTemp, Log, TEXT("ChemBoxRemediation: Cleared %d hazards of class %s"), ClearedCount, *HazardClass->GetName());
}

void UChemBoxRemediationToolComponent::ClearHazardsInRadius(const FVector& Location, float Radius)
{
    if (!CachedWorld.IsValid() || Radius <= 0.0f)
    {
        return;
    }

    int32 ClearedCount = 0;
    const float RadiusSquared = Radius * Radius;

    // Check tracked hazards
    TArray<TWeakObjectPtr<AActor>> ToRemove;
    for (TWeakObjectPtr<AActor>& HazardPtr : TrackedHazards)
    {
        if (AActor* Hazard = HazardPtr.Get())
        {
            if (Hazard->IsValidLowLevel() && !Hazard->IsPendingKill())
            {
                float DistSq = (Hazard->GetActorLocation() - Location).SizeSquared();
                if (DistSq <= RadiusSquared)
                {
                    DestroyHazard(Hazard);
                    ToRemove.Add(HazardPtr);
                    ClearedCount++;
                }
            }
        }
    }

    for (const TWeakObjectPtr<AActor>& Ptr : ToRemove)
    {
        TrackedHazards.Remove(Ptr);
    }

    // Check all hazard classes
    for (TSubclassOf<AActor> HazardClass : TrackedHazardClasses)
    {
        if (!HazardClass)
        {
            continue;
        }

        TArray<AActor*> FoundActors;
        UGameplayStatics::GetAllActorsOfClass(CachedWorld.Get(), HazardClass, FoundActors);

        for (AActor* Actor : FoundActors)
        {
            if (Actor && Actor->IsValidLowLevel() && !Actor->IsPendingKill())
            {
                float DistSq = (Actor->GetActorLocation() - Location).SizeSquared();
                if (DistSq <= RadiusSquared)
                {
                    DestroyHazard(Actor);
                    ClearedCount++;
                }
            }
        }
    }

    UE_LOG(LogTemp, Log, TEXT("ChemBoxRemediation: Cleared %d hazards in radius %.1f at %s"), ClearedCount, Radius, *Location.ToString());
}

void UChemBoxRemediationToolComponent::RegisterHazard(AActor* HazardActor)
{
    if (!HazardActor || !HazardActor->IsValidLowLevel() || HazardActor->IsPendingKill())
    {
        return;
    }

    TrackedHazards.Add(HazardActor);

    // Also track its class for future auto-discovery
    TrackedHazardClasses.Add(HazardActor->GetClass());
}

void UChemBoxRemediationToolComponent::UnregisterHazard(AActor* HazardActor)
{
    if (!HazardActor)
    {
        return;
    }

    TrackedHazards.Remove(HazardActor);
}

int32 UChemBoxRemediationToolComponent::GetTrackedHazardCount() const
{
    int32 Count = 0;
    for (const TWeakObjectPtr<AActor>& HazardPtr : TrackedHazards)
    {
        if (HazardPtr.IsValid())
        {
            Count++;
        }
    }
    return Count;
}

int32 UChemBoxRemediationToolComponent::GetHazardCountByClass(TSubclassOf<AActor> HazardClass) const
{
    if (!HazardClass)
    {
        return 0;
    }

    int32 Count = 0;
    for (const TWeakObjectPtr<AActor>& HazardPtr : TrackedHazards)
    {
        if (AActor* Hazard = HazardPtr.Get())
        {
            if (Hazard->IsA(HazardClass))
            {
                Count++;
            }
        }
    }
    return Count;
}

void UChemBoxRemediationToolComponent::FindAllHazards()
{
    if (!CachedWorld.IsValid())
    {
        return;
    }

    // Common hazard actor name patterns to auto-discover
    // These are typical names used in ChemBox hazard systems
    static const TArray<FString> HazardNamePatterns = {
        TEXT("SurfaceSpill"),
        TEXT("GasCloud"),
        TEXT("ChaosFragment"),
        TEXT("ChemicalSpill"),
        TEXT("ToxicCloud"),
        TEXT("CorrosivePool"),
        TEXT("RadiationZone")
    };

    for (TActorIterator<AActor> It(CachedWorld.Get()); It; ++It)
    {
        AActor* Actor = *It;
        if (!Actor || Actor->IsPendingKill())
        {
            continue;
        }

        FString ActorName = Actor->GetName();
        bool bIsHazard = false;

        for (const FString& Pattern : HazardNamePatterns)
        {
            if (ActorName.Contains(Pattern))
            {
                bIsHazard = true;
                break;
            }
        }

        // Also check if it's one of our explicitly tracked classes
        if (!bIsHazard)
        {
            for (TSubclassOf<AActor> TrackedClass : TrackedHazardClasses)
            {
                if (TrackedClass && Actor->IsA(TrackedClass))
                {
                    bIsHazard = true;
                    break;
                }
            }
        }

        if (bIsHazard)
        {
            TrackedHazards.Add(Actor);
            TrackedHazardClasses.Add(Actor->GetClass());
        }
    }
}

void UChemBoxRemediationToolComponent::DestroyHazard(AActor* HazardActor)
{
    if (!HazardActor || !HazardActor->IsValidLowLevel() || HazardActor->IsPendingKill())
    {
        return;
    }

    // Immediately destroy - this is a 1-frame cleanup tool
    HazardActor->Destroy();
}