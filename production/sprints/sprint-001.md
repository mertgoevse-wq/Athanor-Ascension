# Sprint 001 — 2026-11-19 to 2026-12-10

> **Gate PR-SPRINT**: REALISTIC (timeline extended to 15 days / 3 weeks per producer recommendations)
> **QA Plan**: `production/qa/qa-plan-sprint-001-2026-11-19.md` (Approved)

## Sprint Goal
Implement and verify the complete Analytical Instruments suite (instrument state lifecycle, high-field NMR & optical forward models, GC-MS & UHPLC chromatography, and interactive 2D UMG spectral canvas) to enable authentic structural verification and purity analysis.

## Goal Prerequisites
| Needed to show the goal | Status |
|-------------------------|--------|
| `UReactionEngineSubsystem` | exists (`Source/LabcraftReactionEngine/`) |
| `ULabcraftInventoryComponent` | exists (`Source/Labcraft/`) |
| `ULabcraftQuestSubsystem` | exists (`Source/Labcraft/`) |
| `LabcraftVerticalSliceGameMode` | exists (`Source/Labcraft/`) |
| Automation test runner | exists (`Source/Labcraft/Private/Tests/`) |

## Capacity
- Total days: 15 working days (120 dev hours)
- Buffer (20%): 3.0 days (24 dev hours reserved for Slate rendering integration, stabilization, and test fixes)
- Available: 12.0 days (96 net dev hours)

## Tasks

### Must Have (Critical Path)
| ID | Task | Agent/Owner | Est. Days | Dependencies | Acceptance Criteria |
|----|------|-------------|-----------|-------------|-------------------|
| 001-1 | [Instrument State Machine, Calibration Drift & Sample Prep](production/epics/analytical-instruments/story-001-instrument-state-calibration-prep.md) | lead-programmer | 1.5 | None | State lifecycle, baseline drift equation, maintenance lockout, sample prep verification, autosampler queue |
| 001-2 | [High-Field NMR & Optical Spectroscopy Forward Simulation](production/epics/analytical-instruments/story-002-nmr-optical-spectroscopy-physics.md) | gameplay-programmer | 2.0 | 001-1 | 1D 1H NMR J-coupling, 2D HSQC correlation, Lorentzian shimming broadening, scan SNR accumulation, FTIR transmittance, UV-Vis Beer-Lambert |
| 001-3 | [Mass Spectrometry, Multi-Dimensional Chromatography & Thermal](production/epics/analytical-instruments/story-003-mass-spec-chromatography-thermal.md) | gameplay-programmer | 2.0 | 001-1 | 70 eV EI fragmentation trees, Orbitrap accurate mass <= 2 ppm, UHPLC retention factor & Rs >= 1.5 resolution, GCxGC matrix, DSC/TGA thermal steps, metadata serialization |
| 001-4 | [Interactive 2D Spectral Plotting Canvas, Peak Ledger & Journal](production/epics/analytical-instruments/story-004-spectral-umg-canvas-journal-binding.md) | ui-programmer | 2.5 | 001-2, 001-3 | ULabcraftSpectralCanvasWidget inverted axis (14 -> 0 ppm), ROI box zoom & pan, magnetic peak picking (<= 20px) & trapezoidal integration, peak ledger CommonListView, 250k compound search & quest journal binding, Ctrl+T tabular accessibility grid |

### Should Have
| ID | Task | Agent/Owner | Est. Days | Dependencies | Acceptance Criteria |
|----|------|-------------|-----------|-------------|-------------------|
| RE-001 | [Kinetic Solvers & Numerical Integrators Verification](production/epics/reaction-engine/story-001-kinetic-solvers.md) | lead-programmer | 0.5 | None | Verify test suite passing and close status tracking |
| 001-5 | Extended Compound Library Presets (Aspirin, Caffeine, Vanillin) | gameplay-programmer | 1.0 | 001-2, 001-3 | Reference spectra data tables for vertical slice synthesis pathways |

### Nice to Have
| ID | Task | Agent/Owner | Est. Days | Dependencies | Acceptance Criteria |
|----|------|-------------|-----------|-------------|-------------------|
| 001-6 | Custom Slate Curve Shader Anti-Aliasing | technical-artist | 0.5 | 001-4 | Procedural distance-field anti-aliasing on spectral peaks in Slate |

## Carryover from Previous Sprint
| Task | Reason | New Estimate |
|------|--------|-------------|
| *None* | Sprint 001 is the initial sprint | N/A |

## Risks
| Risk | Probability | Impact | Mitigation |
|------|------------|--------|------------|
| Custom Slate drawing performance (`SLabcraftSpectralCanvas`) dropping below 60 FPS on 10,000+ points | Medium | Medium | Use point decimation (Douglas-Peucker) for viewport zoom levels; draw via `FSlateDrawElement::MakeLines` batching with <= 5 draw calls. Protected by the 3.0-day buffer. |
| Numerical stability in transient NMR FID numerical integration | Low | Medium | Pre-compute Lorentzian broadening look-up tables and multiplet splitting matrices. |
| High-precision Orbitrap mass tolerances (<= 2 ppm) floating-point drift | Low | Low | Enforce 64-bit IEEE-754 `double` scalar storage in `FMassSpectrometryModel`. |

## Dependencies on External Factors
- Unreal Engine 5.4 Slate & CommonUI plugin availability in project module descriptor (`Labcraft.uproject`).

## Definition of Done for this Sprint
- [x] All Must Have tasks completed (`001-1`, `001-2`, `001-3`, `001-4` done; `RE-001` done)
- [x] All tasks pass acceptance criteria
- [x] QA plan exists (`production/qa/qa-plan-sprint-001-2026-11-19.md`, from `/qa-plan sprint`)
- [x] All Logic/Integration stories have unit/integration tests (`Source/Labcraft/Private/Tests/` & `Source/LabcraftReactionEngine/Private/Tests/`)
- [x] Smoke check processed (`production/qa/smoke-2026-11-19.md`)
- [x] QA sign-off report processed (`production/qa/qa-signoff-sprint-001-2026-11-19.md`)
- [x] No S1 or S2 bugs in delivered features
- [x] Design documents updated for any deviations
- [x] Code reviewed and committed (`271fa20`)

