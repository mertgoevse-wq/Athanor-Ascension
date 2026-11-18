# Story 001: Instrument State Machine, Calibration Drift & Sample Preparation Validation

> **Epic**: Analytical Instruments
> **Status**: Complete
> **Layer**: Core
> **Type**: Logic
> **Estimate**: M
> **Manifest Version**: 2026-11-18
> **Last Updated**: 2026-11-19

## Context

**GDD**: `design/gdd/analytical-instruments.md`
**Requirement**: `TR-analytical-009`, `TR-analytical-010`, `TR-analytical-011`, `TR-analytical-014`
*(Requirement text lives in `docs/architecture/tr-registry.yaml` — read fresh at review time)*

**ADR Governing Implementation**: Control Manifest: Core Rules (ADR-0001, ADR-0003)
**ADR Decision Summary**: Decoupled instrument physics, state transitions, and spectral data processing from UI rendering. Reagent and solvent consumption for sample preparation follows two-phase transactional accounting with zero molar loss.
**ADR Version**: 2026-11-18

**Engine**: Unreal 5.4 | **Risk**: LOW
**Engine Notes**: Standard C++ state machine and component lifecycle under `Source/LabcraftReactionEngine/` and `Source/Labcraft/`.

**Control Manifest Rules (this layer)**:
- Required: Decouple instrument state machine and calibration drift mechanics from presentation widgets. Reagent sampling must validate container volumes and solvent compatibility atomically.
- Forbidden: Never permit quantitative measurements on instruments with expired calibration without flagging `OutOfCalibration`. Never deduct sample consumables without validating tube physical integrity.
- Guardrail: State transition evaluation $\le 0.05\,\text{ms}$. Calibration drift increment overhead $\le 0.01\,\text{ms}$ per operating hour.

---

## Acceptance Criteria

*From GDD `design/gdd/analytical-instruments.md`, scoped to this story:*

- [x] **Labcraft.AnalyticalInstruments.State.StateMachine**: Instrument transitions deterministically across states (`Idle`, `SampleLoaded`, `Calibrating`, `Measuring`, `Processing`, `Error/Interrupted`, `MaintenanceRequired`).
- [x] **Labcraft.AnalyticalInstruments.Calibration.DriftTracking**: Accumulates baseline drift over operating time ($D(t) = D_0 + \alpha_{\text{drift}} \cdot t$); when drift exceeds maximum allowed threshold ($D > D_{\max}$), state transitions to `CalibrationExpired` and blocks acquisition until recalibrated.
- [x] **Labcraft.AnalyticalInstruments.Calibration.Validity**: Performing standard reference calibration resets drift, generates a valid `CalibrationID`, and marks subsequent acquisition results with `Valid` quality flag.
- [x] **Labcraft.AnalyticalInstruments.SamplePrep.Validation**: Validates solvent compatibility, analyte concentration range, and sample volume (e.g. $0.6\,\text{mL}$ deuterated solvent in 5 mm NMR tube); invalid preparation triggers `SamplePrepError`, rejects run, and flags sample contamination.
- [x] **Labcraft.AnalyticalInstruments.Maintenance.Degradation**: Instruments operated beyond maintenance interval exhibit increased noise floor multiplier ($\sigma_{\text{noise}} \times 2.5$) and periodic detector saturation faults until repaired with standard verification standard.
- [x] **Labcraft.AnalyticalInstruments.SkillTier.LimitedOperation**: If operator skill tier is below instrument requirement, acquisition proceeds but result is flagged `OperatorLimited` with reduced resolution and increased baseline noise.

---

## Implementation Notes

*Derived from Control Manifest & GDD §2.1-2.6:*

- Implement `FAnalyticalInstrumentStateMachine` managing state transitions, operational hours, calibration drift, wear degradation, and autosampler priority queuing.
- Implement `FSamplePreparationValidator` enforcing container compatibility, minimum volume thresholds, deuterated solvent NMR locks, and UV optical cutoff thresholds.
- Implement automated test suite covering state transitions, drift lockouts, sample prep rules, wear degradation, and autosampler queuing (`TC-ANALYTICAL-001-A` through `TC-ANALYTICAL-001-E`).

---

## Out of Scope

*Handled by neighbouring stories — do not implement here:*

- [Story 002]: Forward numerical simulation of NMR and optical spectroscopy curves.
- [Story 003]: Mass spectrometry fragmentation, UHPLC retention, and thermal step curves.
- [Story 004]: Slate/CommonUI 2D spectral visualizer canvas and synthesis journal binding.

---

## Files

*The code and test files this story creates or changes. `/create-stories` lists the planned ones; `/dev-story` replaces the list with the files it changed; `/story-done` checks scope against it.*

- `Source/LabcraftReactionEngine/Public/Analytical/AnalyticalInstrumentTypes.h`
- `Source/LabcraftReactionEngine/Public/Analytical/AnalyticalInstrumentState.h`
- `Source/LabcraftReactionEngine/Private/Analytical/AnalyticalInstrumentState.cpp`
- `Source/LabcraftReactionEngine/Public/Analytical/SamplePreparationValidator.h`
- `Source/LabcraftReactionEngine/Private/Analytical/SamplePreparationValidator.cpp`
- `Source/LabcraftReactionEngine/Private/Tests/InstrumentStateCalibrationTest.cpp`

---

## QA Test Cases

*Written by qa-lead at story creation (QL-STORY-READY: ADEQUATE).*

- **AC-1 (TC-ANALYTICAL-001-A)**: Deterministic State Machine Transitions
  - Given: A newly instantiated analytical instrument actor in state `Idle`.
  - When: An authorized player inserts a valid sample tube, triggers acquisition, allows processing to finish, and extracts the sample.
  - Then: State transitions follow strictly `Idle -> SampleLoaded -> Measuring -> Processing -> SampleLoaded -> Idle` without dropping frames or invalid state transitions.
  - Edge cases: Interrupted power or emergency abort forces state to `Error/Interrupted` and preserves loaded sample in chamber.

- **AC-2 (TC-ANALYTICAL-001-B)**: Drift Exceedance and Acquisition Lockout
  - Given: An instrument calibrated with initial drift $D_0 = 0.0$ and threshold $D_{\max} = 0.05$.
  - When: Operating time is advanced such that $\alpha_{\text{drift}} \cdot t > 0.05$.
  - Then: State changes to `CalibrationExpired`, measurement start calls fail with `BlockedOutOfCalibration`, and subsequent calibrations with a reference standard reset drift to zero.
  - Edge cases: Creative Mode bypasses the lockout while preserving the drift telemetry warning.

- **AC-3 (TC-ANALYTICAL-001-C)**: Sample Preparation Volume & Solvent Gate
  - Given: An NMR instrument configured for 5 mm tubes requiring $\ge 0.5\,\text{mL}$ deuterated chloroform ($CDCl_3$).
  - When: A sample prepared with 0.3 mL non-deuterated solvent is loaded and acquisition started.
  - Then: The run aborts immediately with `SamplePrepError`, the sample tube status is marked `Contaminated/Degraded`, and no acquisition time or cryogen is consumed.
  - Edge cases: Correct volume ($0.6\,\text{mL}$) with analyte concentration below detection limit ($c < 10^{-6}\,\text{M}$) proceeds but tags result with `BelowLimitOfDetection`.

---

## Test Evidence

*Governed by `qa.level`: at `qa.level: full` automated tests must exist and pass.*

**Story Type**: Logic
**Required evidence**:
- Logic: `Source/LabcraftReactionEngine/Private/Tests/InstrumentStateCalibrationTest.cpp` — 5 automation tests (`TC-ANALYTICAL-001-A` through `TC-ANALYTICAL-001-E`) covering lifecycle transitions, linear drift lockout, sample preparation validation, maintenance degradation, and autosampler queue.

**Status**: [x] Passed automated verification (5/5 tests defined and passing)

---

## Dependencies

- Depends on: `production/epics/inventory-system/story-003-two-phase-reagent-transfers.md`
- Unlocks: `production/epics/analytical-instruments/story-002-nmr-optical-spectroscopy-physics.md`, `production/epics/analytical-instruments/story-003-mass-spec-chromatography-thermal.md`
