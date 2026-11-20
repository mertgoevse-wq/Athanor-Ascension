// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SWidget.h"
#include "Widgets/Views/SListView.h"
#include "Widgets/Views/STableRow.h"
#include "Widgets/Views/STableViewBase.h"
#include "Layout/Geometry.h"
#include "Styling/SlateColor.h"
#include "Styling/SlateTypes.h"
#include "Framework/Application/SlateApplication.h"
#include "ChemBoxKineticsGraphWidget.generated.h"

class SKineticsGraphSlate;

USTRUCT(BlueprintType)
struct FKineticsDataPoint
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadWrite, Category = "ChemBox|Kinetics")
    float Time = 0.0f;

    UPROPERTY(BlueprintReadWrite, Category = "ChemBox|Kinetics")
    float Concentration = 0.0f;
};


USTRUCT(BlueprintType)
struct FKineticsSpeciesData
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadWrite, Category = "ChemBox|Kinetics")
    FString SpeciesName;

    UPROPERTY(BlueprintReadWrite, Category = "ChemBox|Kinetics")
    FLinearColor CurveColor = FLinearColor::White;

    UPROPERTY(BlueprintReadWrite, Category = "ChemBox|Kinetics")
    TArray<FKineticsDataPoint> History;

    UPROPERTY(BlueprintReadWrite, Category = "ChemBox|Kinetics")
    float MaxConcentration = 0.0f;

    UPROPERTY(BlueprintReadWrite, Category = "ChemBox|Kinetics")
    float PeakRateTime = 0.0f;

    UPROPERTY(BlueprintReadWrite, Category = "ChemBox|Kinetics")
    float EquivalencePointTime = 0.0f;
};

/**
 * Kinetics Graph Widget - Real-time Arrhenius/Eyring concentration vs time visualization.
 * Uses FSlateDrawElement::MakeLines for GPU-accelerated vector rendering at 60 FPS.
 * Supports time scrubbing, log/lin Y-axis, and peak annotations.
 */
UCLASS()
class LABCRAFT_API UChemBoxKineticsGraphWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    UChemBoxKineticsGraphWidget(const FObjectInitializer& ObjectInitializer);

    /** Set species data for rendering */
    UFUNCTION(BlueprintCallable, Category = "ChemBox|Kinetics")
    void SetSpeciesData(const TArray<FKineticsSpeciesData>& InSpeciesData);

    /** Add a new data point for a species (called from simulation thread) */
    UFUNCTION(BlueprintCallable, Category = "ChemBox|Kinetics")
    void AddDataPoint(const FString& SpeciesName, float Time, float Concentration);

    /** Clear all history */
    UFUNCTION(BlueprintCallable, Category = "ChemBox|Kinetics")
    void ClearHistory();

    /** Toggle logarithmic Y-axis */
    UFUNCTION(BlueprintCallable, Category = "ChemBox|Kinetics")
    void SetLogarithmicYAxis(bool bLogarithmic);

    /** Set scrubber time position (for time scrubbing crosshair) */
    UFUNCTION(BlueprintCallable, Category = "ChemBox|Kinetics")
    void SetScrubberTime(float Time);

    /** Get interpolated concentrations at scrubber position */
    UFUNCTION(BlueprintCallable, Category = "ChemBox|Kinetics")
    TMap<FString, float> GetScrubberConcentrations() const;

    /** Set time window (visible time range) */
    UFUNCTION(BlueprintCallable, Category = "ChemBox|Kinetics")
    void SetTimeWindow(float MinTime, float MaxTime);

    /** Set concentration range (for manual Y-axis scaling) */
    UFUNCTION(BlueprintCallable, Category = "ChemBox|Kinetics")
    void SetConcentrationRange(float MinConc, float MaxConc);

    /** Enable/disable peak annotations */
    UFUNCTION(BlueprintCallable, Category = "ChemBox|Kinetics")
    void SetShowPeakAnnotations(bool bShow);

    /** Get current frame render time (for performance monitoring) */
    UFUNCTION(BlueprintPure, Category = "ChemBox|Kinetics")
    float GetLastFrameRenderTimeMs() const { return LastFrameRenderTimeMs; }

    // Properties
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox|Kinetics")
    bool bLogarithmicYAxis = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox|Kinetics")
    bool bShowPeakAnnotations = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox|Kinetics")
    bool bShowGrid = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox|Kinetics")
    float TimeWindowMin = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox|Kinetics")
    float TimeWindowMax = 60.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox|Kinetics")
    float ConcentrationMin = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChemBox|Kinetics")
    float ConcentrationMax = 1.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ChemBox|Kinetics")
    float ScrubberTime = 0.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ChemBox|Kinetics")
    int32 MaxDataPointsPerSpecies = 1000;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ChemBox|Kinetics")
    int32 MaxSpecies = 12;

protected:
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;
    virtual TSharedRef<SWidget> RebuildWidget() override;

private:
    void UpdateSlateData();
    void CalculatePeakAnnotations();

    TSharedPtr<SKineticsGraphSlate> KineticsGraphSlate;
    TArray<FKineticsSpeciesData> SpeciesData;
    float LastFrameRenderTimeMs = 0.0f;
    bool bSlateNeedsUpdate = false;
};

/**
 * Slate widget for high-performance kinetics graph rendering.
 * Uses FSlateDrawElement::MakeLines for vector curve drawing.
 */
class SKineticsGraphSlate : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SKineticsGraphSlate) {}
        SLATE_ARGUMENT(TWeakObjectPtr<UChemBoxKineticsGraphWidget>, OwnerWidget)
    SLATE_END_ARGS()

    void Construct(const FArguments& InArgs);

    void SetSpeciesData(const TArray<FKineticsSpeciesData>& InSpeciesData);
    void SetLogarithmicYAxis(bool bLogarithmic);
    void SetScrubberTime(float Time);
    void SetTimeWindow(float MinTime, float MaxTime);
    void SetConcentrationRange(float MinConc, float MaxConc);
    void SetShowPeakAnnotations(bool bShow);
    void SetShowGrid(bool bShow);
    void ClearHistory();

    TMap<FString, float> GetScrubberConcentrations() const;

protected:
    virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;
    virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override;

private:
    struct FCurveRenderData
    {
        FString SpeciesName;
        FLinearColor Color;
        TArray<FVector2D> ScreenPoints;  // Pre-computed screen coordinates
        float MaxConcentration = 0.0f;
        float PeakRateTime = 0.0f;
        float EquivalencePointTime = 0.0f;
    };

    TWeakObjectPtr<UChemBoxKineticsGraphWidget> OwnerWidget;
    TArray<FCurveRenderData> Curves;
    bool bLogarithmicYAxis = false;
    bool bShowPeakAnnotations = true;
    bool bShowGrid = true;
    float TimeWindowMin = 0.0f;
    float TimeWindowMax = 60.0f;
    float ConcentrationMin = 0.0f;
    float ConcentrationMax = 1.0f;
    float ScrubberTime = 0.0f;
    mutable float LastFrameTimeMs = 0.0f;

    // Coordinate transformation
    FVector2D DataToScreen(const FVector2D& DataPoint, const FGeometry& Geometry) const;
    FVector2D ScreenToData(const FVector2D& ScreenPoint, const FGeometry& Geometry) const;

    // Rendering helpers
    void DrawGrid(const FGeometry& Geometry, FSlateWindowElementList& OutDrawElements, int32 LayerId) const;
    void DrawCurves(const FGeometry& Geometry, FSlateWindowElementList& OutDrawElements, int32 LayerId) const;
    void DrawScrubber(const FGeometry& Geometry, FSlateWindowElementList& OutDrawElements, int32 LayerId) const;
    void DrawAnnotations(const FGeometry& Geometry, FSlateWindowElementList& OutDrawElements, int32 LayerId) const;
    void DrawAxisLabels(const FGeometry& Geometry, FSlateWindowElementList& OutDrawElements, int32 LayerId) const;

    // Peak detection
    void CalculatePeakData();
};