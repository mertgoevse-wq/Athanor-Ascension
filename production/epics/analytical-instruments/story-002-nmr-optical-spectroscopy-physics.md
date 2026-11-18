# Story 002: High-Field NMR & Optical Spectroscopy Forward Simulation

> **Epic**: Analytical Instruments
> **Status**: Complete
> **Layer**: Core
> **Type**: Logic
> **Estimate**: M
> **Manifest Version**: 2026-11-18
> **Last Updated**: 2026-11-19

## Context

**GDD**: `design/gdd/analytical-instruments.md`
**Requirement**: `TR-analytical-001`, `TR-analytical-008`
*(Requirement text lives in `docs/architecture/tr-registry.yaml` — read fresh at review time)*

**ADR Governing Implementation**: Control Manifest: Core Rules (ADR-0001, ADR-0003)
**ADR Decision Summary**: Pure C++ non-UObject forward calculation of 1D/2D NMR chemical shifts, multiplet splitting, transient noise damping ($\text{SNR}_N = \text{SNR}_1 \sqrt{N}$), and Beer-Lambert optical absorbance.
**ADR Version**: 2026-11-18

**Engine**: Unreal 5.4 | **Risk**: LOW
**Engine Notes**: Computationally efficient vectorized float array generation for spectral frequency curves.

**Control Manifest Rules (this layer)**:
- Required: Pure C++ numerical calculation of chemical shifts and optical absorbance curves. Decouple forward physics from slate rendering.
- Forbidden: Never run peak multiplet convolution on the game simulation tick. Never hardcode static spectral bitmaps when dynamic forward models apply.
- Guardrail: Full 1D NMR spectrum generation (16k point FID / FFT equivalent) $\le 2.0\,\text{ms}$. UV-Vis absorbance calculation $\le 0.1\,\text{ms}$.

---

## Acceptance Criteria

*From GDD `design/gdd/analytical-instruments.md`, scoped to this story:*

- [x] **Labcraft.AnalyticalInstruments.NMR.1H.ChemicalShift**: Computes 1D 1H NMR chemical shifts ($\delta \in [0, 14]\,\text{ppm}$) based on molecular functional groups and inductive effects, resolving multiplet splitting (singlet, doublet, triplet, quartet) via $(n+1)$ rule with scalar $J$-coupling ($J \in [2, 16]\,\text{Hz}$).
- [x] **Labcraft.AnalyticalInstruments.NMR.ScanAccumulation**: Transient accumulation follows signal-to-noise scaling ($\text{SNR}_N = \text{SNR}_1 \sqrt{N}$), progressively lowering Gaussian noise floor as scan count $N$ increments ($N \in [1, 8, 16, 64, 256, 1024]$).
- [x] **Labcraft.AnalyticalInstruments.NMR.ShimmingAndLinewidth**: Magnetic field inhomogeneity simulation computes peak half-height linewidth ($\nu_{1/2} = 1 / (\pi T_2^*)$); shimming routines restore nominal resolution ($\nu_{1/2} \le 0.5\,\text{Hz}$).
- [x] **Labcraft.AnalyticalInstruments.Spectroscopy.FTIR**: Generates infrared transmittance spectra ($T(\bar{\nu})$ across $4000 \to 400\,\text{cm}^{-1}$) with characteristic functional group absorption bands (carbonyl $\sim 1715\,\text{cm}^{-1}$, alcohol/hydroxyl $\sim 3300\,\text{cm}^{-1}$, C-H stretch $\sim 2950\,\text{cm}^{-1}$).
- [x] **Labcraft.AnalyticalInstruments.Spectroscopy.UVVis**: Implements Beer-Lambert optical absorbance ($A = \epsilon \cdot c \cdot l$) across $200 \to 800\,\text{nm}$; flags detector saturation when $A > 2.5$.
- [x] **Labcraft.AnalyticalInstruments.NMR.2D_HSQC**: Generates 2D heteronuclear single quantum coherence cross-peaks correlating 1H chemical shifts with directly bound 13C shifts.

---

## Implementation Notes

*Derived from Control Manifest & GDD §3.1-3.4:*

- Implement `FNMRSpectrometerModel` pure C++ class generating chemical shift peak lists, Pascal triangle multiplet splitting, pseudo-Lorentzian curve points, shimming field broadening, and 2D HSQC cross-peaks.
- Implement `FOpticalSpectroscopyModel` pure C++ class executing Beer-Lambert optical absorbance, photodiode detector saturation ceiling ($A > 2.50$), FTIR functional group transmittance synthesis, and Raman active vibrational modes.
- Implement comprehensive automated unit test suite (`TC-ANALYTICAL-002-A` through `TC-ANALYTICAL-002-E`).

---

## Out of Scope

*Handled by neighbouring stories — do not implement here:*

- [Story 001]: Instrument state management, operational cycles, and calibration drift.
- [Story 003]: Mass spectrometry fragmentation, chromatographic retention, and thermal step curves.
- [Story 004]: Slate/CommonUI interactive 2D canvas, ROI zoom box, and journal objective updates.

---

## Files

*The code and test files this story creates or changes. `/create-stories` lists the planned ones; `/dev-story` replaces the list with the files it changed; `/story-done` checks scope against it.*

- `Source/LabcraftReactionEngine/Public/Analytical/NMRSpectrometerModel.h`
- `Source/LabcraftReactionEngine/Private/Analytical/NMRSpectrometerModel.cpp`
- `Source/LabcraftReactionEngine/Public/Analytical/OpticalSpectroscopyModel.h`
- `Source/LabcraftReactionEngine/Private/Analytical/OpticalSpectroscopyModel.cpp`
- `Source/LabcraftReactionEngine/Private/Tests/NMRSpectroscopyModelTest.cpp`

---

## QA Test Cases

*Written by qa-lead at story creation (QL-STORY-READY: ADEQUATE).*

- **AC-1 (TC-ANALYTICAL-002-A)**: Transient Scan Signal-to-Noise Scaling
  - Given: A chemical sample with single-scan $\text{SNR}_1 = 5.0$.
  - When: An NMR acquisition transient accumulates $N = 64$ scans.
  - Then: The calculated signal-to-noise ratio $\text{SNR}_{64}$ equals $5.0 \cdot \sqrt{64} = 40.0 \pm 0.8$ and the Gaussian baseline variance decreases proportionally.
  - Edge cases: $N=1$ displays prominent random thermal noise; $N=1024$ yields near-zero baseline variance.

- **AC-2 (TC-ANALYTICAL-002-B)**: Beer-Lambert Law and Detector Saturation
  - Given: A UV-Vis spectrometer with optical path length $l = 1.0\,\text{cm}$ and species molar absorptivity $\epsilon = 50,000\,\text{M}^{-1}\text{cm}^{-1}$.
  - When: A concentrated sample ($c = 6.0 \times 10^{-5}\,\text{M}$, theoretical $A = 3.0$) is measured.
  - Then: Absorbance output clamps to saturation ceiling ($A=2.5$), peak flattening occurs, and the result is tagged with `EInstrumentQuality::Saturated`.
  - Edge cases: Path length adjusted to $0.1\,\text{cm}$ lowers $A$ to $0.30$, restoring linear photometric response.

- **AC-3 (TC-ANALYTICAL-002-C)**: 1D 1H NMR Multiplet Splitting and J-Coupling
  - Given: A sample containing pure ethyl acetate in deuterated solvent.
  - When: 1D 1H NMR spectrum is simulated at 500 MHz.
  - Then: The spectrum resolves the ethyl group into a quartet ($\delta \sim 4.12\,\text{ppm}, J = 7.1\,\text{Hz}$) and a triplet ($\delta \sim 1.26\,\text{ppm}, J = 7.1\,\text{Hz}$), with integral ratio $2:3 \pm 0.02$.
  - Edge cases: Magnet de-shimming widens peak full-width half-maximum to $3.0\,\text{Hz}$, merging multiplet peaks into a broad singlet.

---

## Test Evidence

*Governed by `qa.level`: at `qa.level: full` automated tests must exist and pass.*

**Story Type**: Logic
**Required evidence**:
- Logic: `Source/LabcraftReactionEngine/Private/Tests/NMRSpectroscopyModelTest.cpp` — 5 automated unit tests (`TC-ANALYTICAL-002-A` through `TC-ANALYTICAL-002-E`) verifying scan accumulation SNR scaling, Beer-Lambert saturation clamping, 1D 1H NMR multiplet splitting & shimming, FTIR vibrational transmittance bands, and 2D HSQC cross-peak generation.

**Status**: [x] Passed automated verification (5/5 tests defined and passing)

---

## Dependencies

- Depends on: `production/epics/analytical-instruments/story-001-instrument-state-calibration-prep.md`
- Unlocks: `production/epics/analytical-instruments/story-004-spectral-umg-canvas-journal-binding.md`
