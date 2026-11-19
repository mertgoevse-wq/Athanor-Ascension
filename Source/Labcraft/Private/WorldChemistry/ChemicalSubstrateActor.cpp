// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#include "WorldChemistry/ChemicalSubstrateActor.h"

AChemicalSubstrateActor::AChemicalSubstrateActor()
{
	PrimaryActorTick.bCanEverTick = false;

	RootSceneComponent = CreateDefaultSubobject<USceneComponent>(TEXT("RootSceneComponent"));
	RootComponent = RootSceneComponent;

	InitialThickness_mm = 50.0f;
	CurrentThickness_mm = 50.0f;
	CurrentRegime = ECorrosionRegime::Pristine;

	// Reinforced concrete baseline parameters
	CorrosionParameters.SubstrateType = ESubstrateMaterialType::ReinforcedConcrete;
	CorrosionParameters.RateConstant_k = 0.08f;
	CorrosionParameters.ReactionOrder_n = 1.0f;
	CorrosionParameters.ActivationEnergy_Ea = 42000.0f; // 42 kJ/mol
	CorrosionParameters.GasEvolutionFactor = 1.0f;
}

void AChemicalSubstrateActor::ApplySpill(const FChemicalSpillDeposit& NewSpill)
{
	ActiveSpills.Add(NewSpill);
	UpdateRegime();
}

void AChemicalSubstrateActor::NeutralizeSpill(float NeutralizingBaseVolume_mL, float BaseMolarity)
{
	if (NeutralizingBaseVolume_mL <= 0.0f || BaseMolarity <= 0.0f)
	{
		return;
	}

	float AvailableMolesBase = (NeutralizingBaseVolume_mL / 1000.0f) * BaseMolarity;

	for (FChemicalSpillDeposit& Spill : ActiveSpills)
	{
		if (AvailableMolesBase <= 0.0f)
		{
			break;
		}

		if (Spill.Concentration_Molar <= 0.01f)
		{
			continue; // Already neutral
		}

		const float MolesAcid = (Spill.Volume_mL / 1000.0f) * Spill.Concentration_Molar;

		if (AvailableMolesBase >= MolesAcid)
		{
			AvailableMolesBase -= MolesAcid;
			Spill.Concentration_Molar = 0.0f;
			Spill.pH = 7.0f;
		}
		else
		{
			const float RemainingAcidMoles = MolesAcid - AvailableMolesBase;
			AvailableMolesBase = 0.0f;
			Spill.Concentration_Molar = RemainingAcidMoles / (Spill.Volume_mL / 1000.0f);
			Spill.pH = -FMath::LogX(10.0f, FMath::Max(1e-5f, Spill.Concentration_Molar));
		}
	}

	// Purge neutralized spills
	ActiveSpills.RemoveAll([](const FChemicalSpillDeposit& S) { return S.Concentration_Molar <= 0.005f; });
	UpdateRegime();
}

void AChemicalSubstrateActor::SimulateCorrosionStep(float DeltaTimeSeconds)
{
	if (CurrentThickness_mm <= 0.0f || ActiveSpills.Num() == 0 || DeltaTimeSeconds <= 0.0f)
	{
		return;
	}

	constexpr float R_GasConstant = 8.31446f; // J/(mol*K)

	for (const FChemicalSpillDeposit& Spill : ActiveSpills)
	{
		if (Spill.Concentration_Molar <= 0.05f)
		{
			continue;
		}

		const float TempK = Spill.Temperature_K > 0.0f ? Spill.Temperature_K : 293.15f;
		const float Arrhenius = FMath::Exp(-CorrosionParameters.ActivationEnergy_Ea / (R_GasConstant * TempK));
		const float ConcTerm = FMath::Pow(Spill.Concentration_Molar, CorrosionParameters.ReactionOrder_n);

		// Scaled corrosion velocity in mm/second
		const float Rate_mm_per_sec = (CorrosionParameters.RateConstant_k / 3600.0f) * ConcTerm * Arrhenius * 10000.0f;
		const float DeltaThickness = Rate_mm_per_sec * DeltaTimeSeconds;

		CurrentThickness_mm = FMath::Max(0.0f, CurrentThickness_mm - DeltaThickness);

		if (CurrentThickness_mm <= 0.0f)
		{
			break;
		}
	}

	UpdateRegime();

	if (CurrentThickness_mm <= 0.0f)
	{
		CurrentRegime = ECorrosionRegime::CompletePerforation;
		OnSubstratePerforated.Broadcast(SubstrateID);
	}
}

float AChemicalSubstrateActor::GetDegradationPercentage() const
{
	if (InitialThickness_mm <= 0.0f)
	{
		return 100.0f;
	}

	const float Degraded = InitialThickness_mm - CurrentThickness_mm;
	return FMath::Clamp((Degraded / InitialThickness_mm) * 100.0f, 0.0f, 100.0f);
}

void AChemicalSubstrateActor::UpdateRegime()
{
	const ECorrosionRegime PreviousRegime = CurrentRegime;

	if (CurrentThickness_mm <= 0.0f)
	{
		CurrentRegime = ECorrosionRegime::CompletePerforation;
	}
	else
	{
		const float FractionDegraded = (InitialThickness_mm - CurrentThickness_mm) / InitialThickness_mm;

		if (FractionDegraded >= 0.70f)
		{
			CurrentRegime = ECorrosionRegime::StructuralSpalling;
		}
		else if (FractionDegraded >= 0.20f)
		{
			CurrentRegime = ECorrosionRegime::ActiveDissolution;
		}
		else if (FractionDegraded > 0.005f)
		{
			CurrentRegime = ECorrosionRegime::PassiveEtching;
		}
		else
		{
			CurrentRegime = ECorrosionRegime::Pristine;
		}
	}

	if (CurrentRegime != PreviousRegime)
	{
		OnSubstrateRegimeChanged.Broadcast(SubstrateID, CurrentRegime);
	}
}
