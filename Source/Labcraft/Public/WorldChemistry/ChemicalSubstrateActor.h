// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WorldChemistry/WorldChemistryTypes.h"
#include "ChemicalSubstrateActor.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnSubstrateRegimeChangedSignature, const FString&, SubstrateID, ECorrosionRegime, NewRegime);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSubstratePerforatedSignature, const FString&, SubstrateID);

/**
 * Interactive environmental substrate actor (floor slabs, countertops, walls) that experiences
 * chemical digestion, acid spalling, and neutralization reactions.
 */
UCLASS()
class LABCRAFT_API AChemicalSubstrateActor : public AActor
{
	GENERATED_BODY()

public:
	AChemicalSubstrateActor();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Substrate|Properties")
	FString SubstrateID = TEXT("SUB-FLOOR-001");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Substrate|Properties")
	ESubstrateMaterialType MaterialType = ESubstrateMaterialType::ReinforcedConcrete;

	/** Original uncorroded substrate thickness in millimeters */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Substrate|Properties")
	float InitialThickness_mm = 50.0f;

	/** Current remaining substrate thickness in millimeters */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Substrate|Properties")
	float CurrentThickness_mm = 50.0f;

	/** Current visual and structural degradation regime */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Substrate|Properties")
	ECorrosionRegime CurrentRegime = ECorrosionRegime::Pristine;

	/** Active pooled chemical spills on this substrate surface */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Substrate|Spills")
	TArray<FChemicalSpillDeposit> ActiveSpills;

	/** Kinetic rate parameters */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Substrate|Corrosion")
	FSubstrateCorrosionParameters CorrosionParameters;

	/** Deposits a chemical liquid spill onto this substrate */
	UFUNCTION(BlueprintCallable, Category = "Substrate|Interaction")
	void ApplySpill(const FChemicalSpillDeposit& NewSpill);

	/** Neutralizes active acidic spills using base wash (e.g. Sodium Bicarbonate wash) */
	UFUNCTION(BlueprintCallable, Category = "Substrate|Interaction")
	void NeutralizeSpill(float NeutralizingBaseVolume_mL, float BaseMolarity);

	/** Advances the Arrhenius corrosion rate simulation over DeltaTime */
	UFUNCTION(BlueprintCallable, Category = "Substrate|Simulation")
	void SimulateCorrosionStep(float DeltaTimeSeconds);

	/** Computes current degradation percentage [0.0, 100.0]% */
	UFUNCTION(BlueprintPure, Category = "Substrate|Query")
	float GetDegradationPercentage() const;

	UPROPERTY(BlueprintAssignable, Category = "Substrate|Events")
	FOnSubstrateRegimeChangedSignature OnSubstrateRegimeChanged;

	UPROPERTY(BlueprintAssignable, Category = "Substrate|Events")
	FOnSubstratePerforatedSignature OnSubstratePerforated;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> RootSceneComponent;

	void UpdateRegime();
};
