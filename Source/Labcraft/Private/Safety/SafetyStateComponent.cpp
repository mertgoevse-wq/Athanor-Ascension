// Copyright (c) 2026 Mert Cobanoglu. All Rights Reserved.

#include "Safety/SafetyStateComponent.h"
#include "Safety/InjuryConditionEvaluator.h"
#include "Safety/PPEBarrierEvaluator.h"

namespace
{
	EInjuryConditionType MapNameToConditionType(FName Name)
	{
		const FString NameStr = Name.ToString();
		if (NameStr.Contains(TEXT("Thermal"))) return EInjuryConditionType::ThermalBurn;
		if (NameStr.Contains(TEXT("Corros")) || NameStr.Contains(TEXT("Chem"))) return EInjuryConditionType::ChemicalCorrosion;
		if (NameStr.Contains(TEXT("Inhal"))) return EInjuryConditionType::InhalationInjury;
		if (NameStr.Contains(TEXT("Ocul")) || NameStr.Contains(TEXT("Eye"))) return EInjuryConditionType::OcularTrauma;
		if (NameStr.Contains(TEXT("Glass")) || NameStr.Contains(TEXT("Lacerat"))) return EInjuryConditionType::GlassLaceration;
		return EInjuryConditionType::AcuteSystemicToxicity;
	}
}

USafetyStateComponent::USafetyStateComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	QuarantinedEventCount = 0;
	CurrentConsciousness = EPlayerConsciousnessState::Conscious;
	CumulativeSystemicToxicity = 0.0;
}

void USafetyStateComponent::BeginPlay()
{
	Super::BeginPlay();
	InitializeSafetyState();
}

void USafetyStateComponent::InitializeSafetyState()
{
	ActiveDeposits.Empty();
	InjuryConditions.Empty();
	EquippedPPELayers.Empty();
	QuarantinedEventCount = 0;
	CumulativeSystemicToxicity = 0.0;
	CurrentConsciousness = EPlayerConsciousnessState::Conscious;

	// Initialize exactly 6 independent physiological injury condition records
	const TArray<TPair<EInjuryConditionType, FName>> ConditionTypes = {
		{ EInjuryConditionType::ThermalBurn, TEXT("ThermalBurn") },
		{ EInjuryConditionType::ChemicalCorrosion, TEXT("ChemicalCorrosion") },
		{ EInjuryConditionType::InhalationInjury, TEXT("InhalationInjury") },
		{ EInjuryConditionType::OcularTrauma, TEXT("OcularTrauma") },
		{ EInjuryConditionType::GlassLaceration, TEXT("GlassLaceration") },
		{ EInjuryConditionType::AcuteSystemicToxicity, TEXT("AcuteSystemicToxicity") }
	};

	for (const auto& Pair : ConditionTypes)
	{
		FInjuryConditionRecord Record;
		Record.ConditionType = Pair.Key;
		Record.ConditionName = Pair.Value;
		Record.CurrentSeverity = 0.0;
		Record.PeakSeverity = 0.0;
		Record.OnsetTimestamp = 0.0;
		Record.LastExposureTimestamp = 0.0;
		Record.bIsActiveExposure = false;
		Record.ActiveDebuffs.StaminaDrainMultiplier = 1.0;
		Record.ActiveDebuffs.VisualBlurIntensity = 0.0;
		Record.ActiveDebuffs.DexterityTremorAmplitude = 0.0;
		Record.ActiveDebuffs.MovementSpeedMultiplier = 1.0;

		InjuryConditions.Add(Record);
	}
}

void USafetyStateComponent::AddContaminationDeposit(const FContaminationDeposit& NewDeposit)
{
	bool bMerged = false;
	for (FContaminationDeposit& Existing : ActiveDeposits)
	{
		if (Existing.ZoneTag == NewDeposit.ZoneTag &&
			Existing.Category == NewDeposit.Category &&
			Existing.SpeciesIdentifier == NewDeposit.SpeciesIdentifier)
		{
			Existing.ContaminantMoles += NewDeposit.ContaminantMoles;
			Existing.ContaminantMassGrams += NewDeposit.ContaminantMassGrams;
			Existing.ActivityBecquerels += NewDeposit.ActivityBecquerels;
			Existing.TimestampSeconds = FMath::Max(Existing.TimestampSeconds, NewDeposit.TimestampSeconds);
			bMerged = true;
			break;
		}
	}

	if (!bMerged)
	{
		ActiveDeposits.Add(NewDeposit);
	}

	OnContaminationChanged.Broadcast(NewDeposit.ZoneTag);
}

TArray<FContaminationDeposit> USafetyStateComponent::GetContaminationDepositsForZone(const FGameplayTag& ZoneTag) const
{
	TArray<FContaminationDeposit> Result;
	for (const FContaminationDeposit& Deposit : ActiveDeposits)
	{
		if (Deposit.ZoneTag.MatchesTag(ZoneTag))
		{
			Result.Add(Deposit);
		}
	}
	return Result;
}

TArray<FContaminationDeposit> USafetyStateComponent::GetContaminationDepositsByCategory(EContaminationCategory Category) const
{
	TArray<FContaminationDeposit> Result;
	for (const FContaminationDeposit& Deposit : ActiveDeposits)
	{
		if (Deposit.Category == Category)
		{
			Result.Add(Deposit);
		}
	}
	return Result;
}

const TArray<FContaminationDeposit>& USafetyStateComponent::GetAllContaminationDeposits() const
{
	return ActiveDeposits;
}

int32 USafetyStateComponent::ClearContaminationForZone(const FGameplayTag& ZoneTag)
{
	const int32 InitialCount = ActiveDeposits.Num();
	ActiveDeposits.RemoveAll([&ZoneTag](const FContaminationDeposit& Deposit)
	{
		return Deposit.ZoneTag.MatchesTag(ZoneTag);
	});

	const int32 ClearedCount = InitialCount - ActiveDeposits.Num();
	if (ClearedCount > 0)
	{
		OnContaminationChanged.Broadcast(ZoneTag);
	}

	return ClearedCount;
}

void USafetyStateComponent::ClearAllContamination()
{
	ActiveDeposits.Empty();
	OnContaminationChanged.Broadcast(FGameplayTag::EmptyTag);
}

bool USafetyStateComponent::GetInjuryCondition(EInjuryConditionType ConditionType, FInjuryConditionRecord& OutRecord) const
{
	for (const FInjuryConditionRecord& Rec : InjuryConditions)
	{
		if (Rec.ConditionType == ConditionType)
		{
			OutRecord = Rec;
			return true;
		}
	}
	return false;
}

void USafetyStateComponent::SetConditionSeverity(EInjuryConditionType ConditionType, double Severity)
{
	for (FInjuryConditionRecord& Rec : InjuryConditions)
	{
		if (Rec.ConditionType == ConditionType)
		{
			Rec.CurrentSeverity = FMath::Clamp(Severity, 0.0, 100.0);
			Rec.PeakSeverity = FMath::Max(Rec.PeakSeverity, Rec.CurrentSeverity);
			UInjuryConditionEvaluator::UpdateConditionDebuffs(Rec);

			OnInjuryConditionUpdated.Broadcast(ConditionType, Rec.CurrentSeverity);
			break;
		}
	}

	UpdateConsciousnessAndDebuffs();
}

void USafetyStateComponent::ApplyCorrosiveExposure(
	EInjuryConditionType ConditionType,
	double ExposureDurationSeconds,
	double ConcentrationMolar,
	double TauTissue,
	double CRef,
	double SMax)
{
	const double CalculatedSeverity = UInjuryConditionEvaluator::ComputeCorrosiveKinetics(
		ExposureDurationSeconds, ConcentrationMolar, TauTissue, CRef, SMax);

	SetConditionSeverity(ConditionType, CalculatedSeverity);
}

void USafetyStateComponent::ApplyInhalationVaporExposure(
	double VaporPpm,
	double IdlhPpm,
	double ExposureDurationSeconds,
	double BreathingRateLPerMin)
{
	const double DoseIncrement = UInjuryConditionEvaluator::EvaluateInhalationDose(
		VaporPpm, IdlhPpm, ExposureDurationSeconds, BreathingRateLPerMin);

	for (FInjuryConditionRecord& Rec : InjuryConditions)
	{
		if (Rec.ConditionType == EInjuryConditionType::InhalationInjury)
		{
			const double NewSev = FMath::Clamp(Rec.CurrentSeverity + DoseIncrement, 0.0, 100.0);
			SetConditionSeverity(EInjuryConditionType::InhalationInjury, NewSev);
			break;
		}
	}
}

double USafetyStateComponent::GetAggregateDexterityTremorAmplitude() const
{
	double MaxTremor = 0.0;
	for (const FInjuryConditionRecord& Rec : InjuryConditions)
	{
		MaxTremor = FMath::Max(MaxTremor, Rec.ActiveDebuffs.DexterityTremorAmplitude);
	}
	return MaxTremor;
}

double USafetyStateComponent::GetAggregateVisualBlurIntensity() const
{
	double MaxBlur = 0.0;
	for (const FInjuryConditionRecord& Rec : InjuryConditions)
	{
		MaxBlur = FMath::Max(MaxBlur, Rec.ActiveDebuffs.VisualBlurIntensity);
	}
	return MaxBlur;
}

double USafetyStateComponent::GetAggregateStaminaDrainMultiplier() const
{
	double MaxMultiplier = 1.0;
	for (const FInjuryConditionRecord& Rec : InjuryConditions)
	{
		MaxMultiplier = FMath::Max(MaxMultiplier, Rec.ActiveDebuffs.StaminaDrainMultiplier);
	}
	return MaxMultiplier;
}

void USafetyStateComponent::UpdateConsciousnessAndDebuffs()
{
	const EPlayerConsciousnessState PrevState = CurrentConsciousness;
	CurrentConsciousness = UInjuryConditionEvaluator::EvaluateConsciousness(InjuryConditions, CumulativeSystemicToxicity);

	if (CurrentConsciousness == EPlayerConsciousnessState::Incapacitated && PrevState != EPlayerConsciousnessState::Incapacitated)
	{
		EInjuryConditionType TriggeringType = EInjuryConditionType::AcuteSystemicToxicity;
		for (const FInjuryConditionRecord& Rec : InjuryConditions)
		{
			if (Rec.CurrentSeverity >= 100.0)
			{
				TriggeringType = Rec.ConditionType;
				break;
			}
		}

		OnPlayerIncapacitated.Broadcast(TriggeringType);
	}
}

void USafetyStateComponent::SetSimulatedConditionSeverity(FName ConditionName, double Severity)
{
	const EInjuryConditionType MappedType = MapNameToConditionType(ConditionName);
	SetConditionSeverity(MappedType, Severity);
}

double USafetyStateComponent::GetSimulatedConditionSeverity(FName ConditionName) const
{
	const EInjuryConditionType MappedType = MapNameToConditionType(ConditionName);
	FInjuryConditionRecord Rec;
	if (GetInjuryCondition(MappedType, Rec))
	{
		return Rec.CurrentSeverity;
	}
	return 0.0;
}

void USafetyStateComponent::EquipPPELayer(const FPPELayerState& LayerState)
{
	EquippedPPELayers.RemoveAll([&](const FPPELayerState& Layer) {
		return Layer.PPEIdentifier == LayerState.PPEIdentifier;
	});

	EquippedPPELayers.Add(LayerState);
}

bool USafetyStateComponent::UnequipPPELayer(FName PPEIdentifier)
{
	const int32 Removed = EquippedPPELayers.RemoveAll([&](const FPPELayerState& Layer) {
		return Layer.PPEIdentifier == PPEIdentifier;
	});
	return Removed > 0;
}

double USafetyStateComponent::GetEffectiveZoneAttenuation(const FGameplayTag& ZoneTag, double MaxCap) const
{
	return UPPEBarrierEvaluator::ComputeMultiLayerZoneAttenuation(EquippedPPELayers, ZoneTag, MaxCap);
}

void USafetyStateComponent::TickPPEDurability(FName ExposureSpecies, double DeltaTimeSeconds, double ConcentrationMolar)
{
	for (FPPELayerState& Layer : EquippedPPELayers)
	{
		if (Layer.bIsEquipped && !Layer.bIsBreached)
		{
			UPPEBarrierEvaluator::TickPPEDurabilityDegradation(Layer, ExposureSpecies, DeltaTimeSeconds, ConcentrationMolar);
		}
	}
}

void USafetyStateComponent::DepositContamination(EContaminationCategory Category, double Load, FName Species)
{
	for (FContaminationDeposit& Dep : ActiveDeposits)
	{
		if (Dep.Category == Category)
		{
			Dep.ContaminantMassGrams += Load;
			return;
		}
	}

	FContaminationDeposit NewDep;
	NewDep.Category = Category;
	NewDep.SpeciesIdentifier = Species;
	NewDep.ContaminantMassGrams = Load;
	NewDep.ZoneTag = FGameplayTag::RequestGameplayTag(FName("Zone.Player.Head.Face"));
	ActiveDeposits.Add(NewDep);
}

double USafetyStateComponent::GetContaminationTrackLoad(EContaminationCategory Category) const
{
	double TotalLoad = 0.0;
	for (const FContaminationDeposit& Dep : ActiveDeposits)
	{
		if (Dep.Category == Category)
		{
			TotalLoad += Dep.ContaminantMassGrams;
		}
	}
	return TotalLoad;
}

void USafetyStateComponent::SetContaminationTrackLoad(EContaminationCategory Category, double NewLoad)
{
	const double CurrentLoad = GetContaminationTrackLoad(Category);
	if (CurrentLoad > 0.0)
	{
		const double Ratio = NewLoad / CurrentLoad;
		for (FContaminationDeposit& Dep : ActiveDeposits)
		{
			if (Dep.Category == Category)
			{
				Dep.ContaminantMassGrams *= Ratio;
			}
		}
	}
	else if (NewLoad > 0.0)
	{
		DepositContamination(Category, NewLoad, FName("ChemicalResidue"));
	}
}

void USafetyStateComponent::ApplyThermalBurn(const FGameplayTag& ZoneTag, double HeatFluxKw, double BarrierAttenuation)
{
	if (bImmuneToInjuries) return;

	const double EffectiveHeat = HeatFluxKw * (1.0 - FMath::Clamp(BarrierAttenuation, 0.0, 1.0));
	FInjuryConditionRecord Rec;
	if (GetInjuryCondition(EInjuryConditionType::ThermalBurn, Rec))
	{
		SetConditionSeverity(EInjuryConditionType::ThermalBurn, Rec.CurrentSeverity + EffectiveHeat);
	}
}

void USafetyStateComponent::ApplyChemicalCorrosion(const FGameplayTag& ZoneTag, double ContactMoles, double BarrierAttenuation)
{
	if (bImmuneToInjuries) return;

	const double EffectiveMoles = ContactMoles * (1.0 - FMath::Clamp(BarrierAttenuation, 0.0, 1.0));
	FInjuryConditionRecord Rec;
	if (GetInjuryCondition(EInjuryConditionType::ChemicalCorrosion, Rec))
	{
		SetConditionSeverity(EInjuryConditionType::ChemicalCorrosion, Rec.CurrentSeverity + EffectiveMoles);
	}
	ActiveCorrosionZones.AddUnique(ZoneTag);
}

void USafetyStateComponent::ApplyToxicInhalation(double VaporMoles, double BarrierAttenuation)
{
	if (bImmuneToInjuries) return;

	const double EffectiveMoles = VaporMoles * (1.0 - FMath::Clamp(BarrierAttenuation, 0.0, 1.0));
	CumulativeSystemicToxicity += EffectiveMoles;
	FInjuryConditionRecord Rec;
	if (GetInjuryCondition(EInjuryConditionType::AcuteSystemicToxicity, Rec))
	{
		SetConditionSeverity(EInjuryConditionType::AcuteSystemicToxicity, Rec.CurrentSeverity + EffectiveMoles);
	}
}

void USafetyStateComponent::EvaluateIncapacitation()
{
	if (bImmuneToInjuries)
	{
		CurrentConsciousness = EPlayerConsciousnessState::Conscious;
		return;
	}

	UpdateConsciousnessAndDebuffs();
}

double USafetyStateComponent::GetInjurySeverity(EInjuryConditionType ConditionType) const
{
	FInjuryConditionRecord Rec;
	if (GetInjuryCondition(ConditionType, Rec))
	{
		return Rec.CurrentSeverity;
	}
	return 0.0;
}

bool USafetyStateComponent::IsCorrosionActiveOnZone(const FGameplayTag& ZoneTag) const
{
	return ActiveCorrosionZones.Contains(ZoneTag);
}

void USafetyStateComponent::SetCorrosionActiveOnZone(const FGameplayTag& ZoneTag, bool bActive)
{
	if (bActive)
	{
		ActiveCorrosionZones.AddUnique(ZoneTag);
	}
	else
	{
		ActiveCorrosionZones.Remove(ZoneTag);
	}
}

void USafetyStateComponent::HaltCorrosionOnZone(const FGameplayTag& ZoneTag)
{
	ActiveCorrosionZones.Remove(ZoneTag);
}

void USafetyStateComponent::HaltAllActiveCorrosion()
{
	ActiveCorrosionZones.Empty();
}

void USafetyStateComponent::SetConsciousnessState(EPlayerConsciousnessState NewState)
{
	CurrentConsciousness = NewState;
}


