// Copyright (c) 2026 Mert Gövse. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "TransmutationReactorTypes.generated.h"

/**
 * Stages in high-energy alchemical transmutation.
 */
UENUM(BlueprintType)
enum class ETransmutationState : uint8
{
	Idle UMETA(DisplayName = "Idle"),
	Preheating UMETA(DisplayName = "Preheating Core"),
	AstralTuning UMETA(DisplayName = "Astral Harmonic Tuning"),
	AlkahestInjection UMETA(DisplayName = "Alkahest Solvent Injection"),
	Transmuting UMETA(DisplayName = "High-Energy Transmuting"),
	Quenching UMETA(DisplayName = "Controlled Thermal Quenching"),
	Success UMETA(DisplayName = "Transmutation Successful"),
	ContainmentBreach UMETA(DisplayName = "Catastrophic Containment Breach")
};

/**
 * Pure C++ stoichiometric recipe and calculation for elemental transmutation.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FTransmutationRecipe
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Transmutation")
	FString RecipeName = TEXT("Magnum Opus Chrysopoeia");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Transmutation")
	FString InputReagent = TEXT("Purified Lead (Pb)");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Transmutation")
	float InputMassGrams = 1000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Transmutation")
	float RequiredTemperatureK = 1337.0f; // Lead melting point + plasma excitation

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Transmutation")
	float RequiredAnimaEnergyKJ = 500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Transmutation")
	float BaseEfficiency = 0.45f;

	/**
	 * Computes exact mass-conserved Chrysopoeia yield:
	 * M_Au = 196.9665 g/mol, M_Pb = 207.2 g/mol.
	 * Total Mass = OutGoldGrams + OutSlagGrams == InputPbGrams.
	 */
	bool CalculateChrysopoeiaYield(
		float InPbGrams,
		float AstralMultiplier,
		float AlkahestPurity,
		float& OutGoldGrams,
		float& OutSlagGrams) const
	{
		if (InPbGrams <= 0.0f)
		{
			OutGoldGrams = 0.0f;
			OutSlagGrams = 0.0f;
			return false;
		}

		constexpr float MolarMassGold = 196.9665f;
		constexpr float MolarMassLead = 207.2000f;
		const float MolarRatio = MolarMassGold / MolarMassLead; // ~0.95061

		const float EffectiveAstral = FMath::Clamp(AstralMultiplier, 0.5f, 2.5f);
		const float EffectiveAlkahest = FMath::Clamp(AlkahestPurity, 0.0f, 1.0f);

		// Net stoichiometric conversion factor bounded to (0, 1)
		float NetFactor = BaseEfficiency * MolarRatio * EffectiveAstral * EffectiveAlkahest;
		NetFactor = FMath::Clamp(NetFactor, 0.0f, 0.98f);

		OutGoldGrams = InPbGrams * NetFactor;
		OutSlagGrams = InPbGrams - OutGoldGrams; // Strict mass conservation
		return true;
	}
};

/**
 * State and containment dynamics for the Alkahest universal solvent vessel.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FAlkahestVesselState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Alkahest")
	FString VesselMaterial = TEXT("Magnetic Consecrated Quartz");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Alkahest")
	float MaxWallThicknessMM = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Alkahest")
	float CurrentWallThicknessMM = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Alkahest")
	float ContainmentFieldStrength = 1.0f; // 0.0 = offline, 1.0 = full magnetic containment

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Alkahest")
	float BaseDissolutionRateMMPerSec = 2.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Alkahest")
	bool bIsBreached = false;

	/**
	 * Ticks erosion kinetics of the container.
	 * d(wall)/dt = -k * (1.0 - FieldStrength)
	 */
	bool TickDissolution(float DeltaTime)
	{
		if (bIsBreached)
		{
			return true;
		}

		const float UnshieldedFactor = 1.0f - FMath::Clamp(ContainmentFieldStrength, 0.0f, 1.0f);
		const float ErosionAmount = BaseDissolutionRateMMPerSec * UnshieldedFactor * DeltaTime;

		CurrentWallThicknessMM = FMath::Max(0.0f, CurrentWallThicknessMM - ErosionAmount);
		if (CurrentWallThicknessMM <= 0.0f)
		{
			bIsBreached = true;
		}

		return bIsBreached;
	}
};

/**
 * Composite runtime telemetry for the transmutation reactor.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FTransmutationReactorTelemetry
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Telemetry")
	ETransmutationState State = ETransmutationState::Idle;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Telemetry")
	float CoreTemperatureK = 293.15f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Telemetry")
	float AccumulatedAnimaEnergyKJ = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Telemetry")
	float ActiveGoldYieldGrams = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Telemetry")
	float ActiveSlagYieldGrams = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Telemetry")
	float ProgressNormalized = 0.0f;
};
