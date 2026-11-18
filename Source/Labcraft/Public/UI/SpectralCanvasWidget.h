// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "SpectralCanvasWidget.generated.h"

/**
 * Data representation of a discrete spectral peak for plotting, picking, and ledger display.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FSpectralPeakData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spectral")
	int32 PeakIndex;

	/** Chemical shift (ppm for NMR), m/z (for MS), or retention time (seconds for HPLC). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spectral")
	float ChemicalShiftX;

	/** Normalized peak height / relative abundance (0.0 to 100.0). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spectral")
	float IntensityY;

	/** Multiplicity splitting descriptor (Singlet, Doublet, Triplet, Quartet, Multiplet). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spectral")
	FString Multiplicity;

	/** Numerical integration area (e.g., 1.0, 2.0, 3.0 protons). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spectral")
	float IntegralArea;

	/** Functional group assignment deduced by rule/library deconvolution. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spectral")
	FString FunctionalGroupAssignment;

	/** Homonuclear scalar coupling constant J in Hertz (0.0 if singlet/unresolved). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spectral")
	float CouplingConstantHz;

	FSpectralPeakData()
		: PeakIndex(0)
		, ChemicalShiftX(0.0f)
		, IntensityY(0.0f)
		, Multiplicity(TEXT("Singlet"))
		, IntegralArea(1.0f)
		, FunctionalGroupAssignment(TEXT(""))
		, CouplingConstantHz(0.0f)
	{
	}

	FSpectralPeakData(int32 InIdx, float InX, float InY, const FString& InMult, float InArea, const FString& InGroup, float InJ = 0.0f)
		: PeakIndex(InIdx)
		, ChemicalShiftX(InX)
		, IntensityY(InY)
		, Multiplicity(InMult)
		, IntegralArea(InArea)
		, FunctionalGroupAssignment(InGroup)
		, CouplingConstantHz(InJ)
	{
	}
};

/**
 * Plottable continuous or discretized data series for spectral curves.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FSpectralDataSeries
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spectral")
	FString SeriesName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spectral")
	TArray<FVector2D> DataPoints;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spectral")
	FLinearColor StrokeColor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spectral")
	bool bIsDashed;

	FSpectralDataSeries()
		: SeriesName(TEXT("Sample"))
		, StrokeColor(FLinearColor(0.165f, 0.616f, 0.561f, 1.0f)) // Emerald #2A9D8F
		, bIsDashed(false)
	{
	}
};

/**
 * Region of Interest (ROI) bounding limits for canvas display.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FCanvasROI
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spectral")
	float MinX;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spectral")
	float MaxX;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spectral")
	float MinY;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spectral")
	float MaxY;

	FCanvasROI()
		: MinX(0.0f)
		, MaxX(14.0f)
		, MinY(0.0f)
		, MaxY(110.0f)
	{
	}

	FCanvasROI(float InMinX, float InMaxX, float InMinY, float InMaxY)
		: MinX(InMinX)
		, MaxX(InMaxX)
		, MinY(InMinY)
		, MaxY(InMaxY)
	{
	}
};

/**
 * High-performance 2D spectral plotting canvas widget for NMR, GC-MS, and HPLC.
 * Features inverted horizontal coordinate mapping (14 to 0 ppm for NMR), ROI box zoom,
 * magnetic peak picking (<= 20 px snap threshold), trapezoidal baseline integration,
 * and high-contrast tabular accessibility mode.
 */
UCLASS()
class LABCRAFT_API ULabcraftSpectralCanvasWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	ULabcraftSpectralCanvasWidget(const FObjectInitializer& ObjectInitializer);

	virtual void NativeConstruct() override;
	virtual int32 NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

	// =========================================================================
	// Data Series & Peaks Configuration
	// =========================================================================

	UFUNCTION(BlueprintCallable, Category = "SpectralCanvas|Data")
	void SetPrimarySpectrum(const TArray<FVector2D>& InPoints, const FString& InSeriesName = TEXT("Sample"));

	UFUNCTION(BlueprintCallable, Category = "SpectralCanvas|Data")
	void SetReferenceSpectrum(const TArray<FVector2D>& InPoints, const FString& InSeriesName = TEXT("Reference Standard"));

	UFUNCTION(BlueprintCallable, Category = "SpectralCanvas|Data")
	void ClearReferenceSpectrum();

	UFUNCTION(BlueprintCallable, Category = "SpectralCanvas|Data")
	void SetDetectedPeaks(const TArray<FSpectralPeakData>& InPeaks);

	UFUNCTION(BlueprintCallable, Category = "SpectralCanvas|Data")
	void SetAxisConfiguration(bool bInInvertXAxis, float InDefaultMinX, float InDefaultMaxX, float InDefaultMinY = 0.0f, float InDefaultMaxY = 110.0f);

	// =========================================================================
	// Coordinate Transformations (Headless Automation Friendly)
	// =========================================================================

	UFUNCTION(BlueprintPure, Category = "SpectralCanvas|Coordinates")
	FVector2D DataToScreen(const FVector2D& DataPos, const FVector2D& CanvasSize) const;

	UFUNCTION(BlueprintPure, Category = "SpectralCanvas|Coordinates")
	FVector2D ScreenToData(const FVector2D& ScreenPos, const FVector2D& CanvasSize) const;

	// =========================================================================
	// Navigation: Box Zoom, Pan, Amplitude Scaling & Gamepad
	// =========================================================================

	UFUNCTION(BlueprintCallable, Category = "SpectralCanvas|Navigation")
	void StartBoxZoom(const FVector2D& ScreenStartPos);

	UFUNCTION(BlueprintCallable, Category = "SpectralCanvas|Navigation")
	void UpdateBoxZoom(const FVector2D& ScreenCurrentPos);

	UFUNCTION(BlueprintCallable, Category = "SpectralCanvas|Navigation")
	bool ApplyBoxZoom(const FVector2D& ScreenStart, const FVector2D& ScreenEnd, const FVector2D& CanvasSize);

	UFUNCTION(BlueprintCallable, Category = "SpectralCanvas|Navigation")
	void PanCanvas(const FVector2D& ScreenDelta, const FVector2D& CanvasSize);

	UFUNCTION(BlueprintCallable, Category = "SpectralCanvas|Navigation")
	void ApplyVerticalScale(float WheelDelta);

	UFUNCTION(BlueprintCallable, Category = "SpectralCanvas|Navigation")
	void ApplyGamepadZoom(float TriggerDelta, const FVector2D& ReticleScreenPos, const FVector2D& CanvasSize);

	UFUNCTION(BlueprintCallable, Category = "SpectralCanvas|Navigation")
	void ResetZoom();

	// =========================================================================
	// Magnetic Peak Picking
	// =========================================================================

	UFUNCTION(BlueprintPure, Category = "SpectralCanvas|PeakPicking")
	bool FindNearestPeak(const FVector2D& ScreenCursor, const FVector2D& CanvasSize, float SnapRadiusPixels, FSpectralPeakData& OutPeak, FVector2D& OutSnappedScreenPos) const;

	UFUNCTION(BlueprintPure, Category = "SpectralCanvas|PeakPicking")
	static FString FormatPeakTooltip(const FSpectralPeakData& Peak);

	// =========================================================================
	// Trapezoidal Baseline Integration
	// =========================================================================

	UFUNCTION(BlueprintCallable, Category = "SpectralCanvas|Integration")
	void SetIntegrationRange(float StartDataX, float EndDataX);

	UFUNCTION(BlueprintPure, Category = "SpectralCanvas|Integration")
	float CalculateTrapezoidalIntegral(float StartDataX, float EndDataX) const;

	UFUNCTION(BlueprintPure, Category = "SpectralCanvas|Integration")
	static float CalculateNormalizedProtons(float RawIntegralArea, float SingleProtonCalibrationConstant);

	UFUNCTION(BlueprintPure, Category = "SpectralCanvas|Integration")
	TArray<FVector2D> GenerateIntegrationStepCurve(float StartDataX, float EndDataX, int32 SamplePoints = 50) const;

	// =========================================================================
	// Accessibility & Colorblind Support
	// =========================================================================

	UFUNCTION(BlueprintCallable, Category = "SpectralCanvas|Accessibility")
	void SetAccessibilityTabularMode(bool bEnableTabular);

	UFUNCTION(BlueprintCallable, Category = "SpectralCanvas|Accessibility")
	void ToggleAccessibilityTabularMode();

	UFUNCTION(BlueprintPure, Category = "SpectralCanvas|Accessibility")
	bool IsAccessibilityTabularMode() const { return bAccessibilityTabularView; }

	UFUNCTION(BlueprintPure, Category = "SpectralCanvas|Accessibility")
	static FString FormatPeakScreenReaderText(const FSpectralPeakData& Peak);

	// =========================================================================
	// Getters
	// =========================================================================

	UFUNCTION(BlueprintPure, Category = "SpectralCanvas|State")
	const FCanvasROI& GetActiveROI() const { return ActiveROI; }

	UFUNCTION(BlueprintPure, Category = "SpectralCanvas|State")
	const FCanvasROI& GetDefaultROI() const { return DefaultROI; }

	UFUNCTION(BlueprintPure, Category = "SpectralCanvas|State")
	float GetVerticalAmplitudeScale() const { return VerticalAmplitudeScale; }

	UFUNCTION(BlueprintPure, Category = "SpectralCanvas|State")
	bool IsXAxisInverted() const { return bInvertXAxis; }

	UFUNCTION(BlueprintPure, Category = "SpectralCanvas|State")
	const TArray<FSpectralPeakData>& GetDetectedPeaks() const { return DetectedPeaks; }

	UFUNCTION(BlueprintPure, Category = "SpectralCanvas|State")
	bool IsBoxZoomActive() const { return bIsBoxZoomDragging; }

	UFUNCTION(BlueprintPure, Category = "SpectralCanvas|State")
	FVector2D GetBoxZoomStart() const { return BoxZoomStartPos; }

	UFUNCTION(BlueprintPure, Category = "SpectralCanvas|State")
	FVector2D GetBoxZoomCurrent() const { return BoxZoomCurrentPos; }

	UFUNCTION(BlueprintPure, Category = "SpectralCanvas|State")
	bool HasReferenceSpectrum() const { return ReferenceSeries.RawPoints.Num() > 0; }

protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SpectralCanvas|Configuration")
	bool bInvertXAxis;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SpectralCanvas|Configuration")
	FCanvasROI DefaultROI;

	UPROPERTY(BlueprintReadOnly, Category = "SpectralCanvas|State")
	FCanvasROI ActiveROI;

	UPROPERTY(BlueprintReadOnly, Category = "SpectralCanvas|State")
	float VerticalAmplitudeScale;

	UPROPERTY(BlueprintReadOnly, Category = "SpectralCanvas|State")
	bool bAccessibilityTabularView;

	// Primary and Reference data series
	struct FInternalSeries
	{
		FString Name;
		TArray<FVector2D> RawPoints;
		FLinearColor Color;
		bool bIsDashed;
	};

	FInternalSeries PrimarySeries;
	FInternalSeries ReferenceSeries;

	UPROPERTY(BlueprintReadOnly, Category = "SpectralCanvas|State")
	TArray<FSpectralPeakData> DetectedPeaks;

	// Interactive Box Zoom state
	bool bIsBoxZoomDragging;
	FVector2D BoxZoomStartPos;
	FVector2D BoxZoomCurrentPos;

	// Active Integration Range
	bool bHasActiveIntegration;
	float IntegrationStartDataX;
	float IntegrationEndDataX;
};
