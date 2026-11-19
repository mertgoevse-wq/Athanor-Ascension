// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Character/LabcraftRPGTypes.h"
#include "PhysicalDexterityComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnGripStaminaExhaustedSignature, float, RemainingStamina);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnReputationChangedSignature, EReputationFaction, Faction, float, NewScore);

/**
 * Actor component managing human physical dexterity, grip stamina, procedural hand tremor,
 * and academic/industrial/clandestine reputation metrics.
 */
UCLASS(ClassGroup = (Labcraft), meta = (BlueprintSpawnableComponent))
class LABCRAFT_API UPhysicalDexterityComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPhysicalDexterityComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Advances physical dexterity simulation and passive stamina recovery */
	UFUNCTION(BlueprintCallable, Category = "Dexterity|Simulation")
	void UpdateDexterity(float DeltaTimeSeconds);

	/** Consumes grip stamina when carrying heavy apparatus or liquid Dewar flasks */
	UFUNCTION(BlueprintCallable, Category = "Dexterity|Stamina")
	void ConsumeGripStamina(float LoadMass_kg, float DeltaTimeSeconds);

	/** Consumes fine motor finger fitness during precision pipetting */
	UFUNCTION(BlueprintCallable, Category = "Dexterity|Motor")
	void ConsumeFingerFitness(float EffortCost);

	/** Calculates current instantaneous 2D procedural hand tremor displacement (mm) */
	UFUNCTION(BlueprintPure, Category = "Dexterity|Pipetting")
	FVector2D CalculatePipetteMeniscusOffset(float TargetVolume_uL) const;

	/** Returns effective scalar tremor amplitude in millimeters */
	UFUNCTION(BlueprintPure, Category = "Dexterity|Pipetting")
	float GetEffectiveTremorAmplitudeMM() const;

	/** Adds reputation points to a target faction */
	UFUNCTION(BlueprintCallable, Category = "Dexterity|Reputation")
	void AddReputation(EReputationFaction Faction, float Amount);

	/** Gets current reputation score for a faction */
	UFUNCTION(BlueprintPure, Category = "Dexterity|Reputation")
	float GetReputation(EReputationFaction Faction) const;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dexterity|State")
	FCharacterDexterityState DexterityState;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dexterity|Reputation")
	FScientificReputationProfile ReputationProfile;

	UPROPERTY(BlueprintAssignable, Category = "Dexterity|Events")
	FOnGripStaminaExhaustedSignature OnGripStaminaExhausted;

	UPROPERTY(BlueprintAssignable, Category = "Dexterity|Events")
	FOnReputationChangedSignature OnReputationChanged;

protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dexterity|Tuning")
	float StaminaRecoveryRate = 5.0f; // Points per second when rested

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dexterity|Tuning")
	float FingerFitnessRecoveryRate = 2.5f;

	UPROPERTY()
	float InternalOscillatorTime_s = 0.0f;
};
