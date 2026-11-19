// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ChemBox/ChemBoxRemediationToolComponent.generated.h"

class AActor;
class UWorld;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnRemediationComplete);

/**
 * Environmental Remediation Tool for ChemBox Creative Mode.
 * Instantly clears all fluid spills, gas clouds, and glass fragments within 1 frame.
 * Used for God Mode cleanup and sandbox reset.
 */
UCLASS(ClassGroup = (ChemBox), meta = (BlueprintSpawnableComponent))
class LABCRAFT_API UChemBoxRemediationToolComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UChemBoxRemediationToolComponent();

    /** Clear all environmental hazards in the world */
    UFUNCTION(BlueprintCallable, Category = "ChemBox|Remediation")
    void ClearAllHazards();

    /** Clear all hazards of a specific type */
    UFUNCTION(BlueprintCallable, Category = "ChemBox|Remediation")
    void ClearHazardsOfType(TSubclassOf<AActor> HazardClass);

    /** Clear hazards within a radius of a location */
    UFUNCTION(BlueprintCallable, Category = "ChemBox|Remediation")
    void ClearHazardsInRadius(const FVector& Location, float Radius);

    /** Register a hazard actor for tracking (called by hazard spawners) */
    UFUNCTION(BlueprintCallable, Category = "ChemBox|Remediation")
    void RegisterHazard(AActor* HazardActor);

    /** Unregister a hazard actor (called when hazard is naturally cleaned up) */
    UFUNCTION(BlueprintCallable, Category = "ChemBox|Remediation")
    void UnregisterHazard(AActor* HazardActor);

    /** Get count of currently tracked hazards */
    UFUNCTION(BlueprintPure, Category = "ChemBox|Remediation")
    int32 GetTrackedHazardCount() const;

    /** Get count of hazards by class */
    UFUNCTION(BlueprintPure, Category = "ChemBox|Remediation")
    int32 GetHazardCountByClass(TSubclassOf<AActor> HazardClass) const;

    // Configuration
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox|Remediation")
    bool bAutoRegisterHazards = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox|Remediation")
    TArray<TSubclassOf<AActor>> HazardClassesToTrack;

    // Delegates
    UPROPERTY(BlueprintAssignable, Category = "ChemBox|Remediation")
    FOnRemediationComplete OnRemediationComplete;

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
    /** Find all hazard actors in the world */
    void FindAllHazards();

    /** Destroy a hazard actor safely */
    void DestroyHazard(AActor* HazardActor);

    /** Hazard actor classes to track (populated from HazardClassesToTrack + auto-discovery) */
    TSet<TSubclassOf<AActor>> TrackedHazardClasses;

    /** Currently tracked hazard actors */
    TSet<TWeakObjectPtr<AActor>> TrackedHazards;

    /** World reference */
    TWeakObjectPtr<UWorld> CachedWorld;
};