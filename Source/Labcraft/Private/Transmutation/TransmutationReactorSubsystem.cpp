// Copyright (c) 2026 Mert Gövse. All Rights Reserved.

#include "Transmutation/TransmutationReactorSubsystem.h"

void UTransmutationReactorSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	Telemetry = FTransmutationReactorTelemetry();
	ActiveRecipe = FTransmutationRecipe();
	VesselState = FAlkahestVesselState();
	CurrentAstralFactor = 1.0f;
	CurrentAlkahestPurityFactor = 1.0f;
	LifetimeTransmutedGoldGrams = 0.0f;
	StateElapsedTime = 0.0f;
}

void UTransmutationReactorSubsystem::Deinitialize()
{
	Super::Deinitialize();
}

bool UTransmutationReactorSubsystem::InitiateTransmutation(
	const FTransmutationRecipe& Recipe,
	float AstralMultiplier,
	float AlkahestPurity)
{
	if (Telemetry.State != ETransmutationState::Idle &&
		Telemetry.State != ETransmutationState::Success &&
		Telemetry.State != ETransmutationState::ContainmentBreach)
	{
		return false;
	}

	ActiveRecipe = Recipe;
	CurrentAstralFactor = FMath::Clamp(AstralMultiplier, 0.5f, 2.5f);
	CurrentAlkahestPurityFactor = FMath::Clamp(AlkahestPurity, 0.0f, 1.0f);

	// Reset vessel and telemetry
	VesselState = FAlkahestVesselState();
	Telemetry.State = ETransmutationState::Preheating;
	Telemetry.ProgressNormalized = 0.0f;
	Telemetry.ActiveGoldYieldGrams = 0.0f;
	Telemetry.ActiveSlagYieldGrams = 0.0f;
	StateElapsedTime = 0.0f;

	return true;
}

void UTransmutationReactorSubsystem::TickReactorSimulation(float DeltaTime)
{
	if (DeltaTime <= 0.0f)
	{
		return;
	}

	// Always tick vessel wall dissolution if alkahest is present
	if (Telemetry.State >= ETransmutationState::AlkahestInjection &&
		Telemetry.State < ETransmutationState::Success)
	{
		const bool bBreached = VesselState.TickDissolution(DeltaTime);
		if (bBreached && Telemetry.State != ETransmutationState::ContainmentBreach)
		{
			Telemetry.State = ETransmutationState::ContainmentBreach;
			OnTransmutationBreached.Broadcast();
			return;
		}
	}

	StateElapsedTime += DeltaTime;

	switch (Telemetry.State)
	{
	case ETransmutationState::Preheating:
		// Requires core temperature >= RequiredTemperatureK
		if (Telemetry.CoreTemperatureK >= ActiveRecipe.RequiredTemperatureK)
		{
			Telemetry.State = ETransmutationState::AstralTuning;
			StateElapsedTime = 0.0f;
		}
		break;

	case ETransmutationState::AstralTuning:
		// Requires astral alignment lock (takes 2.0s of stabilization)
		if (StateElapsedTime >= 2.0f)
		{
			Telemetry.State = ETransmutationState::AlkahestInjection;
			StateElapsedTime = 0.0f;
		}
		break;

	case ETransmutationState::AlkahestInjection:
		// Requires Anima energy >= RequiredAnimaEnergyKJ
		if (Telemetry.AccumulatedAnimaEnergyKJ >= ActiveRecipe.RequiredAnimaEnergyKJ)
		{
			Telemetry.State = ETransmutationState::Transmuting;
			StateElapsedTime = 0.0f;
		}
		break;

	case ETransmutationState::Transmuting:
	{
		constexpr float TotalTransmutationDuration = 5.0f;
		Telemetry.ProgressNormalized = FMath::Clamp(StateElapsedTime / TotalTransmutationDuration, 0.0f, 1.0f);

		if (StateElapsedTime >= TotalTransmutationDuration)
		{
			Telemetry.State = ETransmutationState::Quenching;
			StateElapsedTime = 0.0f;
		}
		break;
	}

	case ETransmutationState::Quenching:
		if (StateElapsedTime >= 1.5f)
		{
			// Calculate final stoichiometric yields
			float GoldOut = 0.0f;
			float SlagOut = 0.0f;
			ActiveRecipe.CalculateChrysopoeiaYield(
				ActiveRecipe.InputMassGrams,
				CurrentAstralFactor,
				CurrentAlkahestPurityFactor,
				GoldOut,
				SlagOut);

			Telemetry.ActiveGoldYieldGrams = GoldOut;
			Telemetry.ActiveSlagYieldGrams = SlagOut;
			Telemetry.ProgressNormalized = 1.0f;
			Telemetry.State = ETransmutationState::Success;

			LifetimeTransmutedGoldGrams += GoldOut;
			OnTransmutationCompleted.Broadcast(GoldOut, SlagOut);
		}
		break;

	case ETransmutationState::Idle:
	case ETransmutationState::Success:
	case ETransmutationState::ContainmentBreach:
	default:
		break;
	}
}

void UTransmutationReactorSubsystem::SetContainmentField(float NewStrength)
{
	VesselState.ContainmentFieldStrength = FMath::Clamp(NewStrength, 0.0f, 1.0f);
}

void UTransmutationReactorSubsystem::InjectThermalPower(float Kilowatts, float DeltaTime)
{
	if (Kilowatts > 0.0f && DeltaTime > 0.0f)
	{
		// Approximate thermal inertia: deltaT = P * dt / HeatCapacity
		constexpr float CoreHeatCapacityKJPerK = 10.0f;
		const float DeltaKelvin = (Kilowatts * DeltaTime) / CoreHeatCapacityKJPerK;
		Telemetry.CoreTemperatureK += DeltaKelvin;
	}
}

void UTransmutationReactorSubsystem::SupplyAnimaPower(float Kilojoules)
{
	if (Kilojoules > 0.0f)
	{
		Telemetry.AccumulatedAnimaEnergyKJ += Kilojoules;
	}
}

void UTransmutationReactorSubsystem::EmergencyQuench()
{
	Telemetry.State = ETransmutationState::Idle;
	Telemetry.ProgressNormalized = 0.0f;
	Telemetry.CoreTemperatureK = 293.15f;
	Telemetry.AccumulatedAnimaEnergyKJ = 0.0f;
	StateElapsedTime = 0.0f;
}
