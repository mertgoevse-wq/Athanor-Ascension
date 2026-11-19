// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Laboratories/LaboratoryTypes.h"
#include "Laboratories/LabWorkstationTypes.h"
#include "LabWorkstationActor.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnCircuitBreakerTrippedSignature, const FString&, WorkstationID, float, TrippedWatts);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnApparatusMountedSignature, FName, SlotID, AActor*, ApparatusActor);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnApparatusDismountedSignature, FName, SlotID, AActor*, ApparatusActor);

/**
 * Physical interactive workbench actor providing utility connections, mounting sockets,
 * tare analytical balance capabilities, and power management.
 */
UCLASS()
class LABCRAFT_API ALabWorkstationActor : public AActor
{
	GENERATED_BODY()

public:
	ALabWorkstationActor();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Workstation|Properties")
	FString WorkstationID = TEXT("WS-BENCH-001");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Workstation|Properties")
	FText WorkstationName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Workstation|Properties")
	ELaboratoryDiscipline DisciplineAffinity = ELaboratoryDiscipline::AnalyticalChemistry;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Workstation|Utilities")
	FWorkstationUtilityState UtilityState;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Workstation|Slots")
	TArray<FWorkstationSnapSlot> SnapSlots;

	/** Digital analytical tare balance tare offset in grams */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Workstation|Balance")
	float TareOffset_g = 0.0f;

	/** Mounts an apparatus actor into a designated slot */
	UFUNCTION(BlueprintCallable, Category = "Workstation|Slots")
	bool MountApparatus(FName SlotID, AActor* ApparatusActor);

	/** Dismounts an apparatus actor from a designated slot */
	UFUNCTION(BlueprintCallable, Category = "Workstation|Slots")
	bool DismountApparatus(FName SlotID, AActor*& OutDismountedActor);

	/** Registers an active power load, tripping the breaker if rated threshold is exceeded */
	UFUNCTION(BlueprintCallable, Category = "Workstation|Utilities")
	void RegisterPowerLoad(float AdditionalWatts);

	/** Removes an active power load */
	UFUNCTION(BlueprintCallable, Category = "Workstation|Utilities")
	void UnregisterPowerLoad(float RemovedWatts);

	/** Resets a tripped circuit breaker */
	UFUNCTION(BlueprintCallable, Category = "Workstation|Utilities")
	void ResetCircuitBreaker();

	/** Queries whether a specific utility line is active and supplied */
	UFUNCTION(BlueprintPure, Category = "Workstation|Utilities")
	bool HasUtility(EWorkstationUtilityFlags Flag) const;

	/** Enables or disables a specific utility line supply */
	UFUNCTION(BlueprintCallable, Category = "Workstation|Utilities")
	void SetUtilityEnabled(EWorkstationUtilityFlags Flag, bool bEnabled);

	/** Zeros the tare digital balance to the specified tare weight */
	UFUNCTION(BlueprintCallable, Category = "Workstation|Balance")
	void SetTare(float WeightToZero);

	/** Computes net weight from raw measured weight */
	UFUNCTION(BlueprintPure, Category = "Workstation|Balance")
	float ComputeNetWeight(float RawGrossWeight_g) const;

	UPROPERTY(BlueprintAssignable, Category = "Workstation|Events")
	FOnCircuitBreakerTrippedSignature OnCircuitBreakerTripped;

	UPROPERTY(BlueprintAssignable, Category = "Workstation|Events")
	FOnApparatusMountedSignature OnApparatusMounted;

	UPROPERTY(BlueprintAssignable, Category = "Workstation|Events")
	FOnApparatusDismountedSignature OnApparatusDismounted;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> RootSceneComponent;
};
