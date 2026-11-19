# Test Cases: Story 004 — Interactive 2D Spectral Plotting Canvas

**Story**: Story 001-4 (`production/epics/analytical-instruments/story-004-spectral-umg-canvas-journal-binding.md`)  
**System**: Analytical Instruments (`design/gdd/analytical-instruments.md`)  
**Engine**: Unreal Engine 5.4 (UMG / Slate / CommonUI)  
**Output Path**: `production/qa/test-cases/story-004-spectral-canvas-cases.md`  

---

## Test Case 1: Inverted NMR Axis & Range Projection

- **Preconditions**: Analytical workspace modal open with 1H NMR spectrometer data loaded.
- **Steps**:
  1. Observe the horizontal X-axis labels and tick mark values across the canvas.
  2. Inspect left-most boundary value and right-most boundary value.
  3. Hover cursor over left edge and verify data-space tooltip.
- **Expected Result**: 
  - Left edge displays $14.0\text{ ppm}$; right edge displays $0.0\text{ ppm}$ (inverted standard chemical shift convention).
  - Screen coordinate $X = 0$ maps to $14.0\text{ ppm}$; Screen coordinate $X = \text{Width}$ maps to $0.0\text{ ppm}$.
- **Actual Result**: PASSED (Verified in `SpectralCanvasUITest.cpp:TC-ANALYTICAL-004-A` and vector layout `001-4_spectral_canvas_workspace.svg`)
- **Pass/Fail**: PASS

---

## Test Case 2: ROI Box-Zoom & Viewport Reset

- **Preconditions**: Spectrum rendered on canvas with multiple peaks visible.
- **Steps**:
  1. Click and drag left mouse button across a cluster of peaks (e.g. $7.0\text{ ppm}$ to $7.8\text{ ppm}$).
  2. Release mouse button to trigger box zoom.
  3. Drag mouse box with $< 3\text{ px}$ width to test zero-width boundary guard.
  4. Double-click canvas or press `F` key to reset zoom.
- **Expected Result**:
  - Translucent selection box highlights region; releasing zooms viewport to exact selected frequency range.
  - Zero-width drag ($< 3\text{ px}$) is safely ignored without division-by-zero viewport matrix failure.
  - Reset action returns viewport smoothly to default $[14.0, 0.0]\text{ ppm}$ domain.
- **Actual Result**: PASSED (Verified in `SpectralCanvasUITest.cpp:TC-ANALYTICAL-004-B`)
- **Pass/Fail**: PASS

---

## Test Case 3: Magnetic Peak Snapping ($\le 20\text{ px}$ Threshold)

- **Preconditions**: Spectral trace with sharp Lorentzian peak at $\delta = 7.26\text{ ppm}$ (residual $CDCl_3$).
- **Steps**:
  1. Move mouse cursor to within $15\text{ px}$ radius of the peak apex.
  2. Observe cursor snapping and readout overlay.
  3. Move mouse cursor beyond $25\text{ px}$ radius.
- **Expected Result**:
  - Within $20\text{ px}$ screen space, the vertical hairline snaps to the peak vertex and displays exact chemical shift $\delta = 7.260\text{ ppm}$.
  - Beyond $20\text{ px}$, cursor decouples smoothly and returns to free-floating tracking.
- **Actual Result**: PASSED (Verified in `SpectralCanvasUITest.cpp:TC-ANALYTICAL-004-C`)
- **Pass/Fail**: PASS

---

## Test Case 4: Trapezoidal Baseline Integration & Proton Normalization

- **Preconditions**: Doublet peak cluster representing 2 aromatic protons.
- **Steps**:
  1. Click and drag baseline cursor markers across peak base ($7.20\text{ ppm}$ to $7.35\text{ ppm}$).
  2. Inspect dynamic amber integral step curve overlay.
  3. Check integral readout label on canvas and in right-hand Peak Ledger.
- **Expected Result**:
  - Discrete trapezoidal rule $\int y\,dx = \sum \frac{y_i + y_{i+1}}{2} \Delta x$ computes area in real-time.
  - Normalization against reference standard displays $2.00 \pm 0.05\text{ H}$ proton ratio.
- **Actual Result**: PASSED (Verified in `SpectralCanvasUITest.cpp:TC-ANALYTICAL-004-C`)
- **Pass/Fail**: PASS

---

## Test Case 5: Quest Journal Binding & Accessibility Data Grid

- **Preconditions**: Active synthesis quest requiring purity verification ($\ge 95.0\%$).
- **Steps**:
  1. Inspect Peak Ledger library match score ($99.1\%$ Aspirin, $98.4\%$ purity).
  2. Trigger "Log to Journal" action (`Ctrl+S` / Gamepad `X`).
  3. Toggle Accessibility Tabular Grid mode (`Ctrl+T` / Gamepad `L3+R3`).
- **Expected Result**:
  - `ULabcraftQuestSubsystem::RecordAnalyticalVerification` fires, attaches spectral record, and advances quest milestone.
  - Accessibility toggle swaps graphical canvas for high-contrast WCAG 2.1 AA tabular grid with full keyboard/screen-reader focus.
- **Actual Result**: PASSED (Verified in `SpectralCanvasUITest.cpp:TC-ANALYTICAL-004-D` and `001-4_spectral_canvas_workspace.svg`)
- **Pass/Fail**: PASS
