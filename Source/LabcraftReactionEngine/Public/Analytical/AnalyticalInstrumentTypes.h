// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Thermodynamics/ThermodynamicTypes.h"
#include "Thermodynamics/AnalyticalTypes.h"
#include "AnalyticalInstrumentTypes.generated.h"

/**
 * Operating state machine states for analytical instrumentation.
 */
UENUM(BlueprintType)
enum class EInstrumentState : uint8
{
	Idle                 UMETA(DisplayName = "Idle"),
	SampleLoaded         UMETA(DisplayName = "Sample Loaded"),
	Calibrating          UMETA(DisplayName = "Calibrating"),
	Measuring            UMETA(DisplayName = "Measuring"),
	Processing           UMETA(DisplayName = "Processing"),
	CalibrationExpired   UMETA(DisplayName = "Calibration Expired"),
	ErrorInterrupted     UMETA(DisplayName = "Error / Interrupted"),
	MaintenanceRequired  UMETA(DisplayName = "Maintenance Required")
};

/**
 * Families of analytical instrumentation (matches design/gdd/analytical-instruments.md)
 */
UENUM(BlueprintType)
enum class EInstrumentFamily : uint8
{
	UV_Vis             UMETA(DisplayName = "UV-Vis Spectrophotometer"),
	FTIR               UMETA(DisplayName = "FTIR Spectrometer"),
	H1_NMR             UMETA(DisplayName = "1H-NMR Spectrometer"),
	C13_NMR            UMETA(DisplayName = "13C-NMR Spectrometer"),
	GC_MS              UMETA(DisplayName = "Gas Chromatography-MS"),
	LC_MS              UMETA(DisplayName = "Liquid Chromatography-MS"),
	HPLC               UMETA(DisplayName = "HPLC"),
	Raman              UMETA(DisplayName = "Raman Spectrometer"),
	XRD_Powder         UMETA(DisplayName = "X-Ray Diffractometer"),
	ICP_MS             UMETA(DisplayName = "ICP-MS")
};

/**
 * Container physical types for laboratory sample preparation.
 */
UENUM(BlueprintType)
enum class EContainerType : uint8
{
	None                 UMETA(DisplayName = "None"),
	NMR_Tube_5mm         UMETA(DisplayName = "5mm NMR Tube"),
	NMR_Tube_10mm        UMETA(DisplayName = "10mm NMR Tube"),
	Quartz_Cuvette_1cm   UMETA(DisplayName = "1cm Quartz Cuvette"),
	Glass_Cuvette_1cm    UMETA(DisplayName = "1cm Optical Glass Cuvette"),
	GC_Vial_Septum       UMETA(DisplayName = "2mL GC Vial with PTFE/Silicone Septum"),
	HPLC_Vial            UMETA(DisplayName = "2mL HPLC Vial"),
	Thermal_Alumina_Pan  UMETA(DisplayName = "Alumina DSC/TGA Pan"),
	Thermal_Platinum_Pan UMETA(DisplayName = "Platinum TGA Pan")
};

/**
 * Result classification for sample prep and container matrix checks.
 */
UENUM(BlueprintType)
enum class EMatrixCompatibility : uint8
{
	Compatible           UMETA(DisplayName = "Compatible"),
	SolventMismatch      UMETA(DisplayName = "Solvent Mismatch"),
	NonDeuteratedSolvent UMETA(DisplayName = "Non-Deuterated Solvent (Lock Failure)"),
	VolumeBelowMinimum   UMETA(DisplayName = "Volume Below Minimum Threshold"),
	ContainerMismatch    UMETA(DisplayName = "Container Incompatible with Instrument"),
	IncompatibleMatrix   UMETA(DisplayName = "Incompatible Sample Matrix / Solute")
};

/**
 * Skill tier required to operate the instrument (matches project.yaml skill_tree_tier_names)
 */
UENUM(BlueprintType)
enum class EInstrumentTier : uint8
{
	Novice       UMETA(DisplayName = "Novice"),
	Adept        UMETA(DisplayName = "Adept"),
	Expert       UMETA(DisplayName = "Expert"),
	Master       UMETA(DisplayName = "Master"),
	Grandmaster  UMETA(DisplayName = "Grandmaster")
};

/**
 * Calibration state for an instrument: drift over time requires periodic recalibration.
 * Equation: D(t) = D_0 + alpha_drift * t
 */
USTRUCT(BlueprintType)
struct LABCRAFTREACTIONENGINE_API FInstrumentCalibration
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Instrument|Calibration")
	FString CalibratedBy;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Instrument|Calibration")
	FString CalibrationStandard; // e.g. "TMS", "Holmium Oxide", "Toluene"

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Instrument|Calibration")
	double InitialDrift; // D_0 initial calibration offset percentage

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Instrument|Calibration")
	double HoursSinceCalibration;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Instrument|Calibration")
	double DriftPerHourPercent; // alpha_drift rate of degradation

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Instrument|Calibration")
	double MaxAllowedDriftPercent; // D_max threshold before CalibrationExpired

	FInstrumentCalibration()
		: CalibratedBy(TEXT("Factory"))
		, CalibrationStandard(TEXT("InternalStandard"))
		, InitialDrift(0.0)
		, HoursSinceCalibration(0.0)
		, DriftPerHourPercent(0.5)
		, MaxAllowedDriftPercent(5.0)
	{
	}

	/**
	 * Returns total drift percentage: D(t) = D_0 + alpha_drift * t
	 */
	double GetEffectiveDriftPercent() const
	{
		return InitialDrift + (HoursSinceCalibration * DriftPerHourPercent);
	}

	/**
	 * Returns true if drift exceeds threshold (Creative Mode bypasses lockout).
	 */
	bool IsExpired(bool bCreativeMode = false) const
	{
		if (bCreativeMode)
		{
			return false;
		}
		return GetEffectiveDriftPercent() > MaxAllowedDriftPercent;
	}

	/**
	 * Resets drift to zero and updates calibration metadata.
	 */
	void Reset(const FString& InCalibratedBy, const FString& InStandard)
	{
		CalibratedBy = InCalibratedBy;
		CalibrationStandard = InStandard;
		InitialDrift = 0.0;
		HoursSinceCalibration = 0.0;
	}
};

/**
 * A physical sample loaded into an instrument for analysis.
 */
USTRUCT(BlueprintType)
struct LABCRAFTREACTIONENGINE_API FAnalyticalSample
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sample")
	FString SampleId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sample")
	FString CompoundId; // Key into FChemicalDatabase / InChIKey

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sample")
	FString Solvent; // e.g. CDCl3, DMSO-d6, Acetonitrile, Water

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sample")
	EContainerType ContainerType;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sample")
	double ConcentrationMgPerMl;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sample")
	double VolumeMl;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sample")
	double AliquotTimestampHours;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sample")
	double MaxQueueTimeHours; // Time before sample degrades on autosampler tray

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sample")
	bool bIsPure;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sample")
	bool bIsDegraded;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sample")
	TArray<FString> ContaminantIds;

	FAnalyticalSample()
		: SampleId(TEXT("Unlabeled"))
		, CompoundId(TEXT(""))
		, Solvent(TEXT("CDCl3"))
		, ContainerType(EContainerType::NMR_Tube_5mm)
		, ConcentrationMgPerMl(1.0)
		, VolumeMl(0.6)
		, AliquotTimestampHours(0.0)
		, MaxQueueTimeHours(24.0)
		, bIsPure(true)
		, bIsDegraded(false)
	{
	}

	/**
	 * Evaluates sample degradation against current simulation time.
	 */
	bool CheckDegradation(double CurrentTimeHours)
	{
		if ((CurrentTimeHours - AliquotTimestampHours) > MaxQueueTimeHours)
		{
			bIsDegraded = true;
		}
		return bIsDegraded;
	}
};

/**
 * Item in the autosampler queue with priority scheduling.
 */
USTRUCT(BlueprintType)
struct LABCRAFTREACTIONENGINE_API FAutosamplerQueueItem
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Autosampler")
	FAnalyticalSample Sample;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Autosampler")
	int32 Priority; // Higher value = higher priority

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Autosampler")
	double EnqueueTimeHours;

	FAutosamplerQueueItem()
		: Priority(0)
		, EnqueueTimeHours(0.0)
	{
	}

	FAutosamplerQueueItem(const FAnalyticalSample& InSample, int32 InPriority, double InEnqueueTime)
		: Sample(InSample)
		, Priority(InPriority)
		, EnqueueTimeHours(InEnqueueTime)
	{
	}
};

/**
 * Autosampler FIFO queue with priority reordering and degradation monitoring.
 */
USTRUCT(BlueprintType)
struct LABCRAFTREACTIONENGINE_API FAutosamplerQueue
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Autosampler")
	TArray<FAutosamplerQueueItem> Items;

	/**
	 * Adds a sample to the queue. Higher priority items are placed ahead of lower priority ones.
	 */
	void Enqueue(const FAnalyticalSample& Sample, int32 Priority = 0, double EnqueueTimeHours = 0.0)
	{
		FAutosamplerQueueItem NewItem(Sample, Priority, EnqueueTimeHours);
		int32 InsertIndex = Items.Num();
		for (int32 i = 0; i < Items.Num(); ++i)
		{
			if (Priority > Items[i].Priority)
			{
				InsertIndex = i;
				break;
			}
		}
		Items.Insert(NewItem, InsertIndex);
	}

	/**
	 * Pops the next highest priority / oldest sample from the queue.
	 */
	bool Dequeue(FAnalyticalSample& OutSample)
	{
		if (Items.Num() == 0)
		{
			return false;
		}
		OutSample = Items[0].Sample;
		Items.RemoveAt(0);
		return true;
	}

	/**
	 * Re-sorts queue by priority then arrival time.
	 */
	void ReorderPriority(int32 ItemIndex, int32 NewPriority)
	{
		if (Items.IsValidIndex(ItemIndex))
		{
			FAutosamplerQueueItem Item = Items[ItemIndex];
			Item.Priority = NewPriority;
			Items.RemoveAt(ItemIndex);
			Enqueue(Item.Sample, Item.Priority, Item.EnqueueTimeHours);
		}
	}

	/**
	 * Checks all queued samples against current simulation time and flags degradation.
	 * Returns the count of degraded samples.
	 */
	int32 CheckAndFlagDegradation(double CurrentTimeHours)
	{
		int32 DegradedCount = 0;
		for (FAutosamplerQueueItem& Item : Items)
		{
			if (Item.Sample.CheckDegradation(CurrentTimeHours))
			{
				DegradedCount++;
			}
		}
		return DegradedCount;
	}

	int32 Num() const { return Items.Num(); }
	void Clear() { Items.Empty(); }
};

/**
 * Configuration snapshot of an installed analytical instrument archetype.
 */
USTRUCT(BlueprintType)
struct LABCRAFTREACTIONENGINE_API FInstrumentConfig
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Instrument")
	FString InstrumentId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Instrument")
	FString DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Instrument")
	EInstrumentFamily Family;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Instrument")
	EInstrumentTier RequiredSkillTier;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Instrument")
	FInstrumentCalibration Calibration;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Instrument")
	double FieldFrequencyMHz; // NMR field strength, ignored for non-NMR

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Instrument")
	bool bIsOperational;

	FInstrumentConfig()
		: InstrumentId(TEXT("UnnamedInstrument"))
		, DisplayName(TEXT("Unnamed Analytical Instrument"))
		, Family(EInstrumentFamily::UV_Vis)
		, RequiredSkillTier(EInstrumentTier::Novice)
		, FieldFrequencyMHz(600.0)
		, bIsOperational(true)
	{
	}
};

/**
 * Result of running an analysis: raw spectrum plus instrument's assessment.
 */
USTRUCT(BlueprintType)
struct LABCRAFTREACTIONENGINE_API FAnalysisResult
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Analysis")
	FString InstrumentId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Analysis")
	FString SampleId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Analysis")
	FBlueprintChemicalSpectrumData Spectrum;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Analysis")
	double MeasurementTimeSeconds;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Analysis")
	double SignalToNoiseRatio;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Analysis")
	bool bIdentificationConfident;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Analysis")
	FString IdentifiedCompound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Analysis")
	FString InterpretationNotes;

	FAnalysisResult()
		: MeasurementTimeSeconds(0.0)
		, SignalToNoiseRatio(0.0)
		, bIdentificationConfident(false)
	{
	}
};

/**
 * Base interface contract shared by all analytical instruments.
 */
class LABCRAFTREACTIONENGINE_API FAnalyticalInstrumentBase
{
public:
	FAnalyticalInstrumentBase(const FInstrumentConfig& InConfig);
	virtual ~FAnalyticalInstrumentBase() = default;

	virtual FAnalysisResult RunAnalysis(const FAnalyticalSample& Sample) = 0;
	virtual double GetAnalysisTimeSeconds(const FAnalyticalSample& Sample) const = 0;

	bool MeetsSkillRequirement(EInstrumentTier PlayerSkillTier) const;
	void AdvanceCalibrationHours(double Hours);
	void Recalibrate(const FString& CalibratedBy, const FString& Standard);

	const FInstrumentConfig& GetConfig() const { return Config; }
	FInstrumentCalibration& GetCalibration() { return Calibration; }

protected:
	FInstrumentConfig Config;
	FInstrumentCalibration Calibration;
};

/**
 * Helper to generate spectra without a full instrument config.
 */
LABCRAFTREACTIONENGINE_API FBlueprintChemicalSpectrumData GenerateSpectrumForInstrument(
	EInstrumentFamily Family,
	const FString& CompoundId,
	double FieldFrequencyMHz = 600.0,
	const FString& Solvent = TEXT("CDCl3"));
