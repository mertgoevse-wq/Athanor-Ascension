// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#include "Laboratories/LabWorkstationActor.h"

ALabWorkstationActor::ALabWorkstationActor()
{
	PrimaryActorTick.bCanEverTick = false;

	RootSceneComponent = CreateDefaultSubobject<USceneComponent>(TEXT("RootSceneComponent"));
	RootComponent = RootSceneComponent;

	// Default active utilities: Electrical Power & Demineralized Water
	UtilityState.ActiveUtilitiesMask = static_cast<int32>(EWorkstationUtilityFlags::ElectricalPower) |
	                                   static_cast<int32>(EWorkstationUtilityFlags::DemineralizedWater);
	UtilityState.MaxRatedPowerWatts = 3680.0f; // 16A @ 230V standard European socket
	UtilityState.PowerDrawWatts = 0.0f;
	UtilityState.bCircuitBreakerTripped = false;

	// Setup 3 default modular mounting rail slots
	FWorkstationSnapSlot SlotLeft;
	SlotLeft.SlotID = FName("Slot_Left");
	SlotLeft.RelativeTransform = FTransform(FVector(-60.0f, 0.0f, 90.0f));
	SnapSlots.Add(SlotLeft);

	FWorkstationSnapSlot SlotCenter;
	SlotCenter.SlotID = FName("Slot_Center");
	SlotCenter.RelativeTransform = FTransform(FVector(0.0f, 0.0f, 90.0f));
	SnapSlots.Add(SlotCenter);

	FWorkstationSnapSlot SlotRight;
	SlotRight.SlotID = FName("Slot_Right");
	SlotRight.RelativeTransform = FTransform(FVector(60.0f, 0.0f, 90.0f));
	SnapSlots.Add(SlotRight);
}

bool ALabWorkstationActor::MountApparatus(FName SlotID, AActor* ApparatusActor)
{
	if (!ApparatusActor)
	{
		return false;
	}

	for (FWorkstationSnapSlot& Slot : SnapSlots)
	{
		if (Slot.SlotID == SlotID)
		{
			if (Slot.IsOccupied())
			{
				return false; // Slot already occupied
			}

			Slot.MountedApparatus = ApparatusActor;
			ApparatusActor->AttachToComponent(RootComponent, FAttachmentTransformRules::KeepRelativeTransform);
			ApparatusActor->SetActorRelativeTransform(Slot.RelativeTransform);

			OnApparatusMounted.Broadcast(SlotID, ApparatusActor);
			return true;
		}
	}

	return false;
}

bool ALabWorkstationActor::DismountApparatus(FName SlotID, AActor*& OutDismountedActor)
{
	OutDismountedActor = nullptr;

	for (FWorkstationSnapSlot& Slot : SnapSlots)
	{
		if (Slot.SlotID == SlotID)
		{
			if (!Slot.IsOccupied())
			{
				return false;
			}

			OutDismountedActor = Slot.MountedApparatus;
			OutDismountedActor->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
			Slot.MountedApparatus = nullptr;

			OnApparatusDismounted.Broadcast(SlotID, OutDismountedActor);
			return true;
		}
	}

	return false;
}

void ALabWorkstationActor::RegisterPowerLoad(float AdditionalWatts)
{
	if (AdditionalWatts <= 0.0f)
	{
		return;
	}

	UtilityState.PowerDrawWatts += AdditionalWatts;

	if (UtilityState.PowerDrawWatts > UtilityState.MaxRatedPowerWatts)
	{
		UtilityState.bCircuitBreakerTripped = true;
		OnCircuitBreakerTripped.Broadcast(WorkstationID, UtilityState.PowerDrawWatts);
	}
}

void ALabWorkstationActor::UnregisterPowerLoad(float RemovedWatts)
{
	if (RemovedWatts <= 0.0f)
	{
		return;
	}

	UtilityState.PowerDrawWatts = FMath::Max(0.0f, UtilityState.PowerDrawWatts - RemovedWatts);
}

void ALabWorkstationActor::ResetCircuitBreaker()
{
	if (UtilityState.PowerDrawWatts <= UtilityState.MaxRatedPowerWatts)
	{
		UtilityState.bCircuitBreakerTripped = false;
	}
}

bool ALabWorkstationActor::HasUtility(EWorkstationUtilityFlags Flag) const
{
	if (UtilityState.bCircuitBreakerTripped && Flag == EWorkstationUtilityFlags::ElectricalPower)
	{
		return false; // Breaker trip cuts power
	}

	const int32 Mask = static_cast<int32>(Flag);
	return (UtilityState.ActiveUtilitiesMask & Mask) == Mask;
}

void ALabWorkstationActor::SetUtilityEnabled(EWorkstationUtilityFlags Flag, bool bEnabled)
{
	const int32 Mask = static_cast<int32>(Flag);
	if (bEnabled)
	{
		UtilityState.ActiveUtilitiesMask |= Mask;
	}
	else
	{
		UtilityState.ActiveUtilitiesMask &= ~Mask;
	}
}

void ALabWorkstationActor::SetTare(float WeightToZero)
{
	TareOffset_g = FMath::Max(0.0f, WeightToZero);
}

float ALabWorkstationActor::ComputeNetWeight(float RawGrossWeight_g) const
{
	return FMath::Max(0.0f, RawGrossWeight_g - TareOffset_g);
}
