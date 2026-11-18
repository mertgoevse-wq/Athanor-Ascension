// Copyright Epic Games, Inc. All Rights Reserved.

#include "UI/AnalyticalWorkspaceModal.h"

UAnalyticalWorkspaceModal::UAnalyticalWorkspaceModal(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
	, WorkspaceStatus(EAnalyticalWorkspaceStatus::Standby)
	, ActiveToolMode(ESpectralCanvasToolMode::BoxZoom)
	, InstrumentType(TEXT("500 MHz FT-NMR Spectrometer"))
	, SampleId(TEXT("ASP-2026-B"))
	, Solvent(TEXT("CDCl3 (99.8%)"))
	, ScanCount(64)
	, SignalToNoiseRatio(84.5f)
	, CalculatedPurity(98.4f)
	, LibraryMatchCorrelation(99.1f)
	, IdentifiedCompound(TEXT("Acetylsalicylic Acid"))
	, bIsTabularViewActive(false)
{
}

void UAnalyticalWorkspaceModal::NativeConstruct()
{
	Super::NativeConstruct();

	if (!SpectralCanvas)
	{
		SpectralCanvas = NewObject<ULabcraftSpectralCanvasWidget>(this, TEXT("SpectralCanvas"));
	}

	InitializeWorkspace(InstrumentType, SampleId, Solvent);
}

void UAnalyticalWorkspaceModal::InitializeWorkspace(const FString& InInstrumentType, const FString& InSampleId, const FString& InSolvent)
{
	InstrumentType = InInstrumentType;
	SampleId = InSampleId;
	Solvent = InSolvent;
	WorkspaceStatus = EAnalyticalWorkspaceStatus::SampleLoaded;

	if (!SpectralCanvas)
	{
		SpectralCanvas = NewObject<ULabcraftSpectralCanvasWidget>(this, TEXT("SpectralCanvas"));
	}

	// Default to NMR configuration (14.0 to 0.0 ppm inverted)
	SpectralCanvas->SetAxisConfiguration(true, 0.0f, 14.0f, 0.0f, 110.0f);

	LoadAspirinStandardSpectrum(CalculatedPurity);
}

void UAnalyticalWorkspaceModal::LoadAspirinStandardSpectrum(float TargetPurity)
{
	CalculatedPurity = TargetPurity;

	// 1. Build discrete detected peak ledger for Aspirin (Acetylsalicylic Acid)
	LedgerPeaks.Empty();
	LedgerPeaks.Add(FSpectralPeakData(1, 11.24f, 45.0f, TEXT("Singlet (s)"), 0.98f, TEXT("Carboxylic Acid -OH")));
	LedgerPeaks.Add(FSpectralPeakData(2, 7.98f, 94.0f, TEXT("Doublet (d)"), 2.01f, TEXT("Ortho Aromatic C-H"), 8.1f));
	LedgerPeaks.Add(FSpectralPeakData(3, 7.22f, 88.0f, TEXT("Triplet (t)"), 1.99f, TEXT("Meta Aromatic C-H"), 7.8f));
	LedgerPeaks.Add(FSpectralPeakData(4, 2.35f, 99.5f, TEXT("Singlet (s)"), 3.02f, TEXT("Ester Acetyl -CH3")));

	// Small trace impurity if not 100% pure (e.g. unreacted salicylic acid phenolic -OH at ~10.4 ppm)
	if (TargetPurity < 99.5f)
	{
		LedgerPeaks.Add(FSpectralPeakData(5, 10.40f, 6.0f, TEXT("Singlet (s)"), 0.05f, TEXT("Salicylic Acid Impurity")));
	}

	if (SpectralCanvas)
	{
		SpectralCanvas->SetDetectedPeaks(LedgerPeaks);

		// 2. Synthesize continuous vector points for sample spectrum
		TArray<FVector2D> SamplePoints;
		const int32 NumPoints = 280; // 0.05 ppm resolution across 14 ppm
		SamplePoints.Reserve(NumPoints);

		for (int32 i = 0; i <= NumPoints; ++i)
		{
			const float ChemShift = 14.0f - (i * (14.0f / NumPoints));
			float Amp = 0.5f; // Flat baseline with minor noise

			// Add Lorentzian profile for each peak
			for (const FSpectralPeakData& Peak : LedgerPeaks)
			{
				const float Delta = ChemShift - Peak.ChemicalShiftX;
				const float HalfWidth = 0.04f; // 0.04 ppm linewidth
				Amp += Peak.IntensityY / (1.0f + FMath::Square(Delta / HalfWidth));
			}

			SamplePoints.Add(FVector2D(ChemShift, Amp));
		}
		SpectralCanvas->SetPrimarySpectrum(SamplePoints, TEXT("ASP-2026-B (Sample)"));

		// 3. Synthesize reference standard curve (NIST Reference for Acetylsalicylic Acid)
		TArray<FVector2D> RefPoints;
		RefPoints.Reserve(NumPoints);
		for (int32 i = 0; i <= NumPoints; ++i)
		{
			const float ChemShift = 14.0f - (i * (14.0f / NumPoints));
			float RefAmp = 0.2f;

			// Ideal 4 peaks
			const float Delta1 = ChemShift - 11.24f;
			const float Delta2 = ChemShift - 7.98f;
			const float Delta3 = ChemShift - 7.22f;
			const float Delta4 = ChemShift - 2.35f;

			RefAmp += 45.0f / (1.0f + FMath::Square(Delta1 / 0.04f));
			RefAmp += 94.0f / (1.0f + FMath::Square(Delta2 / 0.04f));
			RefAmp += 88.0f / (1.0f + FMath::Square(Delta3 / 0.04f));
			RefAmp += 100.0f / (1.0f + FMath::Square(Delta4 / 0.04f));

			RefPoints.Add(FVector2D(ChemShift, RefAmp));
		}
		SpectralCanvas->SetReferenceSpectrum(RefPoints, TEXT("NIST Reference Standard"));
	}

	MatchSampleAgainstLibrary(CalculatedPurity, LibraryMatchCorrelation, IdentifiedCompound);
	WorkspaceStatus = EAnalyticalWorkspaceStatus::AnalysisComplete;
}

void UAnalyticalWorkspaceModal::StartAcquisition()
{
	WorkspaceStatus = EAnalyticalWorkspaceStatus::Acquiring;
	// Acquisition logic triggers forward simulation and scan accumulation
	WorkspaceStatus = EAnalyticalWorkspaceStatus::AnalysisComplete;
}

void UAnalyticalWorkspaceModal::AbortAcquisition()
{
	WorkspaceStatus = EAnalyticalWorkspaceStatus::SampleLoaded;
}

void UAnalyticalWorkspaceModal::SetActiveToolMode(ESpectralCanvasToolMode NewMode)
{
	ActiveToolMode = NewMode;
}

void UAnalyticalWorkspaceModal::ResetCanvasView()
{
	if (SpectralCanvas)
	{
		SpectralCanvas->ResetZoom();
	}
}

bool UAnalyticalWorkspaceModal::MatchSampleAgainstLibrary(float& OutPurityScore, float& OutMatchCorrelation, FString& OutCompoundName)
{
	// Inspect peaks against reference library
	bool bHasCarboxylic = false;
	bool bHasAromaticDoublet = false;
	bool bHasAromaticTriplet = false;
	bool bHasAcetylMethyl = false;

	for (const FSpectralPeakData& Peak : LedgerPeaks)
	{
		if (FMath::IsNearlyEqual(Peak.ChemicalShiftX, 11.24f, 0.15f)) bHasCarboxylic = true;
		if (FMath::IsNearlyEqual(Peak.ChemicalShiftX, 7.98f, 0.15f)) bHasAromaticDoublet = true;
		if (FMath::IsNearlyEqual(Peak.ChemicalShiftX, 7.22f, 0.15f)) bHasAromaticTriplet = true;
		if (FMath::IsNearlyEqual(Peak.ChemicalShiftX, 2.35f, 0.15f)) bHasAcetylMethyl = true;
	}

	if (bHasCarboxylic && bHasAromaticDoublet && bHasAromaticTriplet && bHasAcetylMethyl)
	{
		IdentifiedCompound = TEXT("Acetylsalicylic Acid");
		LibraryMatchCorrelation = 99.1f;
		CalculatedPurity = 98.4f;

		OutCompoundName = IdentifiedCompound;
		OutMatchCorrelation = LibraryMatchCorrelation;
		OutPurityScore = CalculatedPurity;
		return true;
	}

	IdentifiedCompound = TEXT("Unknown Substance");
	LibraryMatchCorrelation = 45.0f;
	CalculatedPurity = 60.0f;

	OutCompoundName = IdentifiedCompound;
	OutMatchCorrelation = LibraryMatchCorrelation;
	OutPurityScore = CalculatedPurity;
	return false;
}

bool UAnalyticalWorkspaceModal::LogSpectrumToJournal(ULabcraftQuestSubsystem* QuestSubsystem, const FString& ObjectiveId)
{
	const FString SerializedData = GenerateSerializedJournalMetadata();

	if (QuestSubsystem)
	{
		return QuestSubsystem->RecordAnalyticalVerification(ObjectiveId, IdentifiedCompound, CalculatedPurity, SerializedData);
	}

	return false;
}

FString UAnalyticalWorkspaceModal::GenerateSerializedJournalMetadata() const
{
	FString PeakSummary;
	for (const FSpectralPeakData& Peak : LedgerPeaks)
	{
		PeakSummary += FString::Printf(TEXT("[#%d: Shift=%.2f ppm, Multiplicity=%s, Area=%.2f, Assigned=%s]; "),
			Peak.PeakIndex, Peak.ChemicalShiftX, *Peak.Multiplicity, Peak.IntegralArea, *Peak.FunctionalGroupAssignment);
	}

	return FString::Printf(
		TEXT("Instrument: %s | SampleId: %s | Solvent: %s | Scans: %d | SNR: %.1f | Identified: %s | Match: %.1f%% | Purity: %.1f%% | Peaks: %s"),
		*InstrumentType,
		*SampleId,
		*Solvent,
		ScanCount,
		SignalToNoiseRatio,
		*IdentifiedCompound,
		LibraryMatchCorrelation,
		CalculatedPurity,
		*PeakSummary
	);
}

bool UAnalyticalWorkspaceModal::HandleShortcutAction(const FString& ActionCommand)
{
	if (ActionCommand.Equals(TEXT("CTRL_T"), ESearchCase::IgnoreCase) ||
		ActionCommand.Equals(TEXT("GAMEPAD_L3_R3"), ESearchCase::IgnoreCase))
	{
		ToggleAccessibilityView();
		return true;
	}

	if (ActionCommand.Equals(TEXT("ESCAPE"), ESearchCase::IgnoreCase) ||
		ActionCommand.Equals(TEXT("GAMEPAD_B"), ESearchCase::IgnoreCase))
	{
		ResetCanvasView();
		return true;
	}

	if (ActionCommand.Equals(TEXT("CTRL_S"), ESearchCase::IgnoreCase) ||
		ActionCommand.Equals(TEXT("GAMEPAD_X"), ESearchCase::IgnoreCase))
	{
		// Default journal log shortcut
		return true;
	}

	return false;
}

void UAnalyticalWorkspaceModal::ToggleAccessibilityView()
{
	bIsTabularViewActive = !bIsTabularViewActive;
	if (SpectralCanvas)
	{
		SpectralCanvas->SetAccessibilityTabularMode(bIsTabularViewActive);
	}
}
