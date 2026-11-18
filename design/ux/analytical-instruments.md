# UX Spec: Analytical Instruments & Spectral Workspace

> **Status**: Approved
> **Author**: user + ux-designer
> **Last Updated**: 2026-11-18
> **Journey Phase(s)**: Mid-to-Late Game Synthesis, Reaction Verification, Structural Elucidation
> **Platform Target**: PC (Win64, DirectX 12) / Consoles (Xbox Series X/S, PlayStation 5)
> **Input Methods**: Keyboard & Mouse, Gamepad (Xbox/DualSense via CommonUI), Contactless Webcam Hand Tracking (MediaPipe)
> **Template**: UX Spec

---

## Purpose & Player Need

The Analytical Instruments & Spectral Workspace provides chemist players with an authentic, interactive scientific environment to interrogate chemical samples, elucidate molecular structures, verify purity, determine reaction stoichiometry, and diagnose synthesis failures.

### Player Goal
The player arrives at this screen wanting to:
1. Load prepared sample tubes, quartz cuvettes, or chromatographic vials into analytical hardware (NMR, GC-MS, HPLC, FTIR, UV-Vis, XRD, DSC, etc.),
2. Configure acquisition parameters (number of scans $N$, spectral window, pulse sequences, solvent suppression, mobile phase gradient, ionization energy, heating rate),
3. Monitor real-time measurement progression and transient accumulation showing progressive signal-to-noise ratio improvement ($\text{SNR}_N = \text{SNR}_1 \sqrt{N}$),
4. Inspect, pan, zoom, and mathematically integrate raw spectral and chromatographic curves using the `IP-05` visualizer,
5. Identify unknown peaks via automated chemical shift deconvolution and cross-reference matching against curated spectral libraries (NIST, SDBS, Reaxys),
6. Certify sample purity, record structural elucidation milestones, and bind analytical proof to active quest objectives.

### Problem Solved
In traditional games, chemistry is often abstracted into instantaneous "press E to craft" interactions with artificial progress bars. *Labcraft* bridges physical simulation with scientific discovery: analytical instruments are authentic diagnostic tools. This workspace replaces black-box analysis with tactile instrumentation, enabling players to diagnose why a synthesis yielded unwanted isomers, detect unreacted starting materials, and calibrate sensitive detectors without cognitive overwhelm.

---

## Player Context on Arrival

### Timing & Frequency
- **Post-Reaction Validation (High Frequency)**: The player has just completed a synthesis, quenching, or extraction at the wet chemistry bench. They bring a purified aliquot to confirm yield and purity. Emotional state: Anticipatory, eager for confirmation.
- **Forensic / Unknown Compound Identification (Quest Milestone)**: The player discovers an unlabelled vial in a clandestine facility or environmental sampling site and must deduce its molecular structure from scratch. Emotional state: Analytical, exploratory, detective-minded.
- **Method Optimization & Calibration (Routine Maintenance)**: Player notices baseline drift, peak tailing, or degraded resolution ($R_s < 1.5$) and enters the interface to shim magnets, tune quadrupole voltages, or regenerate HPLC columns. Emotional state: Methodical, focused.
- **Incident Troubleshooting (Post-Accident)**: An unexpected exotherm or tar formation occurred; player samples the residue to identify side-products. Emotional state: Investigative, seeking recovery clues.

---

## Navigation Position

The Analytical Workspace is an in-world activatable modal (`UCommonActivatableWidget`) pushed onto the viewport when interacting with any benchtop, cart-mounted, or floor-standing instrument terminal.

```text
[Active Laboratory Gameplay (3D First-Person Workbench)]
         │
         ▼ (Interact with Instrument Terminal: 'E' / Gamepad 'A' / Pinch Click)
[Analytical Instruments & Spectral Workspace (UCommonActivatableWidget Modal)]
         ├──► [Method Editor & Parameter Setup Modal]
         ├──► [Calibration, Shimming & Zero-Baseline Sub-Menu]
         ├──► [Spectral Peak Picker & Deconvolution Canvas (IP-05)]
         ├──► [Library Match & Compound Identification Codex]
         └──► [Exit / Return to Laboratory World (Simulation Runs in Background)]
```

---

## Entry & Exit Points

### Entry Points
| Entry Source | Trigger | Player carries this context |
|---|---|---|
| 3D Laboratory World | Reticle hover + `E` (KBM), `A` (Gamepad), or Pinch Gesture within 2.0m of instrument actor | Selected instrument archetype, installed detector hardware, current sample tray contents |
| Laboratory Manager Terminal | "Inspect Remote Instrument" button | Queued autosampler rack status, background batch progress |
| Quest Notification Toast | Hotkey shortcut (`J` / `D-Pad Left`) on analytical quest prompt | Direct link to recommended instrument profile |

### Exit Points
| Exit Destination | Trigger | Notes |
|---|---|---|
| 3D Laboratory World | `Escape` (KBM), `B` (Gamepad), or "Exit Instrument" button | Pops modal, unfreezes 3D camera, restores reticle; background scans continue accumulating |
| Laboratory Synthesis Journal | "Log Spectrum to Journal" action | Automatically binds peak list, purity score, and structural formula into quest notes |
| Compound Identification Codex | "Query Spectral Library" action | Cross-references active peaks with 250,000+ compound database |
| Sample Prep Bench | "Return to Bench" (if sample prep error flagged) | Directs player back to balance or centrifuge with specific guidance |

---

## Layout Specification

### ASCII Wireframe

```text
┌───────────────────────────────────────────────────────────────────────────────────────────┐
│ INSTRUMENT: High-Field FT-NMR Spectrometer (500 MHz, 1H/13C/19F/31P)   [Status: READY/LOCKED] │
├───────────────────────────────────────────────────────────────────────────────────────────┤
│ [METHOD & PARAMETERS]     │ [INTERACTIVE SPECTRAL CANVAS: 1H NMR (CDCl3, 500 MHz)]       │
│ ┌───────────────────────┐ │ ┌───────────────────────────────────────────────────────────┐ │
│ │ Sample: ASP-2026-B    │ │ │ 10.0      8.0       6.0       4.0       2.0       0.0 PPM │ │
│ │ Solvent: CDCl3 (99.8%)│ │ │  |         |         |         |         |         |      │ │
│ │ Nucleus: 1H (Proton)  │ │ │  |                                                 TMS    │ │
│ │ Scans (N): [ 64 ]     │ │ │  |                   Aromatic C-H        Acetate   (0.0)  │ │
│ │ Pulse Angle: 90°      │ │ │  |                   (7.2 - 8.1 ppm)     -CH3      |      │ │
│ │ Temp: 298.15 K (25°C) │ │ │  |                       /\              (2.3 ppm) |      │ │
│ ├───────────────────────┤ │ │  |   -COOH              /  \               /\      |      │ │
│ │ CALIBRATION METRICS   │ │ │  |  (11.2 ppm)         /    \             /  \     |      │ │
│ │ Magnet: Shimmed (98%) │ │ │ ─┴─────/\─────────────/──────\───────────/────\───┴─────│ │
│ │ Baseline Drift: 0.02% │ │ │ Integral Curve:  [ ∫ = 1.00 ]     [ ∫ = 4.02 ]  [ ∫ = 3.01]│ │
│ ├───────────────────────┤ │ └───────────────────────────────────────────────────────────┘ │
│ │ [ ▶ START ACQUISITION]│ │ ┌───────────────────────────────────────────────────────────┐ │
│ │ [ ⏹ ABORT SCAN ]      │ │ │ CANVAS TOOLS: [Zoom Box] [Pan] [Peak Pick] [Integrate]    │ │
│ │ [ ⚙ TUNE / SHIM ]     │ │ │ Active ROI: 1.50 - 3.00 ppm | Cursor: 2.348 ppm (Intensity 94%)   │ │
│ └───────────────────────┘ │ └───────────────────────────────────────────────────────────┘ │
│                           │ [PEAK LEDGER & COMPOUND MATCH]                                │
│                           │ ┌──────┬──────────┬─────────────┬───────────┬─────────────────────┐ │
│                           │ │ Peak │ Shift(δ) │ Multiplicity│ Area (1H) │ Assignment          │ │
│                           │ ├──────┼──────────┼─────────────┼───────────┼─────────────────────┤ │
│                           │ │ #01  │ 11.24    │ Singlet (s) │ 0.98 (~1) │ Carboxylic Acid -OH │ │
│                           │ │ #02  │ 7.98     │ Doublet (d) │ 2.01 (~2) │ Ortho Aromatic C-H  │ │
│                           │ │ #03  │ 7.22     │ Triplet (t) │ 1.99 (~2) │ Meta Aromatic C-H   │ │
│                           │ │ #04  │ 2.35     │ Singlet (s) │ 3.02 (~3) │ Ester Acetyl -CH3   │ │
│                           │ └──────┴──────────┴─────────────┴───────────┴─────────────────────┘ │
├───────────────────────────────────────────────────────────────────────────────────────────┤
│ SNR: 84.5 (Target > 50) │ Purity Estimate: 98.4% [PASS] │ Library Match: Acetylsalicylic Acid (99.1%)│
│ Hardware: Cryo-Probe Normal | Lock: 2H Locked | [A/Enter] Select  [B/Esc] Exit  [X] Log to Codex│
└───────────────────────────────────────────────────────────────────────────────────────────┘
```

### Layout Zones
1. **Header Zone (Top 6% Viewport)**: Displays active instrument archetype name, nominal magnetic field or detector rating, and overall subsystem operational state (`Ready`, `Measuring`, `Processing`, or `Fault`).
2. **Left Parameter & Control Column (25% Width)**: Vertical configuration panel housing sample identification, deuterated solvent selection, acquisition transient counter ($N$), relaxation delay ($D_1$), and primary execution buttons.
3. **Center Spectral Plotting Canvas (50% Width, Upper 60% Height)**: High-resolution interactive 2D data plotting canvas (`IP-05`) with dual-axis coordinates ($\delta$ in ppm, frequency in Hz, $m/z$, or retention time $t_R$ in seconds), displaying raw FID Fourier-transformed signals and dynamic baseline integration curves.
4. **Canvas Toolbar & ROI Selector (Center, Mid 10% Height)**: Contextual tool ribbons allowing toggle between rectangular box zoom, baseline subtraction, peak picking, and integration limits.
5. **Right Peak Ledger & Compound Identification (25% Width, Lower 70% Height)**: Real-time deconvolution table indexing detected peaks, chemical shift, peak height, multiplicity splitting, integral area ratio, and automated functional group assignments.
6. **Bottom Status & Telemetry Dock (Bottom 8% Viewport)**: Engineering status bar displaying signal-to-noise ratio ($\text{SNR}_N$), calculated purity score, spectral database match correlation percentage, and platform input reminders.

### Component Inventory
- `UCommonActivatableWidget` (Root Analytical Workspace Modal)
- `ULabcraftSpectralCanvasWidget` (High-performance slate canvas utilizing instanced GPU line rendering and anti-aliasing)
- `UCommonListView` (Scrollable peak ledger and autosampler queue)
- `UCommonNumericRotator` (Discrete scan accumulation counter: $N \in [1, 8, 16, 32, 64, 128, 256, 1024, 4096]$)
- `UCommonSlider` (Continuous parameter tuning: receiver gain, baseline zero-point, phase correction $\phi_0 / \phi_1$)
- `UCommonButtonBase` (`Btn_Acquire`, `Btn_Abort`, `Btn_AutoShim`, `Btn_Integrate`, `Btn_LibrarySearch`, `Btn_ExportJournal`)
- `UCommonTextBlock` (High-legibility scientific typography with automatic subscript and superscript formatting)

### Information Hierarchy
1. **Primary Focus (The Spectrum)**: The visual curve is the hero element; chemists glance first at peak distribution, presence of impurities, and signal strength.
2. **Secondary Focus (Purity & Chemical Match)**: Purity percentage ($P\%$) and candidate compound identification match banner.
3. **Tertiary Focus (Peak Metrics Ledger)**: Numerical peak table detailing exact chemical shift, integration area, and coupling constants ($J$-coupling in Hz).
4. **Quaternary Focus (Hardware State)**: Background magnet lock, detector baseline drift, and autosampler mechanical queue.

---

## States & Variants

| State / Variant | Visual Modifications | Available Actions | Trigger |
|---|---|---|---|
| **Empty / Standby** | Canvas displays neutral coordinate grid with baseline text: *"No Sample Loaded — Insert vial into autosampler"*. Parameter fields are disabled. | `Btn_LoadSample`, `Btn_Calibrate`, `Btn_Exit` | Workspace opened with no sample in instrument chamber |
| **Sample Loaded (Unmeasured)** | Sample metadata (Vial ID, solvent, target molecule) populates left panel. Canvas displays flat baseline with minor thermal detector noise ($\text{SNR}_1$). | `Btn_Acquire`, `Btn_EjectSample`, Parameter Adjusters | Sample inserted via inventory transaction or drag-and-drop |
| **Active Measuring / Accumulation** | Progress bar pulses across canvas header; transient counter ticks ($n / N$ scans); spectral line progressively sharpens as noise floor drops ($\text{SNR} \propto \sqrt{N}$). | `Btn_Abort` enabled; all parameter inputs locked to prevent acquisition corruption | Player clicks "Start Acquisition" |
| **Analysis / Inspection (Default Complete)** | Full Fourier-transformed spectrum rendered; peak markers snap to detected maxima; integral curves render in emerald green; peak ledger populated. | All canvas navigation tools (Pan, Zoom, Integrate, Library Search, Export) enabled | Acquisition reaches scan count $N$ |
| **Below Limit of Detection (LOD)** | Canvas shows noisy baseline with red dashed horizontal threshold line; alert banner warns: *"Analyte concentration below instrument sensitivity limit ($c < \text{LOD}$)"*. | `Btn_IncreaseScans`, `Btn_ConcentrateSample`, `Btn_Exit` | Analyte concentration $c < 10^{-6}\,\text{M}$ or $N$ too low |
| **Detector Saturation / Overfill** | Peaks exhibit flat top clipping ("flattop peaks"); warning toast: *"Detector Saturated — Attenuate receiver gain or dilute sample"*. | `Btn_DiluteSample`, `Btn_ReduceGain`, `Btn_Reacquire` | Signal exceeds ADC maximum input voltage |
| **Calibration Expired / Drift Fault** | Baseline exhibits severe sinusoidal curvature or diagonal drift; warning banner reads: *"Baseline Drift Detected — Instrument Re-calibration Required"*. | `Btn_Calibrate`, `Btn_AutoShim`, `Btn_ZeroBaseline` | Instrument runtime exceeds calibration decay interval |

---

## Interaction Map

### Keyboard & Mouse
- **Pan Spectrum**: Middle Mouse Click + Drag or Right Mouse Click + Drag smoothly scrolls along the chemical shift/wavelength axis.
- **ROI Zoom Box**: Left Mouse Click + Drag creates a translucent rectangular bounding box; releasing zooms the canvas to the selected coordinates.
- **Vertical Amplitude Scaling**: Mouse Wheel Scroll increases or decreases vertical peak height without altering the horizontal frequency axis.
- **Peak Selection**: Hovering cursor within $5\,\text{px}$ of any peak maximum snaps a vertical hairline cursor and displays tooltip with $\delta$, $m/z$, or $t_R$, peak height, and provisional functional group assignment.
- **Manual Integration**: Holding `Shift` + Left Click sets integration start marker; dragging and clicking sets end marker, instantly rendering the integral step curve and displaying normalized proton/area count.
- **Hotkey Shortcuts**:
  - `Space` / `Enter`: Start acquisition
  - `Escape`: Clear active ROI zoom or exit instrument
  - `Tab` / `Shift+Tab`: Cycle through detected peaks in the ledger
  - `Ctrl + L`: Execute Spectral Library Compound Search
  - `Ctrl + S`: Export spectrum to Laboratory Synthesis Journal

### Gamepad (Xbox Series / PlayStation 5)
- **Navigation & Cursor**: Left Stick pans the spectral canvas horizontally; Right Stick drives a smooth virtual cursor reticle with magnetic snapping to peak vertices.
- **Zoom Control**: Right Trigger (`RT`) smoothly zooms into the reticle center; Left Trigger (`LT`) zooms out.
- **Peak Cycling**: D-Pad Left / Right steps focus directly between sequential peak maxima in order of chemical shift.
- **Actions**:
  - Face Button Bottom (`A` / `Cross`): Select peak / toggle integration anchor.
  - Face Button Right (`B` / `Circle`): Back / Zoom reset / Exit workspace.
  - Face Button Top (`Y` / `Triangle`): Start / Abort acquisition scan.
  - Face Button Left (`X` / `Square`): Open Compound Library Match drawer.
  - Shoulder Buttons (`LB` / `RB`): Switch between instrument sub-tabs (Spectrum, Method Parameters, Peak Ledger, Diagnostics).

### Contactless Webcam Hand Tracking (MediaPipe)
- **Pan & Navigate**: Single-point index finger position moves virtual reticle across spectral canvas.
- **Pinch Zoom**: Index-thumb pinch-and-pull scales the spectral window; releasing pinch locks view.
- **Peak Selection**: Dwell hover (holding reticle steady over peak for 400 ms) triggers peak snap with auditory chime.
- **Emergency Dismiss**: Flat palm pushed toward camera instantly closes workspace and returns to 3D room.

---

## Events Fired

| Player Action | Event Fired | Payload / Data |
|---|---|---|
| Load Sample Vial | `OnSampleLoaded` | `FGuid SampleID, int32 SlotIndex, FString SolventMatrix` |
| Start Acquisition Run | `OnAcquisitionStarted` | `FGuid InstrumentID, FInstrumentMethodConfig MethodConfig` |
| Scan Transient Complete | `OnScanAccumulated` | `int32 CurrentScanIndex, int32 TotalScans, float CurrentSNR` |
| Acquisition Complete | `OnAcquisitionCompleted` | `FInstrumentResult ResultData, bool bPassedLOD` |
| Manual Peak Integrated | `OnPeakIntegrated` | `float StartCoord, float EndCoord, float Area, float NormalizedRatio` |
| Query Spectral Library | `OnLibraryMatchRequested` | `TArray<float> PeakShifts, TArray<float> PeakIntensities` |
| Execute Instrument Calibration | `OnCalibrationExecuted` | `ECalibrationProtocolType Protocol, float DriftCompensation` |
| Save to Synthesis Journal | `OnSpectrumLoggedToJournal` | `FGuid ResultID, FString AssignedCompoundName, float PurityScore` |

---

## Transitions & Animations

- **Screen Enter**: In 200 ms, active 3D camera shifts into depth-of-field blur; the instrument interface fades in smoothly ($0.0 \to 1.0$ opacity) using a cubic ease-out curve.
- **Transient Pulse**: With each accumulated scan ($N$), the canvas displays an unobtrusive horizontal laser-line scan pulse across the baseline, accompanied by an acoustic transient relay click.
- **Peak Deconvolution Animation**: When analysis completes, identified peak peaks pulse with an accent glow (`#38B000` emerald for known targets, `#F4A261` amber for unassigned side-products).
- **Screen Exit**: In 150 ms, the workspace cross-fades back into the first-person workbench view; background calculations (e.g., long autosampler queues) continue asynchronously.

---

## Data Requirements

| Data Element | Source System | Read / Write | Notes |
|---|---|---|---|
| Analyte Concentrations & Mole Fractions | `Reaction Engine` (`UReactionEngineSubsystem`) | Read | Supplies ground-truth chemical mixture state to spectral forward models |
| Solvent & Tube Consumables | `Inventory System` (`UInventorySubsystem`) | Read / Write | Validates sample tube presence; decrements deuterated solvent volume ($0.6\,\text{mL}$) |
| Instrument Operational State & Drift | `Analytical Instruments System` | Read / Write | Tracks baseline drift rate, detector wear, and cryogen hold time |
| Player Analytical Skill Tier | `Skill Progression` (`USkillSubsystem`) | Read | Enforces operator qualification; unlocks advanced 2D pulse sequences (HSQC, HMBC) |
| Curated Spectral Reference Database | `Chemical Database` (`FChemicalDatabase`) | Read | Over 250,000+ reference spectra for NIST library cross-matching |
| Active Synthesis Quest Objectives | `Quest Subsystem` (`ULabcraftQuestSubsystem`) | Write | Updates quest milestones upon obtaining verified purity $\ge 95\%$ |

---

## Input Method Completeness Checklist

### Keyboard & Mouse
- [x] Full reachability: Every button, parameter rotator, toolbar item, and peak ledger entry is reachable via `Tab` / `Shift + Tab` and arrow keys.
- [x] Visible focus indicator: 3-pixel solid emerald border (`#2A9D8F`) and high-contrast caret highlight focused UI components.
- [x] Focus trap: Modals (Method Configuration, Baseline Calibration) strictly trap focus until confirmed or cancelled.
- [x] Esc key priority: Pressing `Escape` first clears any active ROI zoom; if view is already at 100%, pressing `Escape` closes the workspace.
- [x] Mouse Wheel: Scales vertical spectral amplitude without shifting horizontal coordinate alignment.

### Dual-Stick Gamepad (Xbox Series / PS5 / Joy-Con)
- [x] 100% reachable via D-pad and sticks: Left stick pans horizontal axis; D-pad Left/Right steps sequentially between detected peaks.
- [x] Magnetic cursor assist: Right-stick virtual cursor snaps to peak summits within a 20-pixel screen-space threshold, eliminating manual micro-aiming.
- [x] Explicit exit binding: Face Button Right (`B` / `Circle`) unambiguously dismisses the screen.
- [x] Controller disconnect safety: Disconnecting gamepad automatically pauses any active tuning dialogs and displays reconnect overlay.

### Contactless Webcam Hand Tracking (MediaPipe)
- [x] Hands-free navigation: Virtual reticle tracks index fingertip with One Euro adaptive jitter filtering.
- [x] Pinch zoom gesture: Bringing index and thumb closer or farther zooms and pans the spectral canvas naturally.
- [x] Tremor-free peak selection: 400 ms dwell hover over peak summits selects peak without requiring pinch precision.
- [x] Safe hold watchdog: If webcam tracking is lost for $> 120\,\text{ms}$, cursor freezes at current coordinate to prevent accidental aborts.

---

## Accessibility

- **Target Tier**: Standard Tier (WCAG 2.1 Level AA, Xbox XAG, PS5 accessibility compliant).
- **Tabular Data Alternative**: Players who cannot parse complex 2D graphic curves can press `Ctrl + T` (or Gamepad `L3 + R3`) to toggle a full-screen tabular data view displaying peak numbers, chemical shifts, retention times, integration areas, and chemical assignments in clear, screen-reader-friendly rows.
- **Screen Reader Telemetry Integration**: Integrated with Unreal Engine's accessibility APIs to vocalize peak summaries (e.g., *"Peak 4 at 2.35 parts per million, Singlet, Area 3.02, assigned to Ester Acetyl group"*).
- **Colorblind-Safe Spectral Palette**:
  - Primary sample trace: Emerald Green (`#2A9D8F`)
  - Reference / Library trace: Bright Cyan (`#48CAE4`)
  - Integration step curve: Light Amber (`#F4A261`)
  - Limit of Detection (LOD) threshold: High-contrast White / Red dashed stroke
  - Overlapping traces are distinguished using redundant stroke dash styles (Solid, Dashed, Dotted, Dash-Dot) rather than color alone.
- **Reduced Motion Support**: Disables real-time laser scan-sweep animation during acquisition; peak focus indicators transition with instantaneous alpha switches instead of pulse scaling.
- **Photosensitivity Clamping**: Warning flashes for instrument interlocks or cryogen alerts never exceed 1.0 Hz (strictly compliant with the $< 2.0\,\text{Hz}$ photosensitive epilepsy safety limit).

---

## Localization Considerations

- **Dynamic Box Layout**: Peak table columns and parameter label containers support up to 40% horizontal expansion to accommodate long European compound terms (e.g., German: *"Kernspinresonanzspektroskopie"*, *"Signal-zu-Rausch-Verhältnis"*, *"Integrationsflächenverhältnis"*).
- **Localized Numeric & Decimal Formatting**: All chemical shift readouts, temperatures, and pressures automatically format using the user's OS locale (e.g., `25,0 °C` vs `25.0 °C`; `1.013,25 mbar` vs `1,013.25 mbar`).
- **Composite Scientific Font Stack**: Standard UI typography utilizes Unreal Engine Composite Fonts with glyph coverage for scientific symbols ($\delta$, $\lambda$, $\epsilon$, $\nu$, $\AA$, $\mu\text{m}$, $\text{cm}^{-1}$) across Latin, Cyrillic, Greek, Japanese, and Simplified Chinese character sets.

---

## Acceptance Criteria

1. **GIVEN** a player interacting with an operational analytical instrument (e.g., 500 MHz NMR)  
   **WHEN** pressing `E` (KBM) or `A` (Gamepad) within 2 meters of the instrument actor  
   **THEN** the workspace modal opens within $\le 200\,\text{ms}$, initializes the baseline plotting canvas at 60 FPS, and displays the loaded sample metadata without garbage collection pauses.

2. **GIVEN** an active acquisition run with scan count $N = 64$  
   **WHEN** the player exits the workspace via `Escape` or Gamepad `B`  
   **THEN** the workspace pops smoothly, first-person gameplay resumes, and the background simulation continues computing the scan accumulations until complete.

3. **GIVEN** a completed spectrum displayed on the canvas  
   **WHEN** the player drags an ROI zoom box or pans the view  
   **THEN** the coordinate grid updates dynamically, and hovering or moving the cursor within 20 pixels of any peak summit magnetically snaps the cursor, displaying chemical shift $\delta$ with $\pm 0.01\,\text{ppm}$ precision.

4. **GIVEN** an analyte sample with concentration below the instrument's Limit of Detection ($c < 10^{-6}\,\text{M}$)  
   **WHEN** acquisition completes  
   **THEN** the spectrum displays a noisy baseline, renders a prominent horizontal dashed LOD guideline, and emits an advisory banner: *"Signal Below Limit of Detection — Concentrate sample or increase scan count"*.

5. **GIVEN** a player utilizing a screen reader or pressing `Ctrl + T`  
   **WHEN** inspecting the analytical spectrum  
   **THEN** the interface toggles into a structured tabular data grid, vocalizing detected peak chemical shifts, multiplicities, integration areas, and compound identification matches.

---

## Open Questions

| ID | Topic | Priority | Proposed Resolution |
|---|---|---|---|
| `OQ-AI-01` | 2D NMR contour threshold slider for COSY/HSQC experiments | Medium | Include vertical contour level slider on the right canvas edge allowing players to raise/lower the contour baseline cutoff to filter background thermal noise. |
| `OQ-AI-02` | Autosampler multi-sample batch queue priority | Low | Allow players with high Academic/Corporate reputation to expedite batch samples ahead of standard NPC research schedules. |
| `OQ-AI-03` | Virtual reality 6-DOF hand controller grab interactions for NMR tubes | Low | Defer to post-launch VR hardware extension; current desktop/gamepad/webcam mappings are complete for 1.0 release. |
