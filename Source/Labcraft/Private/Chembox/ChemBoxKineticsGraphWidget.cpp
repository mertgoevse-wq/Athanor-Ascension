// Copyright Epic Games, Inc. All Rights Reserved.

#include "ChemBox/ChemBoxKineticsGraphWidget.h"
#include "Widgets/Views/SListView.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/DrawElements.h"

void UChemBoxKineticsGraphWidget::NativeConstruct()
{
    Super::NativeConstruct();
    UpdateSlateData();
}

void UChemBoxKineticsGraphWidget::NativeDestruct()
{
    Super::NativeDestruct();
}

TSharedRef<SWidget> UChemBoxKineticsGraphWidget::RebuildWidget()
{
    KineticsGraphSlate = SNew(SKineticsGraphSlate).OwnerWidget(this);
    return KineticsGraphSlate.ToSharedRef();
}

void UChemBoxKineticsGraphWidget::SetSpeciesData(const TArray<FKineticsSpeciesData>& InSpeciesData)
{
    SpeciesData = InSpeciesData;
    // Cap at max species
    if (SpeciesData.Num() > MaxSpecies)
    {
        SpeciesData.SetNum(MaxSpecies);
    }
    UpdateSlateData();
}

void UChemBoxKineticsGraphWidget::AddDataPoint(const FString& SpeciesName, float Time, float Concentration)
{
    for (FKineticsSpeciesData& Species : SpeciesData)
    {
        if (Species.SpeciesName == SpeciesName)
        {
            FKineticsDataPoint Point;
            Point.Time = Time;
            Point.Concentration = Concentration;
            Species.History.Add(Point);

            // Cap history size
            if (Species.History.Num() > MaxDataPointsPerSpecies)
            {
                Species.History.RemoveAt(0);
            }

            // Update max concentration
            Species.MaxConcentration = FMath::Max(Species.MaxConcentration, Concentration);
            break;
        }
    }

    bSlateNeedsUpdate = true;
    UpdateSlateData();
}

void UChemBoxKineticsGraphWidget::ClearHistory()
{
    for (FKineticsSpeciesData& Species : SpeciesData)
    {
        Species.History.Empty();
        Species.MaxConcentration = 0.0f;
        Species.PeakRateTime = 0.0f;
        Species.EquivalencePointTime = 0.0f;
    }
    bSlateNeedsUpdate = true;
    UpdateSlateData();
}

void UChemBoxKineticsGraphWidget::SetLogarithmicYAxis(bool bLogarithmic)
{
    bLogarithmicYAxis = bLogarithmic;
    if (KineticsGraphSlate.IsValid())
    {
        KineticsGraphSlate->SetLogarithmicYAxis(bLogarithmic);
    }
}

void UChemBoxKineticsGraphWidget::SetScrubberTime(float Time)
{
    ScrubberTime = Time;
    if (KineticsGraphSlate.IsValid())
    {
        KineticsGraphSlate->SetScrubberTime(Time);
    }
}

TMap<FString, float> UChemBoxKineticsGraphWidget::GetScrubberConcentrations() const
{
    if (KineticsGraphSlate.IsValid())
    {
        return KineticsGraphSlate->GetScrubberConcentrations();
    }
    return TMap<FString, float>();
}

void UChemBoxKineticsGraphWidget::SetTimeWindow(float MinTime, float MaxTime)
{
    TimeWindowMin = MinTime;
    TimeWindowMax = MaxTime;
    if (KineticsGraphSlate.IsValid())
    {
        KineticsGraphSlate->SetTimeWindow(MinTime, MaxTime);
    }
}

void UChemBoxKineticsGraphWidget::SetConcentrationRange(float MinConc, float MaxConc)
{
    ConcentrationMin = MinConc;
    ConcentrationMax = MaxConc;
    if (KineticsGraphSlate.IsValid())
    {
        KineticsGraphSlate->SetConcentrationRange(MinConc, MaxConc);
    }
}

void UChemBoxKineticsGraphWidget::SetShowPeakAnnotations(bool bShow)
{
    bShowPeakAnnotations = bShow;
    if (KineticsGraphSlate.IsValid())
    {
        KineticsGraphSlate->SetShowPeakAnnotations(bShow);
    }
}

void UChemBoxKineticsGraphWidget::UpdateSlateData()
{
    if (KineticsGraphSlate.IsValid())
    {
        KineticsGraphSlate->SetSpeciesData(SpeciesData);
        KineticsGraphSlate->SetLogarithmicYAxis(bLogarithmicYAxis);
        KineticsGraphSlate->SetScrubberTime(ScrubberTime);
        KineticsGraphSlate->SetTimeWindow(TimeWindowMin, TimeWindowMax);
        KineticsGraphSlate->SetConcentrationRange(ConcentrationMin, ConcentrationMax);
        KineticsGraphSlate->SetShowPeakAnnotations(bShowPeakAnnotations);
        KineticsGraphSlate->SetShowGrid(bShowGrid);
    }
}

// ============================================================================
// SKineticsGraphSlate Implementation
// ============================================================================

void SKineticsGraphSlate::Construct(const FArguments& InArgs)
{
    OwnerWidget = InArgs._OwnerWidget;
}

void SKineticsGraphSlate::SetSpeciesData(const TArray<FKineticsSpeciesData>& InSpeciesData)
{
    Curves.Empty();
    Curves.Reserve(InSpeciesData.Num());

    // Default colors for up to 12 species
    static const TArray<FLinearColor> DefaultColors = {
        FLinearColor(1.0f, 0.2f, 0.2f),  // Red
        FLinearColor(0.2f, 1.0f, 0.2f),  // Green
        FLinearColor(0.2f, 0.4f, 1.0f),  // Blue
        FLinearColor(1.0f, 1.0f, 0.2f),  // Yellow
        FLinearColor(1.0f, 0.2f, 1.0f),  // Magenta
        FLinearColor(0.2f, 1.0f, 1.0f),  // Cyan
        FLinearColor(1.0f, 0.5f, 0.0f),  // Orange
        FLinearColor(0.5f, 0.0f, 1.0f),  // Purple
        FLinearColor(0.0f, 1.0f, 0.5f),  // Spring Green
        FLinearColor(1.0f, 0.0f, 0.5f),  // Rose
        FLinearColor(0.5f, 1.0f, 0.0f),  // Lime
        FLinearColor(0.0f, 0.5f, 1.0f)   // Azure
    };

    for (int32 i = 0; i < InSpeciesData.Num(); ++i)
    {
        const FKineticsSpeciesData& Species = InSpeciesData[i];
        FCurveRenderData Curve;
        Curve.SpeciesName = Species.SpeciesName;
        Curve.Color = (i < DefaultColors.Num()) ? DefaultColors[i] : Species.CurveColor;
        Curve.MaxConcentration = Species.MaxConcentration;
        Curve.PeakRateTime = Species.PeakRateTime;
        Curve.EquivalencePointTime = Species.EquivalencePointTime;
        Curves.Add(Curve);
    }

    CalculatePeakData();
}

void SKineticsGraphSlate::SetLogarithmicYAxis(bool bLogarithmic)
{
    bLogarithmicYAxis = bLogarithmic;
}

void SKineticsGraphSlate::SetScrubberTime(float Time)
{
    ScrubberTime = Time;
}

void SKineticsGraphSlate::SetTimeWindow(float MinTime, float MaxTime)
{
    TimeWindowMin = MinTime;
    TimeWindowMax = MaxTime;
}

void SKineticsGraphSlate::SetConcentrationRange(float MinConc, float MaxConc)
{
    ConcentrationMin = MinConc;
    ConcentrationMax = MaxConc;
}

void SKineticsGraphSlate::SetShowPeakAnnotations(bool bShow)
{
    bShowPeakAnnotations = bShow;
}

void SKineticsGraphSlate::SetShowGrid(bool bShow)
{
    bShowGrid = bShow;
}

void SKineticsGraphSlate::ClearHistory()
{
    for (FCurveRenderData& Curve : Curves)
    {
        Curve.ScreenPoints.Empty();
    }
}

TMap<FString, float> SKineticsGraphSlate::GetScrubberConcentrations() const
{
    TMap<FString, float> Result;

    for (const FCurveRenderData& Curve : Curves)
    {
        if (Curve.ScreenPoints.Num() < 2)
        {
            Result.Add(Curve.SpeciesName, 0.0f);
            continue;
        }

        // Find the two screen points that bracket the scrubber time
        float ScrubberX = DataToScreen(FVector2D(ScrubberTime, 0), FGeometry()).X;

        for (int32 i = 0; i < Curve.ScreenPoints.Num() - 1; ++i)
        {
            const FVector2D& P1 = Curve.ScreenPoints[i];
            const FVector2D& P2 = Curve.ScreenPoints[i + 1];

            if (ScrubberX >= P1.X && ScrubberX <= P2.X)
            {
                // Linear interpolation
                float Alpha = (ScrubberX - P1.X) / (P2.X - P1.X);
                float InterpolatedY = FMath::Lerp(P1.Y, P2.Y, Alpha);
                float Concentration = ScreenToData(FVector2D(0, InterpolatedY), FGeometry()).Y;
                Result.Add(Curve.SpeciesName, Concentration);
                break;
            }
        }

        if (!Result.Contains(Curve.SpeciesName))
        {
            Result.Add(Curve.SpeciesName, 0.0f);
        }
    }

    return Result;
}

FVector2D SKineticsGraphSlate::DataToScreen(const FVector2D& DataPoint, const FGeometry& Geometry) const
{
    FVector2D Size = Geometry.GetLocalSize();
    float GraphLeft = 60.0f;  // Y-axis label space
    float GraphRight = Size.X - 20.0f;
    float GraphTop = 20.0f;   // Title space
    float GraphBottom = Size.Y - 40.0f; // X-axis label space

    float GraphWidth = GraphRight - GraphLeft;
    float GraphHeight = GraphBottom - GraphTop;

    // Time normalization
    float TimeRange = TimeWindowMax - TimeWindowMin;
    float NormalizedTime = TimeRange > 0 ? (DataPoint.X - TimeWindowMin) / TimeRange : 0.0f;
    float ScreenX = GraphLeft + NormalizedTime * GraphWidth;

    // Concentration normalization (log or linear)
    float ConcRange = ConcentrationMax - ConcentrationMin;
    float NormalizedConc;

    if (bLogarithmicYAxis && ConcentrationMin > 0)
    {
        float LogMin = FMath::Log10(ConcentrationMin);
        float LogMax = FMath::Log10(ConcentrationMax);
        float LogVal = FMath::Log10(FMath::Max(DataPoint.Y, ConcentrationMin));
        NormalizedConc = (LogMax - LogMin) > 0 ? (LogVal - LogMin) / (LogMax - LogMin) : 0.5f;
    }
    else
    {
        NormalizedConc = ConcRange > 0 ? (DataPoint.Y - ConcentrationMin) / ConcRange : 0.5f;
    }

    // Invert Y (screen coordinates: 0 at top)
    float ScreenY = GraphBottom - NormalizedConc * GraphHeight;

    return FVector2D(ScreenX, ScreenY);
}

FVector2D SKineticsGraphSlate::ScreenToData(const FVector2D& ScreenPoint, const FGeometry& Geometry) const
{
    FVector2D Size = Geometry.GetLocalSize();
    float GraphLeft = 60.0f;
    float GraphRight = Size.X - 20.0f;
    float GraphTop = 20.0f;
    float GraphBottom = Size.Y - 40.0f;

    float GraphWidth = GraphRight - GraphLeft;
    float GraphHeight = GraphBottom - GraphTop;

    // Time
    float NormalizedTime = GraphWidth > 0 ? (ScreenPoint.X - GraphLeft) / GraphWidth : 0.0f;
    float TimeRange = TimeWindowMax - TimeWindowMin;
    float Time = TimeWindowMin + NormalizedTime * TimeRange;

    // Concentration
    float NormalizedConc = GraphHeight > 0 ? (GraphBottom - ScreenPoint.Y) / GraphHeight : 0.5f;
    float Concentration;

    if (bLogarithmicYAxis && ConcentrationMin > 0)
    {
        float LogMin = FMath::Log10(ConcentrationMin);
        float LogMax = FMath::Log10(ConcentrationMax);
        float LogVal = LogMin + NormalizedConc * (LogMax - LogMin);
        Concentration = FMath::Pow(10.0f, LogVal);
    }
    else
    {
        float ConcRange = ConcentrationMax - ConcentrationMin;
        Concentration = ConcentrationMin + NormalizedConc * ConcRange;
    }

    return FVector2D(Time, Concentration);
}

int32 SKineticsGraphSlate::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
    uint64 StartCycles = FPlatformTime::Cycles64();

    FVector2D Size = AllottedGeometry.GetLocalSize();

    // Pre-compute screen points for all curves
    for (FCurveRenderData& Curve : Curves)
    {
        // Get the source species data from OwnerWidget
        if (OwnerWidget.IsValid())
        {
            for (const FKineticsSpeciesData& Species : OwnerWidget->SpeciesData)
            {
                if (Species.SpeciesName == Curve.SpeciesName)
                {
                    Curve.ScreenPoints.Empty();
                    Curve.ScreenPoints.Reserve(Species.History.Num());

                    for (const FKineticsDataPoint& Point : Species.History)
                    {
                        if (Point.Time >= TimeWindowMin && Point.Time <= TimeWindowMax)
                        {
                            Curve.ScreenPoints.Add(DataToScreen(FVector2D(Point.Time, Point.Concentration), AllottedGeometry));
                        }
                    }
                    break;
                }
            }
        }
    }

    // Draw background
    FSlateDrawElement::MakeBox(
        OutDrawElements,
        LayerId++,
        AllottedGeometry.ToPaintGeometry(),
        FSlateColorBrush(FLinearColor(0.05f, 0.05f, 0.1f, 1.0f))
    );

    // Draw grid
    if (bShowGrid)
    {
        DrawGrid(AllottedGeometry, OutDrawElements, LayerId++);
    }

    // Draw curves
    DrawCurves(AllottedGeometry, OutDrawElements, LayerId++);

    // Draw scrubber
    DrawScrubber(AllottedGeometry, OutDrawElements, LayerId++);

    // Draw annotations
    if (bShowPeakAnnotations)
    {
        DrawAnnotations(AllottedGeometry, OutDrawElements, LayerId++);
    }

    // Draw axis labels
    DrawAxisLabels(AllottedGeometry, OutDrawElements, LayerId++);

    uint64 EndCycles = FPlatformTime::Cycles64();
    LastFrameTimeMs = static_cast<float>((EndCycles - StartCycles) * FPlatformTime::GetSecondsPerCycle() * 1000.0);

    // Update owner widget's render time
    if (OwnerWidget.IsValid())
    {
        const_cast<UChemBoxKineticsGraphWidget*>(OwnerWidget.Get())->LastFrameRenderTimeMs = LastFrameTimeMs;
    }

    return LayerId;
}

FVector2D SKineticsGraphSlate::ComputeDesiredSize(float LayoutScaleMultiplier) const
{
    return FVector2D(800.0f, 400.0f);
}

void SKineticsGraphSlate::DrawGrid(const FGeometry& Geometry, FSlateWindowElementList& OutDrawElements, int32 LayerId) const
{
    FVector2D Size = Geometry.GetLocalSize();
    float GraphLeft = 60.0f;
    float GraphRight = Size.X - 20.0f;
    float GraphTop = 20.0f;
    float GraphBottom = Size.Y - 40.0f;

    FLinearColor GridColor(0.2f, 0.2f, 0.3f, 0.5f);

    // Vertical grid lines (time)
    int32 TimeDivisions = 10;
    for (int32 i = 0; i <= TimeDivisions; ++i)
    {
        float Alpha = static_cast<float>(i) / TimeDivisions;
        float X = GraphLeft + Alpha * (GraphRight - GraphLeft);

        FVector2D Start(X, GraphTop);
        FVector2D End(X, GraphBottom);

        FSlateDrawElement::MakeLines(
            OutDrawElements,
            LayerId,
            Geometry.ToPaintGeometry(),
            { Start, End },
            ESlateDrawEffect::None,
            GridColor,
            false,
            1.0f
        );
    }

    // Horizontal grid lines (concentration)
    int32 ConcDivisions = 8;
    for (int32 i = 0; i <= ConcDivisions; ++i)
    {
        float Alpha = static_cast<float>(i) / ConcDivisions;
        float Y;

        if (bLogarithmicYAxis && ConcentrationMin > 0)
        {
            float LogMin = FMath::Log10(ConcentrationMin);
            float LogMax = FMath::Log10(ConcentrationMax);
            float LogVal = LogMin + Alpha * (LogMax - LogMin);
            float Conc = FMath::Pow(10.0f, LogVal);
            float ConcRange = ConcentrationMax - ConcentrationMin;
            float NormalizedConc = ConcRange > 0 ? (Conc - ConcentrationMin) / ConcRange : 0.5f;
            Y = GraphBottom - NormalizedConc * (GraphBottom - GraphTop);
        }
        else
        {
            Y = GraphBottom - Alpha * (GraphBottom - GraphTop);
        }

        FVector2D Start(GraphLeft, Y);
        FVector2D End(GraphRight, Y);

        FSlateDrawElement::MakeLines(
            OutDrawElements,
            LayerId,
            Geometry.ToPaintGeometry(),
            { Start, End },
            ESlateDrawEffect::None,
            GridColor,
            false,
            1.0f
        );
    }
}

void SKineticsGraphSlate::DrawCurves(const FGeometry& Geometry, FSlateWindowElementList& OutDrawElements, int32 LayerId) const
{
    for (const FCurveRenderData& Curve : Curves)
    {
        if (Curve.ScreenPoints.Num() < 2)
        {
            continue;
        }

        FSlateDrawElement::MakeLines(
            OutDrawElements,
            LayerId,
            Geometry.ToPaintGeometry(),
            Curve.ScreenPoints,
            ESlateDrawEffect::None,
            Curve.Color,
            false,
            2.0f
        );
    }
}

void SKineticsGraphSlate::DrawScrubber(const FGeometry& Geometry, FSlateWindowElementList& OutDrawElements, int32 LayerId) const
{
    if (ScrubberTime < TimeWindowMin || ScrubberTime > TimeWindowMax)
    {
        return;
    }

    FVector2D Size = Geometry.GetLocalSize();
    float GraphLeft = 60.0f;
    float GraphRight = Size.X - 20.0f;
    float GraphTop = 20.0f;
    float GraphBottom = Size.Y - 40.0f;

    float TimeRange = TimeWindowMax - TimeWindowMin;
    float Alpha = TimeRange > 0 ? (ScrubberTime - TimeWindowMin) / TimeRange : 0.0f;
    float X = GraphLeft + Alpha * (GraphRight - GraphLeft);

    // Vertical line
    FVector2D Start(X, GraphTop);
    FVector2D End(X, GraphBottom);

    FSlateDrawElement::MakeLines(
        OutDrawElements,
        LayerId,
        Geometry.ToPaintGeometry(),
        { Start, End },
        ESlateDrawEffect::None,
        FLinearColor(1.0f, 1.0f, 1.0f, 0.8f),
        false,
        1.5f
    );

    // Crosshair circle at each curve intersection
    for (const FCurveRenderData& Curve : Curves)
    {
        if (Curve.ScreenPoints.Num() < 2)
        {
            continue;
        }

        // Find intersection
        for (int32 i = 0; i < Curve.ScreenPoints.Num() - 1; ++i)
        {
            const FVector2D& P1 = Curve.ScreenPoints[i];
            const FVector2D& P2 = Curve.ScreenPoints[i + 1];

            if (X >= P1.X && X <= P2.X)
            {
                float LerpAlpha = (X - P1.X) / (P2.X - P1.X);
                float Y = FMath::Lerp(P1.Y, P2.Y, LerpAlpha);

                // Draw crosshair marker (small circle via 4 lines)
                float MarkerSize = 4.0f;
                TArray<FVector2D> CirclePoints;
                for (int32 j = 0; j <= 8; ++j)
                {
                    float Angle = (j / 8.0f) * 2.0f * PI;
                    CirclePoints.Add(FVector2D(X + MarkerSize * FMath::Cos(Angle), Y + MarkerSize * FMath::Sin(Angle)));
                }

                FSlateDrawElement::MakeLines(
                    OutDrawElements,
                    LayerId,
                    Geometry.ToPaintGeometry(),
                    CirclePoints,
                    ESlateDrawEffect::None,
                    Curve.Color,
                    true,
                    2.0f
                );
                break;
            }
        }
    }

    // Time label at top
    FString TimeLabel = FString::Printf(TEXT("t = %.2f s"), ScrubberTime);
    // Note: Text rendering would use FSlateDrawElement::MakeText in a real implementation
}

void SKineticsGraphSlate::DrawAnnotations(const FGeometry& Geometry, FSlateWindowElementList& OutDrawElements, int32 LayerId) const
{
    for (const FCurveRenderData& Curve : Curves)
    {
        // Peak rate annotation
        if (Curve.PeakRateTime > TimeWindowMin && Curve.PeakRateTime < TimeWindowMax)
        {
            // Would draw "Max Rate" label near the peak
        }

        // Equivalence point annotation
        if (Curve.EquivalencePointTime > TimeWindowMin && Curve.EquivalencePointTime < TimeWindowMax)
        {
            // Would draw "Equivalence" label
        }
    }
}

void SKineticsGraphSlate::DrawAxisLabels(const FGeometry& Geometry, FSlateWindowElementList& OutDrawElements, int32 LayerId) const
{
    FVector2D Size = Geometry.GetLocalSize();
    float GraphLeft = 60.0f;
    float GraphRight = Size.X - 20.0f;
    float GraphTop = 20.0f;
    float GraphBottom = Size.Y - 40.0f;

    // Y-axis label (Concentration)
    // X-axis label (Time)
    // Would use FSlateDrawElement::MakeText in real implementation
}

void SKineticsGraphSlate::CalculatePeakData()
{
    if (!OwnerWidget.IsValid())
    {
        return;
    }

    for (FCurveRenderData& Curve : Curves)
    {
        for (const FKineticsSpeciesData& Species : OwnerWidget->SpeciesData)
        {
            if (Species.SpeciesName == Curve.SpeciesName)
            {
                // Find peak rate (maximum derivative dC/dt)
                float MaxRate = 0.0f;
                float PeakTime = 0.0f;

                for (int32 i = 1; i < Species.History.Num(); ++i)
                {
                    float dt = Species.History[i].Time - Species.History[i - 1].Time;
                    float dC = Species.History[i].Concentration - Species.History[i - 1].Concentration;
                    if (dt > 0)
                    {
                        float Rate = dC / dt;
                        if (Rate > MaxRate)
                        {
                            MaxRate = Rate;
                            PeakTime = Species.History[i].Time;
                        }
                    }
                }

                Curve.PeakRateTime = PeakTime;

                // Find equivalence point (where reactant is consumed / product plateaus)
                // Simplified: point where concentration change becomes minimal
                float MinRate = FLT_MAX;
                float EquivTime = 0.0f;

                for (int32 i = 1; i < Species.History.Num(); ++i)
                {
                    float dt = Species.History[i].Time - Species.History[i - 1].Time;
                    float dC = Species.History[i].Concentration - Species.History[i - 1].Concentration;
                    if (dt > 0)
                    {
                        float Rate = FMath::Abs(dC / dt);
                        if (Rate < MinRate && Species.History[i].Concentration > Species.MaxConcentration * 0.5f)
                        {
                            MinRate = Rate;
                            EquivTime = Species.History[i].Time;
                        }
                    }
                }

                Curve.EquivalencePointTime = EquivTime;
                break;
            }
        }
    }
}