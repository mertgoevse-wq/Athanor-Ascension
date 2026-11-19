// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#include "Laboratories/SpecializedApparatusActor.h"

ASpecializedApparatusActor::ASpecializedApparatusActor()
{
	PrimaryActorTick.bCanEverTick = false;

	RootSceneComponent = CreateDefaultSubobject<USceneComponent>(TEXT("RootSceneComponent"));
	RootComponent = RootSceneComponent;

	ApparatusID = TEXT("APP-GENERIC-001");
	PowerRatingWatts = 450.0f;
	bIsPoweredOn = false;
	TargetOperatingValue = 0.0f;
	CurrentOperatingValue = 0.0f;
	MaxOperatingValue = 1000.0f;
	MaxSafeOperatingValue = 900.0f;
	bEmergencyShutdownTripped = false;
}

bool ASpecializedApparatusActor::TurnOn(ALabWorkstationActor* ParentWorkstation)
{
	if (bEmergencyShutdownTripped)
	{
		return false;
	}

	if (ParentWorkstation)
	{
		if (!ParentWorkstation->HasUtility(RequiredUtilities))
		{
			return false; // Missing utility supply
		}

		ParentWorkstation->RegisterPowerLoad(PowerRatingWatts);

		if (ParentWorkstation->UtilityState.bCircuitBreakerTripped)
		{
			bIsPoweredOn = false;
			return false;
		}
	}

	bIsPoweredOn = true;
	OnApparatusStateChanged.Broadcast(ApparatusID, true);
	return true;
}

void ASpecializedApparatusActor::TurnOff(ALabWorkstationActor* ParentWorkstation)
{
	if (bIsPoweredOn && ParentWorkstation)
	{
		ParentWorkstation->UnregisterPowerLoad(PowerRatingWatts);
	}

	bIsPoweredOn = false;
	OnApparatusStateChanged.Broadcast(ApparatusID, false);
}

void ASpecializedApparatusActor::SetTargetOperatingValue(float NewTarget)
{
	TargetOperatingValue = FMath::Clamp(NewTarget, 0.0f, MaxOperatingValue);
}

void ASpecializedApparatusActor::UpdateApparatusState(float DeltaTime, ALabWorkstationActor* ParentWorkstation)
{
	if (!bIsPoweredOn || bEmergencyShutdownTripped)
	{
		// Smooth passive decay to zero when off
		CurrentOperatingValue = FMath::FInterpTo(CurrentOperatingValue, 0.0f, DeltaTime, 1.5f);
		return;
	}

	if (ParentWorkstation && !ParentWorkstation->HasUtility(RequiredUtilities))
	{
		// Sudden loss of upstream utility lines
		TurnOff(ParentWorkstation);
		return;
	}

	// Smoothly ramp toward target operational setpoint
	CurrentOperatingValue = FMath::FInterpTo(CurrentOperatingValue, TargetOperatingValue, DeltaTime, 2.0f);

	// Enforce safety limits
	if (CurrentOperatingValue > MaxSafeOperatingValue)
	{
		bEmergencyShutdownTripped = true;
		TurnOff(ParentWorkstation);
		OnApparatusEmergencyTrip.Broadcast(ApparatusID, TEXT("Exceeded maximum safe operating limit"));
	}
}
