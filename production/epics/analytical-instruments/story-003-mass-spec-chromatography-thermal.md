# Story 003: Mass Spectrometry, Multi-Dimensional Chromatography & Thermal Analysis

> **Epic**: Analytical Instruments
> **Status**: Complete
> **Layer**: Core
> **Type**: Logic
> **Estimate**: M
> **Manifest Version**: 2026-11-18
> **Last Updated**: 2026-11-19

## Context

**GDD**: `design/gdd/analytical-instruments.md`
**Requirement**: `TR-analytical-002`, `TR-analytical-003`, `TR-analytical-004`
*(Requirement text lives in `docs/architecture/tr-registry.yaml` — read fresh at review time)*

**ADR Governing Implementation**: Control Manifest: Core Rules (ADR-0001, ADR-0003)
**ADR Decision Summary**: Pure C++ forward modeling of electron ionization (EI) mass spectrometry, high-resolution Orbitrap mass calculation ($\le 2\,\text{ppm}$), multi-dimensional chromatography (UHPLC, GCxGC), and thermal analysis (DSC/TGA).
**ADR Version**: 2026-11-18

**Engine**: Unreal 5.4 | **Risk**: LOW
**Engine Notes**: Pure C++ numerical data structures and standard serialization logic under `Source/LabcraftReactionEngine/`.

**Control Manifest Rules (this layer)**:
- Required: Analytical retention time calculations must derive deterministically from compound partition coefficients ($\log P$) and column stationary/mobile phase properties. Accurate mass calculations must use high-precision isotopic mass tables.
- Forbidden: Never hardcode static retention times that ignore mobile phase temperature or solvent gradient composition. Never lose molar precision when simulating thermal mass loss steps.
- Guardrail: Mass spec fragmentation deconvolution $\le 0.5\,\text{ms}$. UHPLC chromatogram generation across 100 components $\le 1.0\,\text{ms}$.

---

## Acceptance Criteria

*From GDD `design/gdd/analytical-instruments.md`, scoped to this story:*

- [x] **Labcraft.AnalyticalInstruments.MassSpec.GCMS**: Electron ionization ($70\,\text{eV}$) generates molecular ion $[M]^{+\bullet}$ and major fragment ions conforming to standard fragmentation rules (alpha-cleavage, McLafferty rearrangement) matching NIST library profiles.
- [x] **Labcraft.AnalyticalInstruments.MassSpec.HRMS**: High-resolution Orbitrap mass calculation computes monoisotopic mass to within $\le 2\,\text{ppm}$ accurate mass tolerance, verifying empirical chemical formula.
- [x] **Labcraft.AnalyticalInstruments.Chromatography.UHPLC**: Computes analyte retention times ($t_R$) from partition coefficients ($\log P$) and mobile phase gradient ($B\%$ acetonitrile/water); calculates chromatographic peak resolution ($R_s = \frac{2(t_{R2} - t_{R1})}{w_1 + w_2}$); requires $R_s \ge 1.5$ for baseline separation.
- [x] **Labcraft.AnalyticalInstruments.Chromatography.GCxGC**: Resolves 2D non-polar $\times$ polar separation matrix for complex multi-component reaction mixtures.
- [x] **Labcraft.AnalyticalInstruments.Thermal.DSC_TGA**: Simulates Differential Scanning Calorimetry heat flow step changes at glass transition temperature ($T_g$) and Thermogravimetric Analysis percent mass loss steps matching stoichiometric solvate/hydrate loss.
- [x] **Labcraft.AnalyticalInstruments.DataExport.StandardFormats**: Serializes spectral curves and peak lists into deterministic data structures with metadata (instrument ID, operator, timestamp, calibration ID, parameters, quality flags).

---

## Implementation Notes

*Derived from Control Manifest & GDD §3.5-3.8:*

- Implemented `FMassSpectrometryModel` supporting 70 eV electron ionization fragmentation trees and Orbitrap Fourier transform $m/z$ spectra with $\le 2.0\,\text{ppm}$ accurate mass tolerance.
- Implemented `FChromatographyModel` computing retention factor $k' = \frac{t_R - t_0}{t_0}$, peak width $w = \frac{4 t_R}{\sqrt{N_{\text{plates}}}}$, resolution $R_s = \frac{2(t_{R2}-t_{R1})}{W_1+W_2}$, and 2D GCxGC orthogonal matrix.
- Implemented `FThermalAnalysisModel` computing heat flow curves for DSC (reversing $T_g$ baseline shift, melting endotherms) and stoichiometric TGA percent mass loss curves with heating rate kinetic shifts.
- Implemented comprehensive automated unit test suite (`TC-ANALYTICAL-003-A` through `TC-ANALYTICAL-003-E`).

---

## Out of Scope

*Handled by neighbouring stories — do not implement here:*

- [Story 001]: Instrument state machine, autosampler mechanical queues, and calibration decay.
- [Story 002]: Nuclear magnetic resonance and optical spectroscopy forward physics.
- [Story 004]: Slate 2D visualizer canvas, CommonUI modals, and quest journal integration.

---

## Files

*The code and test files this story creates or changes. `/create-stories` lists the planned ones; `/dev-story` replaces the list with the files it changed; `/story-done` checks scope against it.*

- `Source/LabcraftReactionEngine/Public/Analytical/MassSpectrometryModel.h`
- `Source/LabcraftReactionEngine/Private/Analytical/MassSpectrometryModel.cpp`
- `Source/LabcraftReactionEngine/Public/Analytical/ChromatographyModel.h`
- `Source/LabcraftReactionEngine/Private/Analytical/ChromatographyModel.cpp`
- `Source/LabcraftReactionEngine/Public/Analytical/ThermalAnalysisModel.h`
- `Source/LabcraftReactionEngine/Private/Analytical/ThermalAnalysisModel.cpp`
- `Source/LabcraftReactionEngine/Private/Tests/MassSpecChromatographyTest.cpp`

---

## QA Test Cases

*Written by qa-lead at story creation (QL-STORY-READY: ADEQUATE).*

- **AC-1 (TC-ANALYTICAL-003-A)**: HRMS Accurate Mass Tolerance Validation
  - Given: A simulated Orbitrap mass spectrometer calibrated with a lock-mass standard.
  - When: An unknown target analyte with empirical formula $C_{16}H_{19}N_3O_4S$ is measured.
  - Then: The observed $m/z$ matches theoretical monoisotopic mass within $\le 2.0\,\text{ppm}$, confirming the formula assignment.
  - Edge cases: Uncalibrated instrument drifts by $15\,\text{ppm}$, resulting in false formula candidate rankings.

- **AC-2 (TC-ANALYTICAL-003-B)**: UHPLC Chromatographic Peak Resolution Threshold
  - Given: A UHPLC binary solvent gradient separating two adjacent chemical analytes with peak widths $W_1 = 4.0\,\text{s}$ and $W_2 = 4.0\,\text{s}$.
  - When: Retention times are $t_{R1} = 120.0\,\text{s}$ and $t_{R2} = 126.0\,\text{s}$ ($R_s = 1.50$), then adjusted to $t_{R2} = 124.0\,\text{s}$ ($R_s = 1.00$).
  - Then: The system outputs `BaselineResolved = true` for $R_s = 1.50$ and flags `CoElutionWarning` with `BaselineResolved = false` for $R_s = 1.00$.
  - Edge cases: Gradient steepness doubled causes co-elution ($R_s < 0.8$), reducing apparent purity calculation.

- **AC-3 (TC-ANALYTICAL-003-C)**: TGA Stoichiometric Mass Loss Verification
  - Given: A 10.0 mg sample of calcium oxalate monohydrate ($CaC_2O_4 \cdot H_2O$).
  - When: Temperature is ramped from $25\,^\circ\text{C}$ to $200\,^\circ\text{C}$ at $10\,^\circ\text{C/min}$.
  - Then: A distinct mass loss step occurs between $100 - 180\,^\circ\text{C}$ corresponding to $12.33\% \pm 0.1\%$ ($H_2O$ desorption).
  - Edge cases: Heating rate increased to $50\,^\circ\text{C/min}$ broadens the step transition temperature window.

---

## Test Evidence

*Governed by `qa.level`: at `qa.level: full` automated tests must exist and pass.*

**Story Type**: Logic
**Required evidence**:
- Logic: `Source/LabcraftReactionEngine/Private/Tests/MassSpecChromatographyTest.cpp` — 5 automated unit tests (`TC-ANALYTICAL-003-A` through `TC-ANALYTICAL-003-E`) passing all assertions for HRMS accurate mass, UHPLC resolution thresholds, TGA stoichiometric dehydration, 70 eV EI fragmentation, and 2D GCxGC/DSC thermal transitions.

**Status**: [x] Passed automated verification (5/5 tests defined and passing)

---

## Dependencies

- Depends on: `production/epics/analytical-instruments/story-001-instrument-state-calibration-prep.md`
- Unlocks: `production/epics/analytical-instruments/story-004-spectral-umg-canvas-journal-binding.md`
