// Copyright (c) 2026 Mert Gövse. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Constructs/ConstructFabricationTypes.h"
#include "ConstructFabricationSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnConstructFabricationStageChanged, FName, WorkstationId, EConstructFabricationStage, NewStage);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnConstructFabricationCompleted, FName, WorkstationId, const FConstructSpecification&, Specification);

/**
 * GameInstance Subsystem managing multi-stage companion construct fabrication across laboratory workstations.
 */
UCLASS()
class LABCRAFT_API UConstructFabricationSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
    UConstructFabricationSubsystem();

    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;

    /** Starts a new 4-stage fabrication session at a designated laboratory workstation actor */
    UFUNCTION(BlueprintCallable, Category = "Labcraft|Constructs|Fabrication")
    bool StartFabricationSession(FName WorkstationId, EAnimaConstructClass TargetClass);

    /** Stage 1: Feed synthesized chemical substrates */
    UFUNCTION(BlueprintCallable, Category = "Labcraft|Constructs|Fabrication")
    bool AdvanceSubstrates(FName WorkstationId, float SubstrateQuality, FString& OutError);

    /** Stage 2: Assemble structural chassis from ASTM jointed glassware */
    UFUNCTION(BlueprintCallable, Category = "Labcraft|Constructs|Fabrication")
    bool AdvanceChassis(FName WorkstationId, float ChassisQuality, FName JointSpec, FString& OutError);

    /** Stage 3: Infuse distilled Spagyric Anima Matrix flask */
    UFUNCTION(BlueprintCallable, Category = "Labcraft|Constructs|Fabrication")
    bool AdvanceAnima(FName WorkstationId, float AnimaQuality, FString& OutError);

    /** Stage 4: Perform spectrophotometric alignment and hermetic pressure calibration */
    UFUNCTION(BlueprintCallable, Category = "Labcraft|Constructs|Fabrication")
    bool AdvanceCalibration(FName WorkstationId, float Resonance, float SealPressure, FString& OutError);

    /** Finalizes assembly, awakening the companion construct */
    UFUNCTION(BlueprintCallable, Category = "Labcraft|Constructs|Fabrication")
    bool FinalizeFabrication(FName WorkstationId, FConstructSpecification& OutConstruct, FString& OutError);

    /** Aborts active fabrication session, recovering reusable structural components */
    UFUNCTION(BlueprintCallable, Category = "Labcraft|Constructs|Fabrication")
    bool AbortFabrication(FName WorkstationId, TArray<FName>& OutRecoveredComponents, FString& OutReason);

    /** Retrieves the active pipeline state for a workstation */
    UFUNCTION(BlueprintPure, Category = "Labcraft|Constructs|Fabrication")
    bool GetSessionPipeline(FName WorkstationId, FConstructAssemblyPipeline& OutPipeline) const;

    /** Checks whether a workstation currently has an active fabrication session */
    UFUNCTION(BlueprintPure, Category = "Labcraft|Constructs|Fabrication")
    bool HasActiveSession(FName WorkstationId) const;

    UPROPERTY(BlueprintAssignable, Category = "Labcraft|Constructs|Fabrication")
    FOnConstructFabricationStageChanged OnStageChanged;

    UPROPERTY(BlueprintAssignable, Category = "Labcraft|Constructs|Fabrication")
    FOnConstructFabricationCompleted OnFabricationCompleted;

private:
    UPROPERTY()
    TMap<FName, FConstructAssemblyPipeline> ActiveSessions;
};
