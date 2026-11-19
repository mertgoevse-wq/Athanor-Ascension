// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#include "Character/PhysicalDexterityComponent.h"

UPhysicalDexterityComponent::UPhysicalDexterityComponent()
{
	PrimaryComponentTick.bCanEverTick = true;

	DexterityState.FingerFitness = 100.0f;
	DexterityState.GripStamina = 100.0f;
	DexterityState.BaseTremorAmplitude_mm = 0.10f;
	DexterityState.TremorFrequency_Hz = 10.0f;
	DexterityState.JitterMultiplier = 1.0f;

	InternalOscillatorTime_s = 0.0f;
	StaminaRecoveryRate = 5.0f;
	FingerFitnessRecoveryRate = 2.5f;
}

void UPhysicalDexterityComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	UpdateDexterity(DeltaTime);
}

void UPhysicalDexterityComponent::UpdateDexterity(float DeltaTimeSeconds)
{
	if (DeltaTimeSeconds <= 0.0f)
	{
		return;
	}

	InternalOscillatorTime_s += DeltaTimeSeconds;

	// Passive recovery when not under active strain
	if (DexterityState.GripStamina < 100.0f)
	{
		DexterityState.GripStamina = FMath::Min(100.0f, DexterityState.GripStamina + (StaminaRecoveryRate * DeltaTimeSeconds));
	}

	if (DexterityState.FingerFitness < 100.0f)
	{
		DexterityState.FingerFitness = FMath::Min(100.0f, DexterityState.FingerFitness + (FingerFitnessRecoveryRate * DeltaTimeSeconds));
	}

	// Update jitter multiplier based on fatigue deficit
	const float StaminaDeficit = (100.0f - DexterityState.GripStamina) / 100.0f;
	const float FitnessDeficit = (100.0f - DexterityState.FingerFitness) / 100.0f;

	DexterityState.JitterMultiplier = 1.0f + (2.5f * StaminaDeficit) + (2.0f * FitnessDeficit);
}

void UPhysicalDexterityComponent::ConsumeGripStamina(float LoadMass_kg, float DeltaTimeSeconds)
{
	if (LoadMass_kg <= 0.0f || DeltaTimeSeconds <= 0.0f)
	{
		return;
	}

	// Heavier loads deplete grip stamina faster (e.g. 20 kg lead pig = 30 points/sec)
	const float Depletion = LoadMass_kg * 1.5f * DeltaTimeSeconds;
	DexterityState.GripStamina = FMath::Max(0.0f, DexterityState.GripStamina - Depletion);

	UpdateDexterity(0.0f);

	if (DexterityState.GripStamina <= 0.0f)
	{
		OnGripStaminaExhausted.Broadcast(0.0f);
	}
}

void UPhysicalDexterityComponent::ConsumeFingerFitness(float EffortCost)
{
	if (EffortCost <= 0.0f)
	{
		return;
	}

	DexterityState.FingerFitness = FMath::Clamp(DexterityState.FingerFitness - EffortCost, 0.0f, 100.0f);
	UpdateDexterity(0.0f);
}

float UPhysicalDexterityComponent::GetEffectiveTremorAmplitudeMM() const
{
	return DexterityState.BaseTremorAmplitude_mm * DexterityState.JitterMultiplier;
}

FVector2D UPhysicalDexterityComponent::CalculatePipetteMeniscusOffset(float TargetVolume_uL) const
{
	constexpr float TwoPi = 6.2831853f;
	const float Omega = TwoPi * DexterityState.TremorFrequency_Hz;
	const float EffectiveAmp = GetEffectiveTremorAmplitudeMM();

	// Dual-axis harmonic oscillation with phase shift creates authentic 2D Lissajous hand jitter
	const float OffsetX = EffectiveAmp * FMath::Sin(Omega * InternalOscillatorTime_s);
	const float OffsetY = EffectiveAmp * FMath::Cos((Omega * InternalOscillatorTime_s) + 0.785398f); // 45 degree phase offset

	// Sub-microliter handling (<10 uL) requires higher visual magnification and sensitivity
	const float VolumeScaleFactor = (TargetVolume_uL < 10.0f && TargetVolume_uL > 0.0f) ? 1.5f : 1.0f;

	return FVector2D(OffsetX * VolumeScaleFactor, OffsetY * VolumeScaleFactor);
}

void UPhysicalDexterityComponent::AddReputation(EReputationFaction Faction, float Amount)
{
	float* TargetScore = nullptr;

	switch (Faction)
	{
	case EReputationFaction::AcademicRigor:
		TargetScore = &ReputationProfile.AcademicRigor;
		break;
	case EReputationFaction::IndustrialCommercial:
		TargetScore = &ReputationProfile.IndustrialCommercial;
		break;
	case EReputationFaction::ClandestineDiscretion:
		TargetScore = &ReputationProfile.ClandestineDiscretion;
		break;
	}

	if (TargetScore)
	{
		*TargetScore = FMath::Clamp(*TargetScore + Amount, 0.0f, 100000.0f);
		OnReputationChanged.Broadcast(Faction, *TargetScore);
	}
}

float UPhysicalDexterityComponent::GetReputation(EReputationFaction Faction) const
{
	switch (Faction)
	{
	case EReputationFaction::AcademicRigor:
		return ReputationProfile.AcademicRigor;
	case EReputationFaction::IndustrialCommercial:
		return ReputationProfile.IndustrialCommercial;
	case EReputationFaction::ClandestineDiscretion:
		return ReputationProfile.ClandestineDiscretion;
	default:
		return 0.0f;
	}
}
