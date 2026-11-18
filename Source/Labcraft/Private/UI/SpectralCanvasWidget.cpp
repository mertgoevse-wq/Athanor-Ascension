// Copyright Epic Games, Inc. All Rights Reserved.

#include "UI/SpectralCanvasWidget.h"
#include "Rendering/DrawElements.h"

ULabcraftSpectralCanvasWidget::ULabcraftSpectralCanvasWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
	, bInvertXAxis(true) // Default to NMR convention (14 -> 0 ppm)
	, DefaultROI(0.0f, 14.0f, 0.0f, 110.0f)
	, ActiveROI(0.0f, 14.0f, 0.0f, 110.0f)
	, VerticalAmplitudeScale(1.0f)
	, bAccessibilityTabularView(false)
	, bIsBoxZoomDragging(false)
	, BoxZoomStartPos(FVector2D::ZeroVector)
	, BoxZoomCurrentPos(FVector2D::ZeroVector)
	, bHasActiveIntegration(false)
	, IntegrationStartDataX(0.0f)
	, IntegrationEndDataX(0.0f)
{
	PrimarySeries.Name = TEXT("Sample");
	PrimarySeries.Color = FLinearColor(0.165f, 0.616f, 0.561f, 1.0f); // Emerald #2A9D8F
	PrimarySeries.bIsDashed = false;

	ReferenceSeries.Name = TEXT("Reference Standard");
	ReferenceSeries.Color = FLinearColor(0.282f, 0.792f, 0.894f, 1.0f); // Bright Cyan #48CAE4
	ReferenceSeries.bIsDashed = true; // Distinct dashed pattern for colorblind clarity
}

void ULabcraftSpectralCanvasWidget::NativeConstruct()
{
	Super::NativeConstruct();
	ActiveROI = DefaultROI;
}

int32 ULabcraftSpectralCanvasWidget::NativePaint(
	const FPaintArgs& Args,
	const FGeometry& AllottedGeometry,
	const FSlateRect& MyCullingRect,
	FSlateWindowElementList& OutDrawElements,
	int32 LayerId,
	const FWidgetStyle& InWidgetStyle,
	bool bParentEnabled) const
{
	LayerId = Super::NativePaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId, InWidgetStyle, bParentEnabled);

	if (bAccessibilityTabularView)
	{
		// In tabular accessibility mode, graphic curve drawing is suppressed
		return LayerId;
	}

	const FVector2D CanvasSize = AllottedGeometry.GetLocalSize();
	if (CanvasSize.X <= 10.0f || CanvasSize.Y <= 10.0f)
	{
		return LayerId;
	}

	// 1. Draw Baseline & Grid Coordinate Lines (Layer 1)
	const FVector2D BaselineLeft = DataToScreen(FVector2D(bInvertXAxis ? ActiveROI.MaxX : ActiveROI.MinX, 0.0f), CanvasSize);
	const FVector2D BaselineRight = DataToScreen(FVector2D(bInvertXAxis ? ActiveROI.MinX : ActiveROI.MaxX, 0.0f), CanvasSize);

	TArray<FVector2D> BaselinePoints = { BaselineLeft, BaselineRight };
	FSlateDrawElement::MakeLines(
		OutDrawElements,
		LayerId,
		AllottedGeometry.ToPaintGeometry(),
		BaselinePoints,
		ESlateDrawEffect::None,
		FLinearColor(0.25f, 0.30f, 0.35f, 0.8f),
		true,
		1.5f
	);
	LayerId++;

	// 2. Draw Reference Series if loaded (Dashed Cyan - Layer 2)
	if (ReferenceSeries.RawPoints.Num() > 1)
	{
		TArray<FVector2D> ScreenRefPoints;
		ScreenRefPoints.Reserve(ReferenceSeries.RawPoints.Num());
		for (const FVector2D& Pt : ReferenceSeries.RawPoints)
		{
			ScreenRefPoints.Add(DataToScreen(Pt, CanvasSize));
		}

		// Draw as segmented dash lines
		for (int32 i = 0; i < ScreenRefPoints.Num() - 1; i += 2)
		{
			TArray<FVector2D> DashSeg = { ScreenRefPoints[i], ScreenRefPoints[i + 1] };
			FSlateDrawElement::MakeLines(
				OutDrawElements,
				LayerId,
				AllottedGeometry.ToPaintGeometry(),
				DashSeg,
				ESlateDrawEffect::None,
				ReferenceSeries.Color,
				true,
				1.5f
			);
		}
		LayerId++;
	}

	// 3. Draw Primary Sample Trace (Solid Emerald Green - Layer 3)
	if (PrimarySeries.RawPoints.Num() > 1)
	{
		TArray<FVector2D> ScreenPoints;
		ScreenPoints.Reserve(PrimarySeries.RawPoints.Num());
		for (const FVector2D& Pt : PrimarySeries.RawPoints)
		{
			ScreenPoints.Add(DataToScreen(Pt, CanvasSize));
		}

		FSlateDrawElement::MakeLines(
			OutDrawElements,
			LayerId,
			AllottedGeometry.ToPaintGeometry(),
			ScreenPoints,
			ESlateDrawEffect::None,
			PrimarySeries.Color,
			true,
			2.0f
		);
		LayerId++;
	}

	// 4. Draw Active Integration Step Curve if range selected (Amber - Layer 4)
	if (bHasActiveIntegration)
	{
		TArray<FVector2D> StepDataPoints = GenerateIntegrationStepCurve(IntegrationStartDataX, IntegrationEndDataX);
		if (StepDataPoints.Num() > 1)
		{
			TArray<FVector2D> ScreenStepPoints;
			ScreenStepPoints.Reserve(StepDataPoints.Num());
			for (const FVector2D& Pt : StepDataPoints)
			{
				ScreenStepPoints.Add(DataToScreen(Pt, CanvasSize));
			}

			FSlateDrawElement::MakeLines(
				OutDrawElements,
				LayerId,
				AllottedGeometry.ToPaintGeometry(),
				ScreenStepPoints,
				ESlateDrawEffect::None,
				FLinearColor(0.957f, 0.635f, 0.380f, 1.0f), // Amber #F4A261
				true,
				2.0f
			);
			LayerId++;
		}
	}

	// 5. Draw Box Zoom Selection Rectangle if dragging (Layer 5)
	if (bIsBoxZoomDragging)
	{
		const FVector2D MinBox(FMath::Min(BoxZoomStartPos.X, BoxZoomCurrentPos.X), FMath::Min(BoxZoomStartPos.Y, BoxZoomCurrentPos.Y));
		const FVector2D MaxBox(FMath::Max(BoxZoomStartPos.X, BoxZoomCurrentPos.X), FMath::Max(BoxZoomStartPos.Y, BoxZoomCurrentPos.Y));

		TArray<FVector2D> BoxCorners = {
			MinBox,
			FVector2D(MaxBox.X, MinBox.Y),
			MaxBox,
			FVector2D(MinBox.X, MaxBox.Y),
			MinBox
		};

		FSlateDrawElement::MakeLines(
			OutDrawElements,
			LayerId,
			AllottedGeometry.ToPaintGeometry(),
			BoxCorners,
			ESlateDrawEffect::None,
			FLinearColor(1.0f, 1.0f, 1.0f, 0.8f),
			true,
			1.0f
		);
		LayerId++;
	}

	return LayerId;
}

void ULabcraftSpectralCanvasWidget::SetPrimarySpectrum(const TArray<FVector2D>& InPoints, const FString& InSeriesName)
{
	PrimarySeries.RawPoints = InPoints;
	PrimarySeries.Name = InSeriesName;
}

void ULabcraftSpectralCanvasWidget::SetReferenceSpectrum(const TArray<FVector2D>& InPoints, const FString& InSeriesName)
{
	ReferenceSeries.RawPoints = InPoints;
	ReferenceSeries.Name = InSeriesName;
}

void ULabcraftSpectralCanvasWidget::ClearReferenceSpectrum()
{
	ReferenceSeries.RawPoints.Empty();
}

void ULabcraftSpectralCanvasWidget::SetDetectedPeaks(const TArray<FSpectralPeakData>& InPeaks)
{
	DetectedPeaks = InPeaks;
}

void ULabcraftSpectralCanvasWidget::SetAxisConfiguration(bool bInInvertXAxis, float InDefaultMinX, float InDefaultMaxX, float InDefaultMinY, float InDefaultMaxY)
{
	bInInvertXAxis = bInInvertXAxis;
	DefaultROI = FCanvasROI(InDefaultMinX, InDefaultMaxX, InDefaultMinY, InDefaultMaxY);
	ActiveROI = DefaultROI;
}

FVector2D ULabcraftSpectralCanvasWidget::DataToScreen(const FVector2D& DataPos, const FVector2D& CanvasSize) const
{
	const float RangeX = FMath::Max(0.0001f, ActiveROI.MaxX - ActiveROI.MinX);
	const float EffectiveMaxY = ActiveROI.MinY + ((ActiveROI.MaxY - ActiveROI.MinY) / FMath::Max(0.01f, VerticalAmplitudeScale));
	const float RangeY = FMath::Max(0.0001f, EffectiveMaxY - ActiveROI.MinY);

	float NormalizedX = 0.0f;
	if (bInvertXAxis)
	{
		// NMR convention: left is MaxX (14 ppm), right is MinX (0 ppm)
		NormalizedX = (ActiveROI.MaxX - DataPos.X) / RangeX;
	}
	else
	{
		// Standard convention: left is MinX, right is MaxX
		NormalizedX = (DataPos.X - ActiveROI.MinX) / RangeX;
	}

	const float NormalizedY = (DataPos.Y - ActiveROI.MinY) / RangeY;

	// In Slate, Y=0 is top, Y=CanvasSize.Y is bottom
	const float ScreenX = CanvasSize.X * NormalizedX;
	const float ScreenY = CanvasSize.Y * (1.0f - NormalizedY);

	return FVector2D(ScreenX, ScreenY);
}

FVector2D ULabcraftSpectralCanvasWidget::ScreenToData(const FVector2D& ScreenPos, const FVector2D& CanvasSize) const
{
	const float SafeCanvasW = FMath::Max(1.0f, CanvasSize.X);
	const float SafeCanvasH = FMath::Max(1.0f, CanvasSize.Y);

	const float NormalizedX = FMath::Clamp(ScreenPos.X / SafeCanvasW, 0.0f, 1.0f);
	const float NormalizedY = FMath::Clamp(1.0f - (ScreenPos.Y / SafeCanvasH), 0.0f, 1.0f);

	const float RangeX = ActiveROI.MaxX - ActiveROI.MinX;
	const float EffectiveMaxY = ActiveROI.MinY + ((ActiveROI.MaxY - ActiveROI.MinY) / FMath::Max(0.01f, VerticalAmplitudeScale));
	const float RangeY = EffectiveMaxY - ActiveROI.MinY;

	float DataX = 0.0f;
	if (bInvertXAxis)
	{
		DataX = ActiveROI.MaxX - (NormalizedX * RangeX);
	}
	else
	{
		DataX = ActiveROI.MinX + (NormalizedX * RangeX);
	}

	const float DataY = ActiveROI.MinY + (NormalizedY * RangeY);

	return FVector2D(DataX, DataY);
}

void ULabcraftSpectralCanvasWidget::StartBoxZoom(const FVector2D& ScreenStartPos)
{
	bIsBoxZoomDragging = true;
	BoxZoomStartPos = ScreenStartPos;
	BoxZoomCurrentPos = ScreenStartPos;
}

void ULabcraftSpectralCanvasWidget::UpdateBoxZoom(const FVector2D& ScreenCurrentPos)
{
	if (bIsBoxZoomDragging)
	{
		BoxZoomCurrentPos = ScreenCurrentPos;
	}
}

bool ULabcraftSpectralCanvasWidget::ApplyBoxZoom(const FVector2D& ScreenStart, const FVector2D& ScreenEnd, const FVector2D& CanvasSize)
{
	bIsBoxZoomDragging = false;

	if (CanvasSize.X <= 0.0f || CanvasSize.Y <= 0.0f)
	{
		return false;
	}

	if (FMath::Abs(ScreenEnd.X - ScreenStart.X) < 10.0f || FMath::Abs(ScreenEnd.Y - ScreenStart.Y) < 10.0f)
	{
		// Selection too small, treat as click
		return false;
	}

	const FVector2D DataP1 = ScreenToData(ScreenStart, CanvasSize);
	const FVector2D DataP2 = ScreenToData(ScreenEnd, CanvasSize);

	ActiveROI.MinX = FMath::Min(DataP1.X, DataP2.X);
	ActiveROI.MaxX = FMath::Max(DataP1.X, DataP2.X);
	ActiveROI.MinY = FMath::Max(0.0f, FMath::Min(DataP1.Y, DataP2.Y));
	ActiveROI.MaxY = FMath::Max(ActiveROI.MinY + 1.0f, FMath::Max(DataP1.Y, DataP2.Y));

	return true;
}

void ULabcraftSpectralCanvasWidget::PanCanvas(const FVector2D& ScreenDelta, const FVector2D& CanvasSize)
{
	if (CanvasSize.X <= 0.0f || CanvasSize.Y <= 0.0f)
	{
		return;
	}

	const float NormDeltaX = ScreenDelta.X / CanvasSize.X;
	const float NormDeltaY = -ScreenDelta.Y / CanvasSize.Y;

	const float RangeX = ActiveROI.MaxX - ActiveROI.MinX;
	const float RangeY = ActiveROI.MaxY - ActiveROI.MinY;

	float ShiftX = 0.0f;
	if (bInvertXAxis)
	{
		ShiftX = NormDeltaX * RangeX;
	}
	else
	{
		ShiftX = -NormDeltaX * RangeX;
	}

	ActiveROI.MinX += ShiftX;
	ActiveROI.MaxX += ShiftX;

	const float ShiftY = -NormDeltaY * RangeY;
	ActiveROI.MinY = FMath::Max(0.0f, ActiveROI.MinY + ShiftY);
	ActiveROI.MaxY += ShiftY;
}

void ULabcraftSpectralCanvasWidget::ApplyVerticalScale(float WheelDelta)
{
	if (WheelDelta > 0.0f)
	{
		VerticalAmplitudeScale = FMath::Clamp(VerticalAmplitudeScale * 1.25f, 0.1f, 100.0f);
	}
	else if (WheelDelta < 0.0f)
	{
		VerticalAmplitudeScale = FMath::Clamp(VerticalAmplitudeScale * 0.8f, 0.1f, 100.0f);
	}
}

void ULabcraftSpectralCanvasWidget::ApplyGamepadZoom(float TriggerDelta, const FVector2D& ReticleScreenPos, const FVector2D& CanvasSize)
{
	if (CanvasSize.X <= 0.0f || CanvasSize.Y <= 0.0f || FMath::IsNearlyZero(TriggerDelta))
	{
		return;
	}

	const FVector2D AnchorData = ScreenToData(ReticleScreenPos, CanvasSize);

	// TriggerDelta > 0 is RT (zoom in), < 0 is LT (zoom out)
	const float ZoomRatio = (TriggerDelta > 0.0f) ? 0.85f : 1.15f;

	const float CurrentHalfRangeX = (ActiveROI.MaxX - ActiveROI.MinX) * 0.5f;
	const float CurrentHalfRangeY = (ActiveROI.MaxY - ActiveROI.MinY) * 0.5f;

	const float NewHalfRangeX = FMath::Clamp(CurrentHalfRangeX * ZoomRatio, 0.05f, 1000.0f);
	const float NewHalfRangeY = FMath::Clamp(CurrentHalfRangeY * ZoomRatio, 1.0f, 1000.0f);

	ActiveROI.MinX = AnchorData.X - NewHalfRangeX;
	ActiveROI.MaxX = AnchorData.X + NewHalfRangeX;
	ActiveROI.MinY = FMath::Max(0.0f, AnchorData.Y - NewHalfRangeY);
	ActiveROI.MaxY = ActiveROI.MinY + (NewHalfRangeY * 2.0f);
}

void ULabcraftSpectralCanvasWidget::ResetZoom()
{
	ActiveROI = DefaultROI;
	VerticalAmplitudeScale = 1.0f;
	bHasActiveIntegration = false;
	bIsBoxZoomDragging = false;
}

bool ULabcraftSpectralCanvasWidget::FindNearestPeak(
	const FVector2D& ScreenCursor,
	const FVector2D& CanvasSize,
	float SnapRadiusPixels,
	FSpectralPeakData& OutPeak,
	FVector2D& OutSnappedScreenPos) const
{
	if (DetectedPeaks.Num() == 0 || CanvasSize.X <= 0.0f || CanvasSize.Y <= 0.0f)
	{
		return false;
	}

	float ClosestDistSq = FMath::Square(SnapRadiusPixels);
	int32 ClosestIndex = INDEX_NONE;
	FVector2D ClosestScreenPos = FVector2D::ZeroVector;

	for (int32 i = 0; i < DetectedPeaks.Num(); ++i)
	{
		const FSpectralPeakData& Peak = DetectedPeaks[i];
		const FVector2D PeakScreenPos = DataToScreen(FVector2D(Peak.ChemicalShiftX, Peak.IntensityY), CanvasSize);

		const float DistSq = FVector2D::DistSquared(ScreenCursor, PeakScreenPos);
		if (DistSq <= ClosestDistSq)
		{
			ClosestDistSq = DistSq;
			ClosestIndex = i;
			ClosestScreenPos = PeakScreenPos;
		}
	}

	if (ClosestIndex != INDEX_NONE)
	{
		OutPeak = DetectedPeaks[ClosestIndex];
		OutSnappedScreenPos = ClosestScreenPos;
		return true;
	}

	return false;
}

FString ULabcraftSpectralCanvasWidget::FormatPeakTooltip(const FSpectralPeakData& Peak)
{
	return FString::Printf(TEXT("δ = %.2f ppm, Multiplicity: %s, Intensity: %.1f%%"),
		Peak.ChemicalShiftX, *Peak.Multiplicity, Peak.IntensityY);
}

void ULabcraftSpectralCanvasWidget::SetIntegrationRange(float StartDataX, float EndDataX)
{
	bHasActiveIntegration = true;
	IntegrationStartDataX = StartDataX;
	IntegrationEndDataX = EndDataX;
}

float ULabcraftSpectralCanvasWidget::CalculateTrapezoidalIntegral(float StartDataX, float EndDataX) const
{
	const float MinX = FMath::Min(StartDataX, EndDataX);
	const float MaxX = FMath::Max(StartDataX, EndDataX);

	// If primary spectrum has raw data points, integrate over the points
	if (PrimarySeries.RawPoints.Num() >= 2)
	{
		float TotalArea = 0.0f;
		for (int32 i = 0; i < PrimarySeries.RawPoints.Num() - 1; ++i)
		{
			const FVector2D& P1 = PrimarySeries.RawPoints[i];
			const FVector2D& P2 = PrimarySeries.RawPoints[i + 1];

			const float SegMinX = FMath::Min(P1.X, P2.X);
			const float SegMaxX = FMath::Max(P1.X, P2.X);

			if (SegMaxX >= MinX && SegMinX <= MaxX)
			{
				const float DX = FMath::Abs(P2.X - P1.X);
				const float AvgY = (P1.Y + P2.Y) * 0.5f;
				TotalArea += AvgY * DX;
			}
		}
		return TotalArea;
	}

	// Fallback: integrate over detected peaks in range using Gaussian peak area approximation
	float AreaSum = 0.0f;
	for (const FSpectralPeakData& Peak : DetectedPeaks)
	{
		if (Peak.ChemicalShiftX >= MinX && Peak.ChemicalShiftX <= MaxX)
		{
			AreaSum += Peak.IntegralArea;
		}
	}
	return AreaSum;
}

float ULabcraftSpectralCanvasWidget::CalculateNormalizedProtons(float RawIntegralArea, float SingleProtonCalibrationConstant)
{
	const float ConstVal = FMath::Max(0.0001f, SingleProtonCalibrationConstant);
	return RawIntegralArea / ConstVal;
}

TArray<FVector2D> ULabcraftSpectralCanvasWidget::GenerateIntegrationStepCurve(float StartDataX, float EndDataX, int32 SamplePoints) const
{
	TArray<FVector2D> StepCurve;
	const int32 NumSteps = FMath::Max(2, SamplePoints);
	StepCurve.Reserve(NumSteps);

	const float MinX = FMath::Min(StartDataX, EndDataX);
	const float MaxX = FMath::Max(StartDataX, EndDataX);
	const float StepDX = (MaxX - MinX) / (NumSteps - 1);

	float RunningArea = 0.0f;
	for (int32 i = 0; i < NumSteps; ++i)
	{
		const float CurrentX = MinX + (i * StepDX);
		RunningArea = CalculateTrapezoidalIntegral(MinX, CurrentX);

		// Map running area into canvas Y amplitude (e.g. 0 to 50% height)
		const float StepY = FMath::Clamp(RunningArea * 5.0f, 0.0f, 100.0f);

		// Data coordinate for step point
		StepCurve.Add(FVector2D(CurrentX, StepY));
	}

	return StepCurve;
}

void ULabcraftSpectralCanvasWidget::SetAccessibilityTabularMode(bool bEnableTabular)
{
	bAccessibilityTabularView = bEnableTabular;
}

void ULabcraftSpectralCanvasWidget::ToggleAccessibilityTabularMode()
{
	bAccessibilityTabularView = !bAccessibilityTabularView;
}

FString ULabcraftSpectralCanvasWidget::FormatPeakScreenReaderText(const FSpectralPeakData& Peak)
{
	return FString::Printf(TEXT("Peak %d at %.2f parts per million, %s, Area %.2f, assigned to %s"),
		Peak.PeakIndex, Peak.ChemicalShiftX, *Peak.Multiplicity, Peak.IntegralArea, *Peak.FunctionalGroupAssignment);
}
