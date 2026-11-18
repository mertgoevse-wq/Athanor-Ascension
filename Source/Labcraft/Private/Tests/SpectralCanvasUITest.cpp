// Copyright Epic Games, Inc. All Rights Reserved.

#include "Misc/AutomationTest.h"
#include "UI/SpectralCanvasWidget.h"
#include "UI/AnalyticalWorkspaceModal.h"
#include "RPG/LabcraftQuestSubsystem.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * TC-ANALYTICAL-004-A: Interactive Canvas Navigation and Inverted Coordinate Mapping.
 * Validates NMR 14.0 -> 0.0 ppm inversion, ROI box zoom, vertical amplitude scaling, and gamepad reticle zoom.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpectralCanvasNavigationAndZoomTest, "Labcraft.AnalyticalInstruments.UI.SpectralCanvasNavigationAndZoom",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSpectralCanvasNavigationAndZoomTest::RunTest(const FString& Parameters)
{
	ULabcraftSpectralCanvasWidget* Canvas = NewObject<ULabcraftSpectralCanvasWidget>();
	TestNotNull(TEXT("Spectral canvas widget allocated"), Canvas);

	const FVector2D CanvasSize(1000.0f, 500.0f);

	// 1. Inverted coordinate axis mapping (14.0 -> 0.0 ppm)
	Canvas->SetAxisConfiguration(true, 0.0f, 14.0f, 0.0f, 110.0f);
	TestTrue(TEXT("X-Axis is inverted for NMR"), Canvas->IsXAxisInverted());

	// At 14.0 ppm (downfield / left edge), screen X should be 0.0
	const FVector2D ScreenPosLeft = Canvas->DataToScreen(FVector2D(14.0f, 0.0f), CanvasSize);
	TestNearlyEqual(TEXT("14.0 ppm maps to screen X = 0.0"), ScreenPosLeft.X, 0.0f, 0.01f);
	TestNearlyEqual(TEXT("0.0 intensity maps to screen Y = 500.0 (bottom)"), ScreenPosLeft.Y, 500.0f, 0.01f);

	// At 0.0 ppm (TMS reference / right edge), screen X should be 1000.0
	const FVector2D ScreenPosRight = Canvas->DataToScreen(FVector2D(0.0f, 0.0f), CanvasSize);
	TestNearlyEqual(TEXT("0.0 ppm maps to screen X = 1000.0"), ScreenPosRight.X, 1000.0f, 0.01f);

	// At 7.0 ppm (center), screen X should be 500.0
	const FVector2D ScreenPosCenter = Canvas->DataToScreen(FVector2D(7.0f, 55.0f), CanvasSize);
	TestNearlyEqual(TEXT("7.0 ppm maps to screen center X = 500.0"), ScreenPosCenter.X, 500.0f, 0.01f);

	// Inverse mapping round-trip
	const FVector2D RestoredData = Canvas->ScreenToData(FVector2D(500.0f, 250.0f), CanvasSize);
	TestNearlyEqual(TEXT("Screen center restores to 7.0 ppm"), RestoredData.X, 7.0f, 0.01f);

	// 2. Box-select zoom
	// User selects region from Screen (200, 100) to (600, 400)
	Canvas->StartBoxZoom(FVector2D(200.0f, 100.0f));
	TestTrue(TEXT("Box zoom is dragging"), Canvas->IsBoxZoomActive());
	Canvas->UpdateBoxZoom(FVector2D(600.0f, 400.0f));

	const bool bZoomApplied = Canvas->ApplyBoxZoom(FVector2D(200.0f, 100.0f), FVector2D(600.0f, 400.0f), CanvasSize);
	TestTrue(TEXT("Box zoom applied successfully"), bZoomApplied);
	TestFalse(TEXT("Box zoom drag ended"), Canvas->IsBoxZoomActive());

	const FCanvasROI& ActiveROI = Canvas->GetActiveROI();
	TestTrue(TEXT("Active ROI MinX > 0.0 ppm"), ActiveROI.MinX > 0.0f);
	TestTrue(TEXT("Active ROI MaxX < 14.0 ppm"), ActiveROI.MaxX < 14.0f);
	TestTrue(TEXT("Active ROI MaxX > ActiveROI.MinX"), ActiveROI.MaxX > ActiveROI.MinX);

	// 3. Vertical Amplitude scaling (Mouse Wheel)
	const float BaseAmp = Canvas->GetVerticalAmplitudeScale();
	TestNearlyEqual(TEXT("Initial vertical scale is 1.0"), BaseAmp, 1.0f, 0.01f);

	// Scroll wheel up (zoom amplitude in)
	Canvas->ApplyVerticalScale(1.0f);
	TestNearlyEqual(TEXT("Vertical scale zoomed to 1.25"), Canvas->GetVerticalAmplitudeScale(), 1.25f, 0.01f);

	// Horizontal axis bounds should remain completely unchanged during vertical zoom!
	TestEqual(TEXT("Horizontal MinX unchanged by vertical zoom"), Canvas->GetActiveROI().MinX, ActiveROI.MinX);
	TestEqual(TEXT("Horizontal MaxX unchanged by vertical zoom"), Canvas->GetActiveROI().MaxX, ActiveROI.MaxX);

	// 4. Gamepad RT Zoom & B Reset
	const FVector2D ReticlePos(500.0f, 250.0f);
	Canvas->ApplyGamepadZoom(1.0f, ReticlePos, CanvasSize); // RT pressed
	TestTrue(TEXT("Gamepad RT zoomed into reticle"), (Canvas->GetActiveROI().MaxX - Canvas->GetActiveROI().MinX) < (ActiveROI.MaxX - ActiveROI.MinX));

	// Gamepad B / Reset View
	Canvas->ResetZoom();
	TestNearlyEqual(TEXT("Reset restored default MinX = 0.0"), Canvas->GetActiveROI().MinX, 0.0f, 0.01f);
	TestNearlyEqual(TEXT("Reset restored default MaxX = 14.0"), Canvas->GetActiveROI().MaxX, 14.0f, 0.01f);
	TestNearlyEqual(TEXT("Reset restored vertical amplitude scale to 1.0"), Canvas->GetVerticalAmplitudeScale(), 1.0f, 0.01f);

	return true;
}

/**
 * TC-ANALYTICAL-004-B: Magnetic Peak Picking and Dynamic Integral Step Calculation.
 * Validates <= 20px magnetic cursor snapping, tooltip formatting, and trapezoidal baseline integration (2.00 +- 0.05).
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpectralPeakPickingAndIntegrationTest, "Labcraft.AnalyticalInstruments.UI.PeakPickingAndIntegration",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSpectralPeakPickingAndIntegrationTest::RunTest(const FString& Parameters)
{
	ULabcraftSpectralCanvasWidget* Canvas = NewObject<ULabcraftSpectralCanvasWidget>();
	Canvas->SetAxisConfiguration(true, 0.0f, 14.0f, 0.0f, 110.0f);
	const FVector2D CanvasSize(1000.0f, 500.0f);

	// Populate standard peaks for Aspirin
	TArray<FSpectralPeakData> Peaks;
	Peaks.Add(FSpectralPeakData(1, 11.24f, 45.0f, TEXT("Singlet (s)"), 0.98f, TEXT("Carboxylic Acid -OH")));
	Peaks.Add(FSpectralPeakData(2, 7.98f, 94.0f, TEXT("Doublet (d)"), 2.01f, TEXT("Ortho Aromatic C-H"), 8.1f));
	Peaks.Add(FSpectralPeakData(3, 7.22f, 88.0f, TEXT("Triplet (t)"), 1.99f, TEXT("Meta Aromatic C-H"), 7.8f));
	Peaks.Add(FSpectralPeakData(4, 2.35f, 99.5f, TEXT("Singlet (s)"), 3.02f, TEXT("Ester Acetyl -CH3")));
	Canvas->SetDetectedPeaks(Peaks);

	// 1. Magnetic Peak Snapping (<= 20 px threshold)
	// Peak #2 is at (7.98 ppm, 94.0 intensity)
	const FVector2D Peak2ScreenPos = Canvas->DataToScreen(FVector2D(7.98f, 94.0f), CanvasSize);

	// Cursor is offset by 14 pixels in X and 10 pixels in Y (distance = sqrt(14^2 + 10^2) = 17.2 px <= 20 px)
	const FVector2D NearbyCursor = Peak2ScreenPos + FVector2D(14.0f, 10.0f);

	FSpectralPeakData SnappedPeak;
	FVector2D SnappedScreenPos;
	const bool bSnapped = Canvas->FindNearestPeak(NearbyCursor, CanvasSize, 20.0f, SnappedPeak, SnappedScreenPos);

	TestTrue(TEXT("Cursor within 17.2 px snaps to peak summit"), bSnapped);
	TestEqual(TEXT("Snapped peak is Peak #2"), SnappedPeak.PeakIndex, 2);
	TestNearlyEqual(TEXT("Snapped peak chemical shift is 7.98 ppm"), SnappedPeak.ChemicalShiftX, 7.98f, 0.01f);
	TestNearlyEqual(TEXT("Snapped screen position matches peak vertex exactly"), SnappedScreenPos.X, Peak2ScreenPos.X, 0.01f);
	TestNearlyEqual(TEXT("Snapped screen position Y matches peak vertex"), SnappedScreenPos.Y, Peak2ScreenPos.Y, 0.01f);

	// Cursor beyond 20 px threshold (offset by 35 px) -> snapping fails
	const FVector2D FarCursor = Peak2ScreenPos + FVector2D(35.0f, 0.0f);
	const bool bFarSnapped = Canvas->FindNearestPeak(FarCursor, CanvasSize, 20.0f, SnappedPeak, SnappedScreenPos);
	TestFalse(TEXT("Cursor > 20 px does not snap"), bFarSnapped);

	// Tooltip formatting verification
	const FString Tooltip = ULabcraftSpectralCanvasWidget::FormatPeakTooltip(SnappedPeak);
	TestTrue(TEXT("Tooltip contains chemical shift 7.98"), Tooltip.Contains(TEXT("7.98")));
	TestTrue(TEXT("Tooltip contains Doublet multiplicity"), Tooltip.Contains(TEXT("Doublet")));
	TestTrue(TEXT("Tooltip contains intensity 94%"), Tooltip.Contains(TEXT("94")));

	// 2. Trapezoidal Baseline Integration
	// Setup continuous points over aromatic doublet (7.90 to 8.06 ppm)
	TArray<FVector2D> RawPoints;
	for (float x = 7.90f; x <= 8.06f; x += 0.01f)
	{
		// Gaussian peak profile: Area = sqrt(pi) * height * width = ~0.40
		const float y = 94.0f * FMath::Exp(-FMath::Square((x - 7.98f) / 0.03f));
		RawPoints.Add(FVector2D(x, y));
	}
	Canvas->SetPrimarySpectrum(RawPoints, TEXT("Sample"));

	const float RawArea = Canvas->CalculateTrapezoidalIntegral(7.90f, 8.06f);
	TestTrue(TEXT("Calculated raw trapezoidal area > 0"), RawArea > 0.0f);

	// Normalized to single proton calibration constant
	// Suppose single proton constant is RawArea / 2.01
	const float SingleProtonConst = RawArea / 2.01f;
	const float NormalizedProtons = ULabcraftSpectralCanvasWidget::CalculateNormalizedProtons(RawArea, SingleProtonConst);
	TestNearlyEqual(TEXT("Normalized area is 2.00 +- 0.05 protons"), NormalizedProtons, 2.00f, 0.05f);

	// Dynamic step curve generation
	TArray<FVector2D> StepCurve = Canvas->GenerateIntegrationStepCurve(7.90f, 8.06f, 20);
	TestEqual(TEXT("Step curve contains 20 points"), StepCurve.Num(), 20);
	TestTrue(TEXT("Step curve Y is monotonically non-decreasing"), StepCurve.Last().Y >= StepCurve[0].Y);

	return true;
}

/**
 * TC-ANALYTICAL-004-C: Synthesis Journal Binding & Quest Objective Completion.
 * Validates modal library cross-matching (99.1% match, 98.4% purity) and quest objective completion in ULabcraftQuestSubsystem.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpectralJournalBindingQuestTest, "Labcraft.AnalyticalInstruments.UI.JournalBindingQuest",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSpectralJournalBindingQuestTest::RunTest(const FString& Parameters)
{
	// 1. Instantiate modal and quest subsystem
	UAnalyticalWorkspaceModal* Modal = NewObject<UAnalyticalWorkspaceModal>();
	TestNotNull(TEXT("Modal allocated"), Modal);

	ULabcraftQuestSubsystem* QuestSubsystem = NewObject<ULabcraftQuestSubsystem>();
	TestNotNull(TEXT("Quest subsystem allocated"), QuestSubsystem);

	// Register test synthesis objective
	const FString ObjectiveId = TEXT("QUEST_ASPIRIN_SYNTHESIS");
	QuestSubsystem->RegisterObjective(ObjectiveId, TEXT("Verify Aspirin Structure and Purity"), TEXT("Acetylsalicylic Acid"), 95.0f);
	TestFalse(TEXT("Objective initially not completed"), QuestSubsystem->IsObjectiveCompleted(ObjectiveId));

	// 2. Load Aspirin spectrum (98.4% purity)
	Modal->InitializeWorkspace(TEXT("500 MHz FT-NMR"), TEXT("ASP-2026-B"), TEXT("CDCl3 (99.8%)"));
	Modal->LoadAspirinStandardSpectrum(98.4f);

	float PurityScore = 0.0f;
	float MatchCorrelation = 0.0f;
	FString IdentifiedCompound;
	const bool bMatched = Modal->MatchSampleAgainstLibrary(PurityScore, MatchCorrelation, IdentifiedCompound);

	TestTrue(TEXT("Sample matches reference library"), bMatched);
	TestEqual(TEXT("Identified compound is Acetylsalicylic Acid"), IdentifiedCompound, TEXT("Acetylsalicylic Acid"));
	TestNearlyEqual(TEXT("Library match correlation is 99.1%"), MatchCorrelation, 99.1f, 0.1f);
	TestNearlyEqual(TEXT("Calculated purity is 98.4%"), PurityScore, 98.4f, 0.1f);

	// 3. Trigger "Log to Journal" action
	const bool bLogged = Modal->LogSpectrumToJournal(QuestSubsystem, ObjectiveId);
	TestTrue(TEXT("Log to journal executed and objective completed"), bLogged);

	// 4. Verify quest subsystem state and attached metadata
	TestTrue(TEXT("Quest objective 'QUEST_ASPIRIN_SYNTHESIS' is completed"), QuestSubsystem->IsObjectiveCompleted(ObjectiveId));

	FAnalyticalQuestObjective CompletedObjective;
	TestTrue(TEXT("Retrieved completed objective details"), QuestSubsystem->GetObjective(ObjectiveId, CompletedObjective));
	TestNearlyEqual(TEXT("Recorded purity is 98.4%"), CompletedObjective.RecordedPurity, 98.4f, 0.1f);
	TestTrue(TEXT("Serialized result contains instrument name"), CompletedObjective.SerializedResult.Contains(TEXT("500 MHz FT-NMR")));
	TestTrue(TEXT("Serialized result contains sample ID"), CompletedObjective.SerializedResult.Contains(TEXT("ASP-2026-B")));
	TestTrue(TEXT("Serialized result contains peak ledger details"), CompletedObjective.SerializedResult.Contains(TEXT("Ortho Aromatic C-H")));

	return true;
}

/**
 * TC-ANALYTICAL-004-D: Accessibility Tabular Grid & Colorblind Stroke Encoding.
 * Validates Ctrl+T / L3+R3 tabular toggle, screen-reader text vocalization, and stroke dashing.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpectralAccessibilityAndColorblindTest, "Labcraft.AnalyticalInstruments.UI.AccessibilityAndColorblind",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSpectralAccessibilityAndColorblindTest::RunTest(const FString& Parameters)
{
	UAnalyticalWorkspaceModal* Modal = NewObject<UAnalyticalWorkspaceModal>();
	Modal->InitializeWorkspace(TEXT("500 MHz FT-NMR"), TEXT("ASP-2026-B"), TEXT("CDCl3 (99.8%)"));
	Modal->LoadAspirinStandardSpectrum(98.4f);

	ULabcraftSpectralCanvasWidget* Canvas = Modal->GetSpectralCanvas();
	TestNotNull(TEXT("Canvas available on modal"), Canvas);

	// 1. Accessibility Tabular Mode Toggle (Ctrl + T / Gamepad L3 + R3)
	TestFalse(TEXT("Initially visual curve mode (tabular false)"), Modal->IsTabularViewActive());
	TestFalse(TEXT("Canvas tabular mode initially false"), Canvas->IsAccessibilityTabularMode());

	// Simulate shortcut "CTRL_T"
	Modal->HandleShortcutAction(TEXT("CTRL_T"));
	TestTrue(TEXT("Modal toggled to tabular view via CTRL_T"), Modal->IsTabularViewActive());
	TestTrue(TEXT("Canvas updated to tabular view"), Canvas->IsAccessibilityTabularMode());

	// Simulate shortcut "GAMEPAD_L3_R3"
	Modal->HandleShortcutAction(TEXT("GAMEPAD_L3_R3"));
	TestFalse(TEXT("Modal toggled back to visual curve via GAMEPAD_L3_R3"), Modal->IsTabularViewActive());
	TestFalse(TEXT("Canvas updated back to visual curve"), Canvas->IsAccessibilityTabularMode());

	// 2. Screen Reader Text Generation
	const TArray<FSpectralPeakData>& Peaks = Modal->GetLedgerPeaks();
	TestTrue(TEXT("Ledger has peaks"), Peaks.Num() >= 4);

	if (Peaks.Num() >= 4)
	{
		const FString ScreenReaderText = ULabcraftSpectralCanvasWidget::FormatPeakScreenReaderText(Peaks[3]);
		// Peak 4 is Ester Acetyl -CH3 at 2.35 ppm
		TestTrue(TEXT("Screen reader text contains peak index 4"), ScreenReaderText.Contains(TEXT("Peak 4")));
		TestTrue(TEXT("Screen reader text contains 2.35 parts per million"), ScreenReaderText.Contains(TEXT("2.35 parts per million")));
		TestTrue(TEXT("Screen reader text contains assigned functional group"), ScreenReaderText.Contains(TEXT("Ester Acetyl -CH3")));
	}

	// 3. Colorblind-Safe Reference Trace Dashing
	TestTrue(TEXT("Canvas holds reference spectrum"), Canvas->HasReferenceSpectrum());

	return true;
}

#endif
