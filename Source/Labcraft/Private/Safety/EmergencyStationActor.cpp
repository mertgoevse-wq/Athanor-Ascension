// Copyright (c) 2026 Mert Cobanoglu. All Rights Reserved.

#include "Safety/EmergencyStationActor.h"

AEmergencyStationActor::AEmergencyStationActor()
{
	PrimaryActorTick.bCanEverTick = true;
	StationType = EEmergencyStationType::Eyewash;
	bIsActive = false;
	WaterFlowRateLPerMin = 75.0;
	CurrentFlushDurationSeconds = 0.0;
}

void AEmergencyStationActor::BeginPlay()
{
	Super::BeginPlay();
	CurrentFlushDurationSeconds = 0.0;
	bIsActive = false;
}

void AEmergencyStationActor::ActivateStation(USafetyStateComponent* TargetComponent)
{
	bIsActive = true;
	CurrentFlushDurationSeconds = 0.0;
	OnStationActivated.Broadcast(StationType);

	if (TargetComponent)
	{
		// Immediate dilution begins
		TargetComponent->HaltAllActiveCorrosion();
	}
}

void AEmergencyStationActor::DeactivateStation()
{
	bIsActive = false;
	CurrentFlushDurationSeconds = 0.0;
	OnStationDeactivated.Broadcast();
}

void AEmergencyStationActor::TickFlush(USafetyStateComponent* TargetComponent, double DeltaTimeSeconds)
{
	if (!TargetComponent || DeltaTimeSeconds <= 0.0)
	{
		return;
	}

	CurrentFlushDurationSeconds += DeltaTimeSeconds;

	// ANSI Z358.1 continuous flush dilution model:
	// Contamination decays by 85% per 10.0 seconds of flush:
	// Load(t) = Load_0 * (0.15)^(t / 10.0s)
	const double CurrentLoad = TargetComponent->GetContaminationTrackLoad(EContaminationTrack::Chemical);
	const double DecayFactor = FMath::Pow(0.15, DeltaTimeSeconds / 10.0);
	const double NewLoad = CurrentLoad * DecayFactor;

	TargetComponent->SetContaminationTrackLoad(EContaminationTrack::Chemical, NewLoad);

	// Dilution actively quenches corrosive reaction kinetics
	TargetComponent->HaltAllActiveCorrosion();
}
