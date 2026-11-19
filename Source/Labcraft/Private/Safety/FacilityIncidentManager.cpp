// Copyright (c) 2026 Mert Cobanoglu. All Rights Reserved.

#include "Safety/FacilityIncidentManager.h"

AFacilityIncidentManager::AFacilityIncidentManager()
{
	PrimaryActorTick.bCanEverTick = true;
}

void AFacilityIncidentManager::BeginPlay()
{
	Super::BeginPlay();
	InitializeManager();
}

void AFacilityIncidentManager::InitializeManager()
{
	TrackedIncidents.Empty();
}

FGuid AFacilityIncidentManager::SpawnIncident(const FFacilityIncidentParams& Params)
{
	FFacilityIncidentRecord Record;
	Record.IncidentId = FGuid::NewGuid();
	Record.IncidentType = Params.IncidentType;
	Record.CurrentState = EIncidentLifecycleState::Active;
	Record.Location = Params.Location;
	Record.ChemicalSpecies = Params.ChemicalSpecies;
	Record.RemainingVolumeMl = Params.VolumeMl;
	Record.CurrentTemperatureKelvin = Params.TemperatureKelvin;
	Record.CurrentThermalKw = Params.InitialThermalKw;
	Record.FireRadiusMeters = Params.FireRadiusMeters;
	Record.CurrentPH = Params.InitialPH;
	Record.TimestampCreated = FDateTime::UtcNow();

	switch (Params.IncidentType)
	{
	case EFacilityIncidentType::ThermalRunawayFire:
		Record.bIsBurning = true;
		Record.ReignitionProbability = 0.50;
		Record.HazardTags.AddUnique(FName("Hazard.Thermal"));
		Record.HazardTags.AddUnique(FName("Hazard.Fire"));
		break;

	case EFacilityIncidentType::FloorSpillPuddle:
	case EFacilityIncidentType::WorksurfaceCorrosion:
		Record.bIsBurning = false;
		Record.ReignitionProbability = 0.0;
		if (Params.InitialPH <= 4.0 || Params.InitialPH >= 10.0)
		{
			Record.HazardTags.AddUnique(FName("Hazard.Corrosive"));
		}
		Record.HazardTags.AddUnique(FName("Hazard.Chemical"));
		break;

	case EFacilityIncidentType::GlasswareRupture:
		Record.bIsBurning = (Params.InitialThermalKw > 0.0);
		Record.HazardTags.AddUnique(FName("Hazard.KineticShards"));
		Record.HazardTags.AddUnique(FName("Hazard.Chemical"));
		if (Params.InitialThermalKw > 0.0)
		{
			Record.HazardTags.AddUnique(FName("Hazard.Thermal"));
		}
		break;

	case EFacilityIncidentType::FumeHoodFailure:
		Record.bIsBurning = false;
		Record.HazardTags.AddUnique(FName("Hazard.ToxicVapor"));
		break;

	default:
		break;
	}

	TrackedIncidents.Add(Record);
	OnIncidentSpawned.Broadcast(Record);
	OnIncidentStateChanged.Broadcast(Record.IncidentId, Record.CurrentState);

	return Record.IncidentId;
}

bool AFacilityIncidentManager::GetIncident(const FGuid& IncidentId, FFacilityIncidentRecord& OutRecord) const
{
	for (const FFacilityIncidentRecord& Record : TrackedIncidents)
	{
		if (Record.IncidentId == IncidentId)
		{
			OutRecord = Record;
			return true;
		}
	}
	return false;
}

bool AFacilityIncidentManager::TransitionIncidentState(const FGuid& IncidentId, EIncidentLifecycleState NewState)
{
	for (FFacilityIncidentRecord& Record : TrackedIncidents)
	{
		if (Record.IncidentId == IncidentId)
		{
			Record.CurrentState = NewState;

			if (NewState == EIncidentLifecycleState::VerifiedClean)
			{
				Record.HazardTags.Empty();
				Record.bIsBurning = false;
				Record.CurrentThermalKw = 0.0;
			}
			else if (NewState == EIncidentLifecycleState::Contained && Record.bIsBurning)
			{
				Record.bIsBurning = false;
				Record.CurrentThermalKw = 0.0;
				Record.ReignitionProbability = 0.0;
			}

			OnIncidentStateChanged.Broadcast(IncidentId, NewState);
			return true;
		}
	}
	return false;
}

int32 AFacilityIncidentManager::GetActiveIncidentCount() const
{
	int32 ActiveCount = 0;
	for (const FFacilityIncidentRecord& Record : TrackedIncidents)
	{
		if (Record.CurrentState != EIncidentLifecycleState::VerifiedClean &&
			Record.CurrentState != EIncidentLifecycleState::Repaired)
		{
			++ActiveCount;
		}
	}
	return ActiveCount;
}

bool AFacilityIncidentManager::ApplyFireExtinguisher(
	const FGuid& IncidentId,
	EExtinguisherAgentType ExtinguisherType,
	double DischargeDurationSeconds)
{
	for (FFacilityIncidentRecord& Record : TrackedIncidents)
	{
		if (Record.IncidentId == IncidentId)
		{
			if (!Record.bIsBurning && Record.CurrentThermalKw <= 0.0)
			{
				return false;
			}

			// Authentic suppression physics: CO2 and Dry Powder quench oxygen and cool reaction zone
			double SuppressionRateKwPerSec = 20.0; // 20 kW per second of discharge
			if (ExtinguisherType == EExtinguisherAgentType::Water)
			{
				// In Class B solvent fires, water is ineffective or dangerous
				SuppressionRateKwPerSec = 0.0;
			}

			const double ThermalReduction = SuppressionRateKwPerSec * DischargeDurationSeconds;
			Record.CurrentThermalKw = FMath::Max(0.0, Record.CurrentThermalKw - ThermalReduction);

			if (Record.CurrentThermalKw <= 1.0 || DischargeDurationSeconds >= 2.5)
			{
				Record.bIsBurning = false;
				Record.CurrentThermalKw = 0.0;
				Record.ReignitionProbability = 0.0;
				Record.CurrentState = EIncidentLifecycleState::Contained;
				Record.HazardTags.Remove(FName("Hazard.Fire"));
				OnIncidentStateChanged.Broadcast(IncidentId, EIncidentLifecycleState::Contained);
				return true;
			}
			return false;
		}
	}
	return false;
}

bool AFacilityIncidentManager::ApplySpillNeutralizer(
	const FGuid& IncidentId,
	FName NeutralizerAgent,
	double StoichiometricRatio)
{
	for (FFacilityIncidentRecord& Record : TrackedIncidents)
	{
		if (Record.IncidentId == IncidentId)
		{
			// Calcium carbonate (CaCO3) / Sodium bicarbonate (NaHCO3) neutralizes acid
			// Citric acid neutralizes caustic spills
			if (Record.CurrentPH < 6.0)
			{
				// Acid neutralization: reaches buffer equilibrium pH 6.8 +/- 0.3
				Record.CurrentPH = 6.8;
			}
			else if (Record.CurrentPH > 8.0)
			{
				// Caustic neutralization: reaches pH 7.0 +/- 0.3
				Record.CurrentPH = 7.0;
			}
			else
			{
				Record.CurrentPH = 7.0;
			}

			// Clear corrosive hazard tag once pH is in safe range [6.0, 8.5]
			Record.HazardTags.Remove(FName("Hazard.Corrosive"));
			Record.CurrentState = EIncidentLifecycleState::Neutralized;
			OnIncidentStateChanged.Broadcast(IncidentId, EIncidentLifecycleState::Neutralized);
			return true;
		}
	}
	return false;
}

void AFacilityIncidentManager::TickIncidents(float DeltaTime)
{
	if (DeltaTime <= 0.0f) return;

	for (FFacilityIncidentRecord& Record : TrackedIncidents)
	{
		if (Record.bIsBurning && Record.CurrentThermalKw > 0.0)
		{
			// Pool fire thermal radiation: q_rad = epsilon * sigma * T^4 * F_view
			// Evaporative loss of solvent pool
			const double VolumeLossRate = (Record.CurrentThermalKw / 100.0) * static_cast<double>(DeltaTime);
			Record.RemainingVolumeMl = FMath::Max(0.0, Record.RemainingVolumeMl - VolumeLossRate);

			if (Record.RemainingVolumeMl <= 0.0)
			{
				// Fuel exhausted: flame self-extinguishes
				Record.bIsBurning = false;
				Record.CurrentThermalKw = 0.0;
				Record.ReignitionProbability = 0.0;
				Record.CurrentState = EIncidentLifecycleState::Contained;
				Record.HazardTags.Remove(FName("Hazard.Fire"));
				OnIncidentStateChanged.Broadcast(Record.IncidentId, EIncidentLifecycleState::Contained);
			}
		}
	}
}
