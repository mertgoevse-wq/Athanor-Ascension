// Copyright (c) 2026 Mert Cobanoglu. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Safety/FacilityIncidentTypes.h"
#include "FacilityIncidentManager.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnIncidentStateChanged, const FGuid&, IncidentId, EIncidentLifecycleState, NewState);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnIncidentSpawned, const FFacilityIncidentRecord&, IncidentRecord);

/**
 * Spatial manager and authoritative registry for all facility incidents in the laboratory.
 * Manages incident lifecycle transitions, fire propagation/extinguishment, and spill neutralization.
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class LABCRAFT_API AFacilityIncidentManager : public AActor
{
	GENERATED_BODY()

public:
	AFacilityIncidentManager();

	virtual void BeginPlay() override;

	/** Initialize or reset incident tracking tables */
	UFUNCTION(BlueprintCallable, Category = "Safety|Incidents")
	void InitializeManager();

	/** Spawn and register a new facility incident */
	UFUNCTION(BlueprintCallable, Category = "Safety|Incidents")
	FGuid SpawnIncident(const FFacilityIncidentParams& Params);

	/** Retrieve incident record by unique identifier */
	UFUNCTION(BlueprintCallable, Category = "Safety|Incidents")
	bool GetIncident(const FGuid& IncidentId, FFacilityIncidentRecord& OutRecord) const;

	/** Advance or set incident lifecycle state */
	UFUNCTION(BlueprintCallable, Category = "Safety|Incidents")
	bool TransitionIncidentState(const FGuid& IncidentId, EIncidentLifecycleState NewState);

	/** Retrieve count of active, unresolved incidents */
	UFUNCTION(BlueprintCallable, Category = "Safety|Incidents")
	int32 GetActiveIncidentCount() const;

	/** Retrieve all currently tracked incident records */
	UFUNCTION(BlueprintCallable, Category = "Safety|Incidents")
	const TArray<FFacilityIncidentRecord>& GetAllIncidents() const { return TrackedIncidents; }

	/** Apply fire extinguisher agent to suppress active thermal runaway */
	UFUNCTION(BlueprintCallable, Category = "Safety|Incidents")
	bool ApplyFireExtinguisher(
		const FGuid& IncidentId,
		EExtinguisherAgentType ExtinguisherType,
		double DischargeDurationSeconds);

	/** Apply chemical neutralizing agent to decontaminate floor spill puddle */
	UFUNCTION(BlueprintCallable, Category = "Safety|Incidents")
	bool ApplySpillNeutralizer(
		const FGuid& IncidentId,
		FName NeutralizerAgent,
		double StoichiometricRatio = 1.0);

	/** Tick incident thermal propagation and chemical evaporation */
	UFUNCTION(BlueprintCallable, Category = "Safety|Incidents")
	void TickIncidents(float DeltaTime);

	// --- Delegates ---

	UPROPERTY(BlueprintAssignable, Category = "Safety|Events")
	FOnIncidentStateChanged OnIncidentStateChanged;

	UPROPERTY(BlueprintAssignable, Category = "Safety|Events")
	FOnIncidentSpawned OnIncidentSpawned;

private:
	UPROPERTY(VisibleAnywhere, Category = "Safety|Incidents")
	TArray<FFacilityIncidentRecord> TrackedIncidents;
};
