// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#include "Laboratories/ContainmentAtmosphereVolume.h"

AContainmentAtmosphereVolume::AContainmentAtmosphereVolume()
{
	PrimaryActorTick.bCanEverTick = false;

	RootSceneComponent = CreateDefaultSubobject<USceneComponent>(TEXT("RootSceneComponent"));
	RootComponent = RootSceneComponent;

	// Ambient sea-level air defaults
	Pressure_mbar = 1013.25f;
	OxygenContent_ppm = 209500.0f;
	MoistureContent_ppm = 12000.0f;
	Temperature_Kelvin = 293.15f;
	LeadShielding_mm = 0.0f;
	PurgeState = EAtmospherePurgeState::AmbientAir;
}

void AContainmentAtmosphereVolume::PurgeInertGas(EWorkstationUtilityFlags GasType, float DurationSeconds)
{
	if (DurationSeconds <= 0.0f)
	{
		return;
	}

	// Exponential dilution kinetics based on purge duration
	const float DilutionFactor = FMath::Exp(-0.25f * DurationSeconds);

	OxygenContent_ppm = FMath::Max(0.01f, OxygenContent_ppm * DilutionFactor);
	MoistureContent_ppm = FMath::Max(0.01f, MoistureContent_ppm * DilutionFactor);

	if (GasType == EWorkstationUtilityFlags::InertArgonGas)
	{
		if (OxygenContent_ppm < 0.1f && MoistureContent_ppm < 0.1f)
		{
			PurgeState = EAtmospherePurgeState::InertArgonPurged;
		}
		else
		{
			PurgeState = EAtmospherePurgeState::PurgingActive;
		}
	}
	else if (GasType == EWorkstationUtilityFlags::DryNitrogenGas)
	{
		if (OxygenContent_ppm < 1.0f && MoistureContent_ppm < 1.0f)
		{
			PurgeState = EAtmospherePurgeState::InertNitrogenPurged;
		}
		else
		{
			PurgeState = EAtmospherePurgeState::PurgingActive;
		}
	}

	OnAtmosphereStateChanged.Broadcast(PurgeState);
}

void AContainmentAtmosphereVolume::EvacuateVacuum(float TargetPressure_mbar, float PumpSpeed_Lps)
{
	const float ClampedTarget = FMath::Clamp(TargetPressure_mbar, 1e-10f, 1013.25f);
	Pressure_mbar = ClampedTarget;

	// Partial pressures drop proportionally with total pressure
	const float PressureRatio = Pressure_mbar / 1013.25f;
	OxygenContent_ppm = FMath::Max(1e-6f, 209500.0f * PressureRatio);
	MoistureContent_ppm = FMath::Max(1e-6f, 12000.0f * PressureRatio);

	if (Pressure_mbar < 1e-6f)
	{
		PurgeState = EAtmospherePurgeState::UltraHighVacuum;
	}
	else
	{
		PurgeState = EAtmospherePurgeState::PurgingActive;
	}

	OnAtmosphereStateChanged.Broadcast(PurgeState);
}

void AContainmentAtmosphereVolume::VentToAtmosphere()
{
	Pressure_mbar = 1013.25f;
	OxygenContent_ppm = 209500.0f;
	MoistureContent_ppm = 12000.0f;
	Temperature_Kelvin = 293.15f;
	PurgeState = EAtmospherePurgeState::AmbientAir;

	OnAtmosphereStateChanged.Broadcast(PurgeState);
}

bool AContainmentAtmosphereVolume::IsInertAtmosphere() const
{
	return OxygenContent_ppm < 1.0f && MoistureContent_ppm < 1.0f;
}

bool AContainmentAtmosphereVolume::IsUltraHighVacuum() const
{
	return Pressure_mbar < 1e-6f;
}

float AContainmentAtmosphereVolume::ComputeAttenuatedDose(float UnshieldedDoseRate_mSv) const
{
	if (LeadShielding_mm <= 0.0f || UnshieldedDoseRate_mSv <= 0.0f)
	{
		return UnshieldedDoseRate_mSv;
	}

	// Linear attenuation coefficient mu for Lead (~0.115 mm^-1 for 662 keV Cs-137 gammas)
	constexpr float Mu_Lead = 0.115f;
	const float AttenuationFactor = FMath::Exp(-Mu_Lead * LeadShielding_mm);

	return UnshieldedDoseRate_mSv * AttenuationFactor;
}
