// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "ThermalAnalysisModel.generated.h"

/**
 * Types of physical and chemical thermal transitions detected in DSC/TGA.
 */
UENUM(BlueprintType)
enum class EThermalTransitionType : uint8
{
	GlassTransition_Tg     UMETA(DisplayName = "Glass Transition (Tg)"),
	Melting_Tm             UMETA(DisplayName = "Melting Endotherm (Tm)"),
	Crystallization_Tc     UMETA(DisplayName = "Crystallization Exotherm (Tc)"),
	Desolvation_Dehydrate  UMETA(DisplayName = "Desolvation / Dehydration Step"),
	ThermalDecomposition   UMETA(DisplayName = "Thermal Decomposition")
};

/**
 * An identified thermal event or peak in DSC.
 */
USTRUCT(BlueprintType)
struct LABCRAFTREACTIONENGINE_API FDSCEvent
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Thermal|DSC")
	EThermalTransitionType TransitionType;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Thermal|DSC")
	double OnsetTemperatureC;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Thermal|DSC")
	double PeakTemperatureC;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Thermal|DSC")
	double EnthalpyJoulesPerGram; // Area under peak (Delta H)

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Thermal|DSC")
	double HeatCapacityStepChange; // Delta Cp in J/(g*K) at Tg

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Thermal|DSC")
	bool bIsExothermic;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Thermal|DSC")
	FString Description;

	FDSCEvent()
		: TransitionType(EThermalTransitionType::GlassTransition_Tg)
		, OnsetTemperatureC(0.0)
		, PeakTemperatureC(0.0)
		, EnthalpyJoulesPerGram(0.0)
		, HeatCapacityStepChange(0.0)
		, bIsExothermic(false)
		, Description(TEXT(""))
	{
	}
};

/**
 * Full Differential Scanning Calorimetry (DSC) heat flow curve.
 */
USTRUCT(BlueprintType)
struct LABCRAFTREACTIONENGINE_API FDSCCurve
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Thermal|DSC")
	FString SampleId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Thermal|DSC")
	double HeatingRateCPerMin;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Thermal|DSC")
	TArray<float> TemperatureArrayC;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Thermal|DSC")
	TArray<float> TotalHeatFlowMw; // Total heat flow (mW or W/g, positive = endo or exo per convention)

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Thermal|DSC")
	TArray<float> ReversingHeatFlowMw; // MDSC reversing signal (heat capacity component, reveals Tg)

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Thermal|DSC")
	TArray<float> NonReversingHeatFlowMw; // MDSC non-reversing signal (kinetic relaxation, curing)

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Thermal|DSC")
	TArray<FDSCEvent> DetectedTransitions;

	FDSCCurve()
		: SampleId(TEXT(""))
		, HeatingRateCPerMin(10.0)
	{
	}
};

/**
 * A discrete mass loss step in Thermogravimetric Analysis (TGA).
 */
USTRUCT(BlueprintType)
struct LABCRAFTREACTIONENGINE_API FTGAStep
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Thermal|TGA")
	double OnsetTemperatureC;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Thermal|TGA")
	double MidpointTemperatureC; // Peak DTG temperature

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Thermal|TGA")
	double EndTemperatureC;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Thermal|TGA")
	double MassLossPercent; // Delta m / m_0 * 100%

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Thermal|TGA")
	double StoichiometricMolecularWeightLost; // g/mol (e.g. 18.015 for H2O)

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Thermal|TGA")
	FString EvolvedGasSpecies; // e.g. "H2O", "CO", "CO2"

	FTGAStep()
		: OnsetTemperatureC(0.0)
		, MidpointTemperatureC(0.0)
		, EndTemperatureC(0.0)
		, MassLossPercent(0.0)
		, StoichiometricMolecularWeightLost(0.0)
		, EvolvedGasSpecies(TEXT(""))
	{
	}
};

/**
 * Full Thermogravimetric Analysis (TGA) percent mass loss and DTG derivative curve.
 */
USTRUCT(BlueprintType)
struct LABCRAFTREACTIONENGINE_API FTGACurve
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Thermal|TGA")
	FString SampleId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Thermal|TGA")
	double InitialMassMg;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Thermal|TGA")
	double HeatingRateCPerMin;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Thermal|TGA")
	TArray<float> TemperatureArrayC;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Thermal|TGA")
	TArray<float> PercentMassRemaining; // 100.0% down to residue

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Thermal|TGA")
	TArray<float> DerivativeMassLoss; // DTG: -dm/dT (% / deg C)

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Thermal|TGA")
	TArray<FTGAStep> DetectedSteps;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Thermal|TGA")
	double FinalResiduePercent;

	FTGACurve()
		: SampleId(TEXT(""))
		, InitialMassMg(10.0)
		, HeatingRateCPerMin(10.0)
		, FinalResiduePercent(0.0)
	{
	}
};

/**
 * Pure C++ analytical model for DSC heat flow and TGA stoichiometric thermal decomposition.
 */
class LABCRAFTREACTIONENGINE_API FThermalAnalysisModel
{
public:
	/**
	 * Computes kinetic peak temperature shift due to non-isothermal heating rate (Kissinger-Ozawa model).
	 * Delta T_shift = BetaFactor * ln(HeatingRate / ReferenceRate)
	 */
	static double CalculateHeatingRateShift(double BasePeakTempC, double HeatingRateCPerMin, double ReferenceRateCPerMin = 10.0);

	/**
	 * Simulates Differential Scanning Calorimetry (DSC) with total, reversing, and non-reversing heat flow.
	 */
	static FDSCCurve SimulateDSC(
		const FString& MaterialId,
		double StartTempC = 25.0,
		double EndTempC = 300.0,
		double HeatingRateCPerMin = 10.0,
		bool bModulated = true);

	/**
	 * Simulates Thermogravimetric Analysis (TGA) with stoichiometric dehydration/decomposition steps.
	 */
	static FTGACurve SimulateTGA(
		const FString& MaterialId,
		double InitialMassMg = 10.0,
		double StartTempC = 25.0,
		double EndTempC = 800.0,
		double HeatingRateCPerMin = 10.0);

	/**
	 * Serializes thermal curves and event metadata into a structured JSON string.
	 */
	static FString SerializeToStandardFormat(const FDSCCurve& DscCurve, const FTGACurve& TgaCurve, const FString& InstrumentId, const FString& OperatorName);
};
