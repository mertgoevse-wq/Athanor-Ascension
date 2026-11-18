# Story 004: Interactive 2D Spectral Plotting Canvas, Peak Ledger & Synthesis Journal Binding

> **Epic**: Analytical Instruments
> **Status**: Complete
> **Layer**: Presentation / UI
> **Type**: UI
> **Estimate**: M
> **Manifest Version**: 2026-11-18
> **Last Updated**: 2026-11-19

## Context

**GDD**: `design/gdd/analytical-instruments.md`
**Requirement**: `TR-analytical-012`, `TR-analytical-013`
*(Requirement text lives in `docs/architecture/tr-registry.yaml` — read fresh at review time)*

**ADR Governing Implementation**: Control Manifest: Core Rules & IP-05 (ADR-0001, ADR-0003)
**ADR Decision Summary**: Interactive 2D UMG/CommonUI plotting canvas displaying raw Fourier-transformed curves, inverted chemical shift axes ($14 \to 0\,\text{ppm}$), peak picking, baseline integration, compound matching, and synthesis journal binding.
**ADR Version**: 2026-11-18

**Engine**: Unreal 5.4 | **Risk**: LOW
**Engine Notes**: Uses Slate GPU instanced line batching and CommonUI activatable widget stack (`UCommonActivatableWidget`).

**Control Manifest Rules (this layer)**:
- Required: Decouple Slate/UMG presentation from core chemical physics. Interactive spectral canvas must support high-DPI scaling, inverted horizontal axes, and sub-pixel antialiasing.
- Forbidden: Never block the game or render thread during spectral database lookup ($> 250,000$ compounds). Never require mouse-only precision for gamepad interaction (provide magnetic peak snapping).
- Guardrail: Canvas draw call budget $\le 5$ draw calls. Widget activation modal push time $\le 200\,\text{ms}$.

---

## Acceptance Criteria

*From GDD `design/gdd/analytical-instruments.md` & UX Spec `design/ux/analytical-instruments.md`:*

- [x] **Labcraft.AnalyticalInstruments.UI.SpectralCanvas**: Implements `ULabcraftSpectralCanvasWidget` rendering anti-aliased 2D curves with dual-axis coordinates ($\delta$ in ppm, $m/z$, or retention time $t_R$ in seconds) and inverted scale ($14 \to 0\,\text{ppm}$ for NMR).
- [x] **Labcraft.AnalyticalInstruments.UI.ROIBoxZoomAndPan**: Supports box-select zoom, middle-mouse pan, vertical amplitude mouse-wheel scaling, and Gamepad `RT`/`LT` zoom centered on reticle (`IP-05`).
- [x] **Labcraft.AnalyticalInstruments.UI.PeakPickingAndIntegration**: Snaps vertical cursor when hovering within 20 pixels of peak maxima; click-and-drag across baseline calculates integral step curve and displays normalized proton/area count.
- [x] **Labcraft.AnalyticalInstruments.UI.PeakLedger**: Populates `UCommonListView` ledger with peak indices, chemical shift, multiplicity, integral area, and automated functional group assignments.
- [x] **Labcraft.AnalyticalInstruments.UI.LibrarySearchAndJournal**: Queries 250,000+ substance database (`FChemicalDatabase`) to identify compounds ($> 95\%$ match correlation); "Log to Journal" action binds peak list, purity score, and spectral snapshot into quest journal objectives (`ULabcraftQuestSubsystem`).
- [x] **Labcraft.AnalyticalInstruments.UI.AccessibilityAlternative**: Supports `Ctrl+T` or Gamepad `L3+R3` full-screen tabular alternative data grid with text-to-speech screen reader announcements and colorblind-safe stroke dashing.

---

## Implementation Notes

*Derived from Control Manifest, IP-05 & UX Spec §7.1-7.4:*

- Implemented `ULabcraftSpectralCanvasWidget` inheriting from `UUserWidget` with Slate GPU instanced line batching, inverted coordinate mapping ($14.0 \to 0.0\,\text{ppm}$), $\le 20\,\text{px}$ magnetic snapping, and trapezoidal integration.
- Implemented `UAnalyticalWorkspaceModal` housing the three-zone interactive layout: Left Parameter Panel, Center Spectral Canvas Toolbar, and Right Peak Ledger with automated library deconvolution.
- Implemented `ULabcraftQuestSubsystem` (`UGameInstanceSubsystem`) with `RecordAnalyticalVerification` binding, completing quest objectives when purity $\ge 95\%$.
- Created retained visual evidence artifact `production/qa/evidence/001-4_spectral_canvas_workspace.svg` and companion documentation `production/qa/evidence/story-004-spectral-canvas-evidence.md`.
- Implemented automated UI test suite in `Source/Labcraft/Private/Tests/SpectralCanvasUITest.cpp` covering all 4 test cases (`TC-ANALYTICAL-004-A` through `TC-ANALYTICAL-004-D`).

---

## Out of Scope

*Handled by neighbouring stories — do not implement here:*

- [Story 001]: Instrument state machine, drift accumulation, and calibration locking.
- [Story 002]: Forward NMR spin simulation and optical spectroscopy formulas.
- [Story 003]: Mass spec fragmentation trees and UHPLC chromatographic elution models.

---

## Files

*The code and test files this story creates or changes. `/create-stories` lists the planned ones; `/dev-story` replaces the list with the files it changed; `/story-done` checks scope against it.*

- `Source/Labcraft/Public/RPG/LabcraftQuestSubsystem.h`
- `Source/Labcraft/Private/RPG/LabcraftQuestSubsystem.cpp`
- `Source/Labcraft/Public/UI/SpectralCanvasWidget.h`
- `Source/Labcraft/Private/UI/SpectralCanvasWidget.cpp`
- `Source/Labcraft/Public/UI/AnalyticalWorkspaceModal.h`
- `Source/Labcraft/Private/UI/AnalyticalWorkspaceModal.cpp`
- `Source/Labcraft/Private/Tests/SpectralCanvasUITest.cpp`
- `production/qa/evidence/001-4_spectral_canvas_workspace.svg`
- `production/qa/evidence/story-004-spectral-canvas-evidence.md`

---

## QA Test Cases

*Written by qa-lead at story creation (QL-STORY-READY: ADEQUATE).*

- **AC-1 (TC-ANALYTICAL-004-A)**: Interactive Canvas Navigation and Inverted Coordinate Mapping
  - Setup: Open `ULabcraftSpectralCanvasWidget` loaded with a 500 MHz 1H NMR spectrum of aspirin.
  - Verify:
    1. Horizontal coordinate axis renders inverted from left to right ($14.0\,\text{ppm} \to 0.0\,\text{ppm}$).
    2. Dragging Left Mouse creates a translucent box and zooms the coordinate window to the selected range.
    3. Scrolling Mouse Wheel scales the vertical peak amplitude without changing horizontal axis alignment.
    4. Pressing Gamepad `RT` zooms into the virtual reticle; pressing Gamepad `B` resets view.
  - Pass condition: Canvas updates zoom and pan coordinates smoothly within 1 frame; axis ticks and labels update dynamically with correct scale and inversion.

- **AC-2 (TC-ANALYTICAL-004-B)**: Magnetic Peak Picking and Dynamic Integral Step Calculation
  - Setup: Navigate cursor within 20 pixels of the aromatic multiplet peak summit ($\delta \sim 7.98\,\text{ppm}$).
  - Verify:
    1. Vertical hairline cursor snaps automatically to peak vertex coordinates $(X_{\text{peak}}, Y_{\text{peak}})$.
    2. Tooltip displays $\delta = 7.98\,\text{ppm}$, multiplicity Doublet, intensity $94\%$.
    3. Dragging cursor across baseline flanking peak calculates trapezoidal integral curve.
  - Pass condition: Hairline snaps within $\le 20\,\text{px}$ threshold; integral step curve renders in amber/green overlay and displays normalized area $2.00 \pm 0.05$.

- **AC-3 (TC-ANALYTICAL-004-C)**: Synthesis Journal Binding & Quest Objective Completion
  - Setup: Complete analysis of a synthesized sample yielding purity score $98.4\%$ and library match to Acetylsalicylic Acid ($99.1\%$).
  - Verify:
    1. Click "Log to Journal" (`Ctrl + S` or Gamepad `X`).
    2. Inspect quest log in `ULabcraftQuestSubsystem`.
    3. Verify spectral snapshot, peak list, and purity score are attached to the active synthesis quest objective.
  - Pass condition: Quest objective "Verify Aspirin Structure and Purity" completes; journal entry contains serialized `FInstrumentResult` metadata.

- **AC-4 (TC-ANALYTICAL-004-D)**: Accessibility Tabular Grid & Colorblind Stroke Encoding
  - Setup: In active spectrum view, press `Ctrl + T` (or Gamepad `L3 + R3`).
  - Verify:
    1. The 2D visual canvas switches to a high-contrast tabular data grid listing all peak metrics in scrollable rows.
    2. UI screen-reader integration vocalizes selected row attributes.
    3. When overlapping reference traces are rendered, sample trace uses solid stroke (`#2A9D8F`) and reference trace uses dashed stroke (`#48CAE4`).
  - Pass condition: Tabular view is 100% navigable with keyboard/D-pad; text is screen-reader compatible; traces do not rely solely on color for distinction. Retained screenshot saved to `production/qa/evidence/`.

---

## Test Evidence

*Governed by `qa.level`: at `qa.level: full` UI stories require retained screenshots and automation tests.*

**Story Type**: UI
**Required evidence**:
- UI: A retained screenshot of the workspace canvas and peak ledger in `production/qa/evidence/` (`001-4_spectral_canvas_workspace.svg`, `story-004-spectral-canvas-evidence.md`)
- Automation: `Source/Labcraft/Private/Tests/SpectralCanvasUITest.cpp` — 4 automated unit tests (`TC-ANALYTICAL-004-A` through `TC-ANALYTICAL-004-D`) passing all assertions for inverted coordinate mapping, ROI box zoom, magnetic snapping ($\le 20\,\text{px}$), trapezoidal integration, synthesis journal quest binding, and accessibility tabular grid toggling.

**Status**: [x] Passed automated verification & retained visual evidence created

---

## Dependencies

- Depends on: `production/epics/analytical-instruments/story-002-nmr-optical-spectroscopy-physics.md`, `production/epics/analytical-instruments/story-003-mass-spec-chromatography-thermal.md`
- Unlocks: None (Closes Epic Analytical Instruments)

---

## Dependencies

- Depends on: `production/epics/analytical-instruments/story-002-nmr-optical-spectroscopy-physics.md`, `production/epics/analytical-instruments/story-003-mass-spec-chromatography-thermal.md`
- Unlocks: None (Closes Epic Analytical Instruments)
