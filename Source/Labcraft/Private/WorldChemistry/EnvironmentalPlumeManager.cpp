// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#include "WorldChemistry/EnvironmentalPlumeManager.h"

void UEnvironmentalPlumeManager::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	ActivePuffs.Empty();
}

void UEnvironmentalPlumeManager::Deinitialize()
{
	ActivePuffs.Empty();
	Super::Deinitialize();
}

void UEnvironmentalPlumeManager::ReleaseGasPuff(const FString& VaporID, const FVector& Origin, float ReleasedMoles, const FVector& InitialVelocity, float MolecularWeight)
{
	if (ReleasedMoles <= 0.0f)
	{
		return;
	}

	FAtmosphericGasPuff NewPuff;
	NewPuff.ChemicalVaporID = VaporID;
	NewPuff.Centroid = Origin;
	NewPuff.DriftVelocity = InitialVelocity;
	NewPuff.RemainingMoles = ReleasedMoles;
	NewPuff.InitialSigma_cm = 25.0f;
	NewPuff.EddyDiffusion_cm2_per_s = 200.0f;
	NewPuff.ElapsedTime_s = 0.0f;
	NewPuff.MolecularWeight_g_per_mol = MolecularWeight;

	ActivePuffs.Add(NewPuff);
}

void UEnvironmentalPlumeManager::StepPlumeSimulation(float DeltaTimeSeconds)
{
	if (DeltaTimeSeconds <= 0.0f || ActivePuffs.Num() == 0)
	{
		return;
	}

	const float LambdaHVAC = HVAC_AirChangesPerHour / 3600.0f;
	const FVector AmbientWindVector = AmbientDraftDirection.GetSafeNormal() * AmbientWindSpeed_cm_s;

	for (FAtmosphericGasPuff& Puff : ActivePuffs)
	{
		Puff.ElapsedTime_s += DeltaTimeSeconds;

		// Advection: translation with velocity and ambient drafts
		const FVector TotalVelocity = Puff.DriftVelocity + AmbientWindVector;
		Puff.Centroid += TotalVelocity * DeltaTimeSeconds;

		// HVAC exponential decay
		Puff.RemainingMoles *= FMath::Exp(-LambdaHVAC * DeltaTimeSeconds);
	}

	// Purge dissipated or expired puffs
	ActivePuffs.RemoveAll([](const FAtmosphericGasPuff& P) {
		return P.RemainingMoles < 1e-4f || P.ElapsedTime_s > 600.0f;
	});
}

float UEnvironmentalPlumeManager::SampleConcentrationMolar(const FVector& SampleLocation, const FString& VaporID) const
{
	float TotalConcentration_mol_per_m3 = 0.0f;

	for (const FAtmosphericGasPuff& Puff : ActivePuffs)
	{
		if (!Puff.ChemicalVaporID.Equals(VaporID, ESearchCase::IgnoreCase))
		{
			continue;
		}

		if (Puff.RemainingMoles <= 0.0f)
		{
			continue;
		}

		// Calculate sigma(t) in centimeters then convert to meters
		const float SigmaSquared_cm2 = FMath::Square(Puff.InitialSigma_cm) + (2.0f * Puff.EddyDiffusion_cm2_per_s * Puff.ElapsedTime_s);
		const float Sigma_m = FMath::Sqrt(SigmaSquared_cm2) / 100.0f;

		// Distance squared from puff centroid in meters
		const float DistSquared_m2 = FVector::DistSquared(SampleLocation, Puff.Centroid) / 10000.0f;

		// 3D Gaussian puff kernel: 1 / ((2 * pi)^(3/2) * sigma^3) * exp(-r^2 / (2 * sigma^2))
		constexpr float TwoPi = 6.2831853f;
		constexpr float TwoPiToThreeHalves = 15.749609f; // (2*pi)^1.5

		const float Denom = TwoPiToThreeHalves * FMath::Pow(Sigma_m, 3.0f);
		if (Denom <= 1e-6f)
		{
			continue;
		}

		const float Exponent = -DistSquared_m2 / (2.0f * FMath::Square(Sigma_m));
		const float PuffConcentration = (Puff.RemainingMoles / Denom) * FMath::Exp(Exponent);

		TotalConcentration_mol_per_m3 += PuffConcentration;
	}

	return TotalConcentration_mol_per_m3;
}

float UEnvironmentalPlumeManager::SampleConcentrationPPM(const FVector& SampleLocation, const FString& VaporID) const
{
	const float MolarConc = SampleConcentrationMolar(SampleLocation, VaporID);

	// At 298.15 K and 1 atm, 1 mole of ideal gas occupies 0.024465 m^3
	// Air density in mol/m^3 is 1 / 0.024465 = 40.874 mol/m^3
	// PPM = (mol_pollutant / mol_air) * 10^6 = (MolarConc / 40.874) * 1e6 = MolarConc * 24465.0
	const float PPM = MolarConc * 24465.0f;

	if (PPM >= 5.0f)
	{
		OnToxicThresholdExceeded.Broadcast(VaporID, SampleLocation, PPM);
	}

	return PPM;
}

void UEnvironmentalPlumeManager::SetHVACAirChangesPerHour(float NewACH)
{
	HVAC_AirChangesPerHour = FMath::Clamp(NewACH, 0.0f, 60.0f);
}

void UEnvironmentalPlumeManager::ClearAllPlumes()
{
	ActivePuffs.Empty();
}
