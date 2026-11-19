// Copyright (c) 2026 Mert Cobanoglu. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Safety/SafetyTypes.h"
#include "Safety/InjuryConditionTypes.h"
#include "Safety/PPEBarrierTypes.h"
#include "SafetyStateComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSafetyTransactionCompleted, const FSafetyTransactionResult&, Result);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnContaminationChanged, const FGameplayTag&, ZoneTag);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPlayerIncapacitated, EInjuryConditionType, TriggeringCondition);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnInjuryConditionUpdated, EInjuryConditionType, ConditionType, double, NewSeverity);

/**
 * Component attached to entities (Player, Companions, Lab Benches)
 * tracking localized contamination, bodily injury conditions, and capability debuffs.
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class LABCRAFT_API USafetyStateComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USafetyStateComponent();

	virtual void BeginPlay() override;

	/** Initialize or reset safety state to default clean conditions */
	UFUNCTION(BlueprintCallable, Category = "Safety")
	void InitializeSafetyState();

	// --- Track 1: Contamination Management ---

	/** Add or merge a contamination deposit on a body zone */
	UFUNCTION(BlueprintCallable, Category = "Safety|Contamination")
	void AddContaminationDeposit(const FContaminationDeposit& Deposit);

	/** Retrieve all active contamination deposits on a specific body zone */
	UFUNCTION(BlueprintCallable, Category = "Safety|Contamination")
	TArray<FContaminationDeposit> GetContaminationDepositsForZone(const FGameplayTag& ZoneTag) const;

	/** Retrieve all deposits filtered by category (Chemical, Biological, Radiological) */
	UFUNCTION(BlueprintCallable, Category = "Safety|Contamination")
	TArray<FContaminationDeposit> GetContaminationDepositsByCategory(EContaminationCategory Category) const;

	/** Get all active contamination deposits across all zones */
	UFUNCTION(BlueprintCallable, Category = "Safety|Contamination")
	const TArray<FContaminationDeposit>& GetAllContaminationDeposits() const;

	/** Clear all contamination from a specific body zone (e.g. via decontamination wash) */
	UFUNCTION(BlueprintCallable, Category = "Safety|Contamination")
	int32 ClearContaminationForZone(const FGameplayTag& ZoneTag);

	/** Clear all contamination across all zones */
	UFUNCTION(BlueprintCallable, Category = "Safety|Contamination")
	void ClearAllContamination();

	// --- Quarantine & Telemetry ---

	/** Get count of quarantined/corrupted safety events rejected by Step 1 validation */
	UFUNCTION(BlueprintCallable, Category = "Safety|Quarantine")
	int32 GetQuarantinedEventCount() const { return QuarantinedEventCount; }

	/** Increment quarantine counter */
	void IncrementQuarantinedEventCount() { ++QuarantinedEventCount; }

	// --- Track 2: Six-Condition Bodily Injury System ---

	/** Get all 6 bodily injury condition records */
	UFUNCTION(BlueprintCallable, Category = "Safety|Injury")
	const TArray<FInjuryConditionRecord>& GetAllInjuryConditions() const { return InjuryConditions; }

	/** Retrieve a specific injury condition record by type */
	UFUNCTION(BlueprintCallable, Category = "Safety|Injury")
	bool GetInjuryCondition(EInjuryConditionType ConditionType, FInjuryConditionRecord& OutRecord) const;

	/** Set condition severity directly and update debuffs */
	UFUNCTION(BlueprintCallable, Category = "Safety|Injury")
	void SetConditionSeverity(EInjuryConditionType ConditionType, double Severity);

	/** Apply chemical corrosive exposure following logarithmic tissue kinetics */
	UFUNCTION(BlueprintCallable, Category = "Safety|Injury")
	void ApplyCorrosiveExposure(
		EInjuryConditionType ConditionType,
		double ExposureDurationSeconds,
		double ConcentrationMolar,
		double TauTissue,
		double CRef = 1.0,
		double SMax = 100.0);

	/** Apply toxic airborne vapor exposure exceeding IDLH threshold */
	UFUNCTION(BlueprintCallable, Category = "Safety|Injury")
	void ApplyInhalationVaporExposure(
		double VaporPpm,
		double IdlhPpm,
		double ExposureDurationSeconds,
		double BreathingRateLPerMin = 20.0);

	/** Get current player consciousness state (Conscious, Dazed, Incapacitated) */
	UFUNCTION(BlueprintCallable, Category = "Safety|Consciousness")
	EPlayerConsciousnessState GetConsciousnessState() const { return CurrentConsciousness; }

	/** Aggregate dexterity tremor jitter amplitude [0.0, 1.0] across all active injuries */
	UFUNCTION(BlueprintCallable, Category = "Safety|Debuffs")
	double GetAggregateDexterityTremorAmplitude() const;

	/** Aggregate visual blur intensity [0.0, 1.0] across ocular and systemic conditions */
	UFUNCTION(BlueprintCallable, Category = "Safety|Debuffs")
	double GetAggregateVisualBlurIntensity() const;

	/** Aggregate stamina drain multiplier [1.0, 2.5] */
	UFUNCTION(BlueprintCallable, Category = "Safety|Debuffs")
	double GetAggregateStaminaDrainMultiplier() const;

	// --- Track 3 / Equipment: PPE Barrier Management ---

	/** Equip a protective barrier layer on this character */
	UFUNCTION(BlueprintCallable, Category = "Safety|PPE")
	void EquipPPELayer(const FPPELayerState& LayerState);

	/** Unequip a protective barrier layer by identifier */
	UFUNCTION(BlueprintCallable, Category = "Safety|PPE")
	bool UnequipPPELayer(FName PPEIdentifier);

	/** Retrieve all currently equipped PPE layers */
	UFUNCTION(BlueprintCallable, Category = "Safety|PPE")
	const TArray<FPPELayerState>& GetEquippedPPELayers() const { return EquippedPPELayers; }

	/** Compute current stacked attenuation for a specific body zone */
	UFUNCTION(BlueprintCallable, Category = "Safety|PPE")
	double GetEffectiveZoneAttenuation(const FGameplayTag& ZoneTag, double MaxCap = 1.0) const;

	/** Degrade durability of all exposed PPE layers contacting a chemical species */
	UFUNCTION(BlueprintCallable, Category = "Safety|PPE")
	void TickPPEDurability(FName ExposureSpecies, double DeltaTimeSeconds, double ConcentrationMolar = 1.0);

	// --- Creative Mode & Immunity ---

	UFUNCTION(BlueprintCallable, Category = "Safety|Creative")
	void SetImmuneToInjuries(bool bImmune) { bImmuneToInjuries = bImmune; }

	UFUNCTION(BlueprintPure, Category = "Safety|Creative")
	bool IsImmuneToInjuries() const { return bImmuneToInjuries; }

	// --- Track 1 Extensions ---

	UFUNCTION(BlueprintCallable, Category = "Safety|Contamination")
	void DepositContamination(EContaminationCategory Category, double Load, FName Species);

	UFUNCTION(BlueprintPure, Category = "Safety|Contamination")
	double GetContaminationTrackLoad(EContaminationCategory Category) const;

	UFUNCTION(BlueprintCallable, Category = "Safety|Contamination")
	void SetContaminationTrackLoad(EContaminationCategory Category, double NewLoad);

	// --- Track 2 Extensions & Direct Injury Handlers ---

	UFUNCTION(BlueprintCallable, Category = "Safety|Injury")
	void ApplyThermalBurn(const FGameplayTag& ZoneTag, double HeatFluxKw, double BarrierAttenuation = 0.0);

	UFUNCTION(BlueprintCallable, Category = "Safety|Injury")
	void ApplyChemicalCorrosion(const FGameplayTag& ZoneTag, double ContactMoles, double BarrierAttenuation = 0.0);

	UFUNCTION(BlueprintCallable, Category = "Safety|Injury")
	void ApplyToxicInhalation(double VaporMoles, double BarrierAttenuation = 0.0);

	UFUNCTION(BlueprintCallable, Category = "Safety|Injury")
	void EvaluateIncapacitation();

	UFUNCTION(BlueprintPure, Category = "Safety|Injury")
	bool IsIncapacitated() const { return CurrentConsciousness == EPlayerConsciousnessState::Incapacitated; }

	UFUNCTION(BlueprintPure, Category = "Safety|Injury")
	double GetInjurySeverity(EInjuryConditionType ConditionType) const;

	UFUNCTION(BlueprintPure, Category = "Safety|Injury")
	bool IsCorrosionActiveOnZone(const FGameplayTag& ZoneTag) const;

	UFUNCTION(BlueprintCallable, Category = "Safety|Injury")
	void SetCorrosionActiveOnZone(const FGameplayTag& ZoneTag, bool bActive);

	UFUNCTION(BlueprintCallable, Category = "Safety|Injury")
	void HaltCorrosionOnZone(const FGameplayTag& ZoneTag);

	UFUNCTION(BlueprintCallable, Category = "Safety|Injury")
	void HaltAllActiveCorrosion();

	UFUNCTION(BlueprintCallable, Category = "Safety|Consciousness")
	void SetConsciousnessState(EPlayerConsciousnessState NewState);

	// --- Backward-Compatible Simulated Interface ---

	/** Legacy / test hook: Set condition severity by name */
	UFUNCTION(BlueprintCallable, Category = "Safety|Injury")
	void SetSimulatedConditionSeverity(FName ConditionName, double Severity);

	/** Legacy / test hook: Get condition severity by name */
	UFUNCTION(BlueprintCallable, Category = "Safety|Injury")
	double GetSimulatedConditionSeverity(FName ConditionName) const;

	// --- Delegates ---

	UPROPERTY(BlueprintAssignable, Category = "Safety|Events")
	FOnSafetyTransactionCompleted OnSafetyTransactionCompleted;

	UPROPERTY(BlueprintAssignable, Category = "Safety|Events")
	FOnContaminationChanged OnContaminationChanged;

	UPROPERTY(BlueprintAssignable, Category = "Safety|Events")
	FOnPlayerIncapacitated OnPlayerIncapacitated;

	UPROPERTY(BlueprintAssignable, Category = "Safety|Events")
	FOnInjuryConditionUpdated OnInjuryConditionUpdated;

private:
	/** Track 1: Active localized contamination deposits */
	UPROPERTY(VisibleAnywhere, Category = "Safety|Contamination")
	TArray<FContaminationDeposit> ActiveDeposits;

	/** Track 2: Exactly 6 independent bodily injury condition records */
	UPROPERTY(VisibleAnywhere, Category = "Safety|Injury")
	TArray<FInjuryConditionRecord> InjuryConditions;

	/** Cumulative systemic toxicity load */
	UPROPERTY(VisibleAnywhere, Category = "Safety|Injury")
	double CumulativeSystemicToxicity = 0.0;

	/** Current consciousness state */
	UPROPERTY(VisibleAnywhere, Category = "Safety|Consciousness")
	EPlayerConsciousnessState CurrentConsciousness = EPlayerConsciousnessState::Conscious;

	/** Diagnostic quarantine counter */
	UPROPERTY(VisibleAnywhere, Category = "Safety|Quarantine")
	int32 QuarantinedEventCount = 0;

	/** Equipped PPE barrier layers protecting this entity */
	UPROPERTY(VisibleAnywhere, Category = "Safety|PPE")
	TArray<FPPELayerState> EquippedPPELayers;

	/** Creative Mode safety bypass: physical simulation runs but injuries are ignored */
	UPROPERTY(VisibleAnywhere, Category = "Safety|Creative")
	bool bImmuneToInjuries = false;

	/** Body zones currently suffering active ongoing chemical corrosion */
	UPROPERTY(VisibleAnywhere, Category = "Safety|Injury")
	TArray<FGameplayTag> ActiveCorrosionZones;

	void UpdateConsciousnessAndDebuffs();
};
