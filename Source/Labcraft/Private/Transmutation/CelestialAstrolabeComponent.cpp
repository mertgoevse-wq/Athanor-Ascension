// Copyright (c) 2026 Mert Gövse. All Rights Reserved.

#include "Transmutation/CelestialAstrolabeComponent.h"

UCelestialAstrolabeComponent::UCelestialAstrolabeComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.5f; // Evaluate twice per second to conserve CPU

	TotalElapsedAstrolabeTime = 0.0f;
	InitializeDefaultOrbits();
}

void UCelestialAstrolabeComponent::BeginPlay()
{
	Super::BeginPlay();

	if (PlanetaryOrbits.Num() == 0)
	{
		InitializeDefaultOrbits();
	}

	AdvanceAstrolabeTime(0.0f);
}

void UCelestialAstrolabeComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	AdvanceAstrolabeTime(DeltaTime);
}

void UCelestialAstrolabeComponent::InitializeDefaultOrbits()
{
	PlanetaryOrbits.Empty();

	// Realistic scaled relative orbital angular velocities
	// Sun: 1.0 deg/sec reference
	// Moon: 13.176 deg/sec (~13x faster)
	// Mercury: 4.15 deg/sec
	// Venus: 1.625 deg/sec
	// Mars: 0.531 deg/sec
	// Jupiter: 0.084 deg/sec
	// Saturn: 0.034 deg/sec

	auto AddBody = [this](EAlchemicalCelestialBody Body, float Speed, float InitialPhase)
	{
		FAstrolabeBodyOrbit Orbit;
		Orbit.Body = Body;
		Orbit.OrbitalSpeedDegPerSec = Speed;
		Orbit.InitialPhaseOffsetDegrees = InitialPhase;
		Orbit.CurrentAngleDegrees = InitialPhase;
		PlanetaryOrbits.Add(Orbit);
	};

	AddBody(EAlchemicalCelestialBody::Sun, 1.0f, 0.0f);
	AddBody(EAlchemicalCelestialBody::Moon, 13.176f, 180.0f);
	AddBody(EAlchemicalCelestialBody::Mercury, 4.15f, 45.0f);
	AddBody(EAlchemicalCelestialBody::Venus, 1.625f, 90.0f);
	AddBody(EAlchemicalCelestialBody::Mars, 0.531f, 135.0f);
	AddBody(EAlchemicalCelestialBody::Jupiter, 0.084f, 225.0f);
	AddBody(EAlchemicalCelestialBody::Saturn, 0.034f, 315.0f);
}

void UCelestialAstrolabeComponent::AdvanceAstrolabeTime(float DeltaSeconds)
{
	TotalElapsedAstrolabeTime += DeltaSeconds;
	SetTotalElapsedTime(TotalElapsedAstrolabeTime);
}

void UCelestialAstrolabeComponent::SetTotalElapsedTime(float TotalSeconds)
{
	TotalElapsedAstrolabeTime = TotalSeconds;

	for (FAstrolabeBodyOrbit& Orbit : PlanetaryOrbits)
	{
		Orbit.CalculateAngle(TotalElapsedAstrolabeTime);
	}

	const float PreviousMultiplier = HarmonicState.CompositeAstralMultiplier;
	const bool bWasEclipse = HarmonicState.bIsEclipseApexActive;

	HarmonicState.EvaluateHarmonics(PlanetaryOrbits);

	if (!FMath::IsNearlyEqual(PreviousMultiplier, HarmonicState.CompositeAstralMultiplier, 0.001f))
	{
		OnAstralHarmonicsUpdated.Broadcast(HarmonicState.CompositeAstralMultiplier);
	}

	if (!bWasEclipse && HarmonicState.bIsEclipseApexActive)
	{
		OnEclipseApexReached.Broadcast();
	}
}
