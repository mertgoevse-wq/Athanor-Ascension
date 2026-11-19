// Copyright (c) 2026 Mert Gövse. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Transmutation/CelestialAstrolabeTypes.h"
#include "CelestialAstrolabeComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnAstralHarmonicsUpdated, float, NewMultiplier);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnEclipseApexReached);

/**
 * Component simulating continuous astronomical orbits and Hermetic planetary aspects.
 */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class LABCRAFT_API UCelestialAstrolabeComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCelestialAstrolabeComponent();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/**
	 * Advances astronomical time and evaluates current harmonic aspects.
	 */
	UFUNCTION(BlueprintCallable, Category = "Astrolabe")
	void AdvanceAstrolabeTime(float DeltaSeconds);

	/**
	 * Sets the simulation time directly (useful for fast-forwarding or testing).
	 */
	UFUNCTION(BlueprintCallable, Category = "Astrolabe")
	void SetTotalElapsedTime(float TotalSeconds);

	UFUNCTION(BlueprintPure, Category = "Astrolabe")
	float GetAstralMultiplier() const { return HarmonicState.CompositeAstralMultiplier; }

	UFUNCTION(BlueprintPure, Category = "Astrolabe")
	bool IsEclipseApexActive() const { return HarmonicState.bIsEclipseApexActive; }

	UFUNCTION(BlueprintPure, Category = "Astrolabe")
	FAstrolabeHarmonicState GetHarmonicState() const { return HarmonicState; }

	UFUNCTION(BlueprintPure, Category = "Astrolabe")
	TArray<FAstrolabeBodyOrbit> GetOrbits() const { return PlanetaryOrbits; }

	UPROPERTY(BlueprintAssignable, Category = "Astrolabe")
	FOnAstralHarmonicsUpdated OnAstralHarmonicsUpdated;

	UPROPERTY(BlueprintAssignable, Category = "Astrolabe")
	FOnEclipseApexReached OnEclipseApexReached;

private:
	void InitializeDefaultOrbits();

	UPROPERTY(EditAnywhere, Category = "Astrolabe")
	TArray<FAstrolabeBodyOrbit> PlanetaryOrbits;

	UPROPERTY(VisibleAnywhere, Category = "Astrolabe")
	FAstrolabeHarmonicState HarmonicState;

	float TotalElapsedAstrolabeTime = 0.0f;
};
