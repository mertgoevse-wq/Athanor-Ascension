// Copyright (c) 2026 Mert Gövse. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "CelestialAstrolabeTypes.generated.h"

/**
 * The seven classical celestial bodies of Hermetic alchemy.
 */
UENUM(BlueprintType)
enum class EAlchemicalCelestialBody : uint8
{
	Sun UMETA(DisplayName = "Sol (Gold)"),
	Moon UMETA(DisplayName = "Luna (Silver)"),
	Mercury UMETA(DisplayName = "Mercurius (Quicksilver)"),
	Venus UMETA(DisplayName = "Venus (Copper)"),
	Mars UMETA(DisplayName = "Mars (Iron)"),
	Jupiter UMETA(DisplayName = "Jupiter (Tin)"),
	Saturn UMETA(DisplayName = "Saturn (Lead)")
};

/**
 * Geometric aspects between celestial bodies.
 */
UENUM(BlueprintType)
enum class EPlanetaryAspectType : uint8
{
	None UMETA(DisplayName = "No Aspect"),
	Conjunction UMETA(DisplayName = "Conjunction (0 deg)"),
	Sextile UMETA(DisplayName = "Sextile (60 deg)"),
	Square UMETA(DisplayName = "Square (90 deg)"),
	Trine UMETA(DisplayName = "Trine (120 deg)"),
	Opposition UMETA(DisplayName = "Opposition (180 deg)")
};

/**
 * Single celestial body orbital state in the astrolabe.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FAstrolabeBodyOrbit
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Astrolabe")
	EAlchemicalCelestialBody Body = EAlchemicalCelestialBody::Sun;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Astrolabe")
	float OrbitalSpeedDegPerSec = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Astrolabe")
	float InitialPhaseOffsetDegrees = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Astrolabe")
	float CurrentAngleDegrees = 0.0f;

	void CalculateAngle(float ElapsedTimeSeconds)
	{
		float Angle = FMath::Fmod(InitialPhaseOffsetDegrees + (OrbitalSpeedDegPerSec * ElapsedTimeSeconds), 360.0f);
		if (Angle < 0.0f)
		{
			Angle += 360.0f;
		}
		CurrentAngleDegrees = Angle;
	}
};

/**
 * Formed aspect between two celestial bodies.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FAstrolabePlanetaryAspect
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Astrolabe")
	EAlchemicalCelestialBody BodyA = EAlchemicalCelestialBody::Sun;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Astrolabe")
	EAlchemicalCelestialBody BodyB = EAlchemicalCelestialBody::Moon;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Astrolabe")
	EPlanetaryAspectType Aspect = EPlanetaryAspectType::None;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Astrolabe")
	float AngularSeparationDegrees = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Astrolabe")
	float MultiplierContribution = 0.0f;
};

/**
 * Aggregated harmonic state evaluated from all celestial body orbits.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FAstrolabeHarmonicState
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Astrolabe")
	TArray<FAstrolabePlanetaryAspect> ActiveAspects;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Astrolabe")
	float CompositeAstralMultiplier = 1.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Astrolabe")
	bool bIsEclipseApexActive = false;

	/**
	 * Evaluates all mutual aspects and calculates composite astral multiplier.
	 */
	void EvaluateHarmonics(const TArray<FAstrolabeBodyOrbit>& Orbits)
	{
		ActiveAspects.Empty();
		float TotalBonus = 0.0f;
		bIsEclipseApexActive = false;

		for (int32 i = 0; i < Orbits.Num(); ++i)
		{
			for (int32 j = i + 1; j < Orbits.Num(); ++j)
			{
				float Separation = FMath::Abs(Orbits[i].CurrentAngleDegrees - Orbits[j].CurrentAngleDegrees);
				if (Separation > 180.0f)
				{
					Separation = 360.0f - Separation;
				}

				EPlanetaryAspectType DetectedAspect = EPlanetaryAspectType::None;
				float Bonus = 0.0f;

				constexpr float AspectToleranceDegrees = 5.0f;

				if (Separation <= AspectToleranceDegrees)
				{
					DetectedAspect = EPlanetaryAspectType::Conjunction;
					// Special Solar-Lunar Conjunction (Eclipse)
					const bool bSunMoon = (Orbits[i].Body == EAlchemicalCelestialBody::Sun && Orbits[j].Body == EAlchemicalCelestialBody::Moon) ||
						(Orbits[i].Body == EAlchemicalCelestialBody::Moon && Orbits[j].Body == EAlchemicalCelestialBody::Sun);

					if (bSunMoon)
					{
						bIsEclipseApexActive = true;
						Bonus = 1.50f; // Massive boost for Great Work
					}
					else
					{
						Bonus = 0.25f;
					}
				}
				else if (FMath::Abs(Separation - 60.0f) <= AspectToleranceDegrees)
				{
					DetectedAspect = EPlanetaryAspectType::Sextile;
					Bonus = 0.10f;
				}
				else if (FMath::Abs(Separation - 90.0f) <= AspectToleranceDegrees)
				{
					DetectedAspect = EPlanetaryAspectType::Square;
					Bonus = -0.10f; // Minor harmonic tension
				}
				else if (FMath::Abs(Separation - 120.0f) <= AspectToleranceDegrees)
				{
					DetectedAspect = EPlanetaryAspectType::Trine;
					Bonus = 0.20f; // Trine harmonic resonance
				}
				else if (FMath::Abs(Separation - 180.0f) <= AspectToleranceDegrees)
				{
					DetectedAspect = EPlanetaryAspectType::Opposition;
					Bonus = 0.15f; // Dynamic opposition excitation
				}

				if (DetectedAspect != EPlanetaryAspectType::None)
				{
					FAstrolabePlanetaryAspect AspectRecord;
					AspectRecord.BodyA = Orbits[i].Body;
					AspectRecord.BodyB = Orbits[j].Body;
					AspectRecord.Aspect = DetectedAspect;
					AspectRecord.AngularSeparationDegrees = Separation;
					AspectRecord.MultiplierContribution = Bonus;

					ActiveAspects.Add(AspectRecord);
					TotalBonus += Bonus;
				}
			}
		}

		CompositeAstralMultiplier = FMath::Clamp(1.0f + TotalBonus, 0.5f, 2.5f);
	}
};
