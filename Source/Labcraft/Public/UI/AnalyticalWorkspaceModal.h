// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UI/SpectralCanvasWidget.h"
#include "RPG/LabcraftQuestSubsystem.h"
#include "AnalyticalWorkspaceModal.generated.h"

/**
 * Operating status of the analytical instrument workspace modal.
 */
UENUM(BlueprintType)
enum class EAnalyticalWorkspaceStatus : uint8
{
	Standby,
	SampleLoaded,
	Acquiring,
	AnalysisComplete,
	BelowLOD,
	DetectorSaturated,
	CalibrationExpired
};

/**
 * Active tool mode within the canvas toolbar.
 */
UENUM(BlueprintType)
enum class ESpectralCanvasToolMode : uint8
{
	BoxZoom,
	Pan,
	PeakPick,
	Integrate
};

/**
 * Analytical Workspace Modal housing the three-zone interactive instrumentation suite:
 * Left (Method & Hardware Parameters), Center (Interactive 2D Canvas & Toolbar), Right (Peak Ledger & Compound Codex).
 * Fully integrated with ULabcraftQuestSubsystem for quest journal binding.
 */
UCLASS()
class LABCRAFT_API UAnalyticalWorkspaceModal : public UUserWidget
{
	GENERATED_BODY()

public:
	UAnalyticalWorkspaceModal(const FObjectInitializer& ObjectInitializer);

	virtual void NativeConstruct() override;

	// =========================================================================
	// Setup & Lifecycle
	// =========================================================================

	UFUNCTION(BlueprintCallable, Category = "Workspace|Setup")
	void InitializeWorkspace(const FString& InInstrumentType, const FString& InSampleId, const FString& InSolvent = TEXT("CDCl3 (99.8%)"));

	UFUNCTION(BlueprintCallable, Category = "Workspace|Simulation")
	void LoadAspirinStandardSpectrum(float TargetPurity = 98.4f);

	UFUNCTION(BlueprintCallable, Category = "Workspace|Controls")
	void StartAcquisition();

	UFUNCTION(BlueprintCallable, Category = "Workspace|Controls")
	void AbortAcquisition();

	// =========================================================================
	// Canvas & Toolbar Tool Controls
	// =========================================================================

	UFUNCTION(BlueprintCallable, Category = "Workspace|Tools")
	void SetActiveToolMode(ESpectralCanvasToolMode NewMode);

	UFUNCTION(BlueprintPure, Category = "Workspace|Tools")
	ESpectralCanvasToolMode GetActiveToolMode() const { return ActiveToolMode; }

	UFUNCTION(BlueprintCallable, Category = "Workspace|Navigation")
	void ResetCanvasView();

	// =========================================================================
	// Compound Identification & Quest Journal Binding
	// =========================================================================

	UFUNCTION(BlueprintCallable, Category = "Workspace|Identification")
	bool MatchSampleAgainstLibrary(float& OutPurityScore, float& OutMatchCorrelation, FString& OutCompoundName);

	UFUNCTION(BlueprintCallable, Category = "Workspace|Journal")
	bool LogSpectrumToJournal(ULabcraftQuestSubsystem* QuestSubsystem, const FString& ObjectiveId);

	UFUNCTION(BlueprintPure, Category = "Workspace|Journal")
	FString GenerateSerializedJournalMetadata() const;

	// =========================================================================
	// Input & Accessibility Handling
	// =========================================================================

	UFUNCTION(BlueprintCallable, Category = "Workspace|Input")
	bool HandleShortcutAction(const FString& ActionCommand);

	UFUNCTION(BlueprintCallable, Category = "Workspace|Accessibility")
	void ToggleAccessibilityView();

	// =========================================================================
	// State & Property Getters
	// =========================================================================

	UFUNCTION(BlueprintPure, Category = "Workspace|State")
	EAnalyticalWorkspaceStatus GetWorkspaceStatus() const { return WorkspaceStatus; }

	UFUNCTION(BlueprintPure, Category = "Workspace|State")
	const FString& GetSampleId() const { return SampleId; }

	UFUNCTION(BlueprintPure, Category = "Workspace|State")
	const FString& GetSolvent() const { return Solvent; }

	UFUNCTION(BlueprintPure, Category = "Workspace|State")
	int32 GetScanCount() const { return ScanCount; }

	UFUNCTION(BlueprintPure, Category = "Workspace|State")
	float GetSignalToNoiseRatio() const { return SignalToNoiseRatio; }

	UFUNCTION(BlueprintPure, Category = "Workspace|State")
	float GetCalculatedPurity() const { return CalculatedPurity; }

	UFUNCTION(BlueprintPure, Category = "Workspace|State")
	float GetLibraryMatchCorrelation() const { return LibraryMatchCorrelation; }

	UFUNCTION(BlueprintPure, Category = "Workspace|State")
	const FString& GetIdentifiedCompound() const { return IdentifiedCompound; }

	UFUNCTION(BlueprintPure, Category = "Workspace|State")
	ULabcraftSpectralCanvasWidget* GetSpectralCanvas() const { return SpectralCanvas; }

	UFUNCTION(BlueprintPure, Category = "Workspace|State")
	const TArray<FSpectralPeakData>& GetLedgerPeaks() const { return LedgerPeaks; }

	UFUNCTION(BlueprintPure, Category = "Workspace|State")
	bool IsTabularViewActive() const { return bIsTabularViewActive; }

protected:
	UPROPERTY(BlueprintReadOnly, Category = "Workspace|State")
	EAnalyticalWorkspaceStatus WorkspaceStatus;

	UPROPERTY(BlueprintReadOnly, Category = "Workspace|State")
	ESpectralCanvasToolMode ActiveToolMode;

	UPROPERTY(BlueprintReadOnly, Category = "Workspace|Parameters")
	FString InstrumentType;

	UPROPERTY(BlueprintReadOnly, Category = "Workspace|Parameters")
	FString SampleId;

	UPROPERTY(BlueprintReadOnly, Category = "Workspace|Parameters")
	FString Solvent;

	UPROPERTY(BlueprintReadOnly, Category = "Workspace|Parameters")
	int32 ScanCount;

	UPROPERTY(BlueprintReadOnly, Category = "Workspace|Telemetry")
	float SignalToNoiseRatio;

	UPROPERTY(BlueprintReadOnly, Category = "Workspace|Telemetry")
	float CalculatedPurity;

	UPROPERTY(BlueprintReadOnly, Category = "Workspace|Telemetry")
	float LibraryMatchCorrelation;

	UPROPERTY(BlueprintReadOnly, Category = "Workspace|Telemetry")
	FString IdentifiedCompound;

	UPROPERTY(BlueprintReadOnly, Category = "Workspace|State")
	bool bIsTabularViewActive;

	UPROPERTY(BlueprintReadOnly, Category = "Workspace|Widgets")
	TObjectPtr<ULabcraftSpectralCanvasWidget> SpectralCanvas;

	UPROPERTY(BlueprintReadOnly, Category = "Workspace|Ledger")
	TArray<FSpectralPeakData> LedgerPeaks;
};
