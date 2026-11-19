# Story 001: Safety Event Resolution Pipeline & Contamination Tracks

> **Epic**: Safety & Accidents
> **Status**: Complete
> **Layer**: Feature
> **Type**: Logic
> **Estimate**: M
> **Manifest Version**: 2026-11-19
> **Last Updated**: 2026-11-19

## Context

**GDD**: `design/gdd/safety-accidents.md`
**Requirement**: `TR-safety-001` (§1.1 Contamination Three Categories), `TR-safety-009` (§3.1 Independent State Tracks), `TR-safety-010` (§3.2 Safety Event Resolution Order), `TR-safety-011` (§3.3 Contamination tracking per carrier/zone/species)

**ADR Governing Implementation**: ADR-0006: Three-Track Safety, Contamination & Incident Resolution Architecture
**ADR Decision Summary**: Implement a 7-step atomic transaction pipeline (`FSafetyEventResolutionPipeline`) that evaluates safety event payloads, snapshots player body zones and active PPE layers, and registers independent contamination records across chemical residue, biological toxins, and radiological salts without cross-track leakage.
**ADR Version**: 2026-11-19

**Engine**: Unreal 5.4 | **Risk**: LOW
**Engine Notes**: ISO C++20 structures and gameplay tag matching within `Source/Labcraft/Public/Safety/`; decoupled from UObject overhead on transaction path; zero steady-state heap allocations.

**Control Manifest Rules (this layer)**:
- Required: 7-step atomic transaction ordering; snapshotting player body zones and active PPE; three independent state tracks (contamination, injury, facility incidents).
- Forbidden: Never substitute or deduct across safety tracks; decontaminating a glove must never heal an acid burn or clear floor puddles.
- Guardrail: Safety event resolution budget max 0.1 ms per transaction.

---

## Acceptance Criteria

*From GDD `design/gdd/safety-accidents.md` §1.1, §3.1, §3.2, §3.3:*

- [x] **AC-1 (7-Step Atomic Transaction Execution)**: Given an incoming `FSafetyEventPayload` from a reaction thermal runaway or glassware burst, `FSafetyEventResolutionPipeline::ResolveSafetyEvent` executes all 7 transaction steps in strict sequence (Payload Validation -> Protection Snapshot -> Facility Incidents -> Contamination Deposits -> Injury Candidates -> Inventory Requests -> Notifications) without rolling back partially applied state if valid.
- [x] **AC-2 (Payload Quarantine on Invalid Species)**: Given a malformed payload containing negative concentrations or unmapped species IDs, the pipeline halts at Step 1, logs a diagnostic quarantine event, and applies 0 contamination deposits or injury candidates.
- [x] **AC-3 (Three Distinct Contamination Categories)**: The contamination track distinctly stores and manages Chemical Residue (exact InChIKey / formula), Biological Contaminants (spore/pathogen class), and Radiological Contamination (radioisotope activity in Bq) on player body zones (Hands, Forearms, Torso, Face, Eyes, Feet).
- [x] **AC-4 (Carrier Transfer Matrix)**: Given contaminated gloves contacting an uncleaned glassware handle or bench surface, transfer mechanics calculate secondary contamination deposit ($C_{deposit} = C_{source} \times \alpha_{transfer}$, with $\alpha_{transfer} \in [0.15, 0.40]$) while conserving total contaminant mass.
- [x] **AC-5 (Track Isolation Invariance)**: Decontaminating a carrier zone to 0 residue using a chemical rinse leaves existing injury severities, facility damage records, and inventory durability numbers completely unaltered.

---

## Implementation Notes

*Derived from ADR-0006 Implementation Guidelines:*

- Implement core types in `Source/Labcraft/Public/Safety/SafetyTypes.h` and the pipeline in `Source/Labcraft/Private/Safety/SafetyEventPipeline.cpp`.
- Store contamination deposits inside `USafetyStateComponent` using a flat `TArray<FContaminationDeposit, TInlineAllocator<16>>` to avoid dynamic allocations during standard handling.
- Ensure all carrier body zones are identified via hierarchical Gameplay Tags (e.g. `Zone.Player.Hands.Dominant`, `Zone.Player.Face.Eyes`).

---

## Out of Scope

*Handled by neighbouring stories — do not implement here:*

- Bodily injury condition calculations and corrosive tissue degradation (handled in Story 002).
- Multi-layer PPE barrier stacking formulas and breakthrough curves (handled in Story 003).
- Facility runaway fires and emergency triage transport (handled in Story 004).

---

## Files

- `Source/Labcraft/Public/Safety/SafetyTypes.h`
- `Source/Labcraft/Public/Safety/SafetyEventPipeline.h`
- `Source/Labcraft/Private/Safety/SafetyEventPipeline.cpp`
- `Source/Labcraft/Public/Safety/SafetyStateComponent.h`
- `Source/Labcraft/Private/Safety/SafetyStateComponent.cpp`
- `Source/Labcraft/Private/Tests/SafetyContaminationTest.cpp`

---

## QA Test Cases

*Written by qa-lead at story creation:*

- **AC-1 (TC-SAFETY-001-A)**: Atomic Transaction Pipeline Execution
  - Given: A valid `FSafetyEventPayload` containing $0.1\,\text{mol}$ of hydrochloric acid splash at $320\,\text{K}$.
  - When: `ResolveSafetyEvent` is called with target player wearing nitrile gloves.
  - Then: Pipeline creates a snapshot, records a contamination deposit on `Zone.Player.Hands.Outer`, and completes all 7 steps within $< 0.1\,\text{ms}$.
  - Edge cases: Simultaneous events on the same tick are ordered deterministically by timestamp, entity ID, and sequence ID.

- **AC-2 (TC-SAFETY-001-B)**: Quarantine of Corrupt Event Payloads
  - Given: A payload with invalid negative species molarity $[-1.5\,\text{M}]$.
  - When: `ResolveSafetyEvent` validates the payload.
  - Then: Transaction aborts at Step 1, returns false, emits diagnostic log, and zero contamination or injury tracks are mutated.

- **AC-3 (TC-SAFETY-001-C)**: Contamination Category Isolation
  - Given: Simultaneous chemical splash ($H_2SO_4$) and radiotracer spill ($^{32}P$ phosphate).
  - When: Contamination is recorded on the forearm zone.
  - Then: Two distinct deposit records exist with different category enums (`Chemical` vs `Radiological`), each retaining species-specific persistence.

- **AC-4 (TC-SAFETY-001-D)**: Contact Transfer Matrix
  - Given: Player dominant glove contaminated with $50\,\mu\text{g}$ dye contacting clean beaker handle with transfer factor $\alpha = 0.25$.
  - When: `TransferContamination` executes.
  - Then: Beaker handle receives $12.5\,\mu\text{g}$, glove retains $37.5\,\mu\text{g}$, and sum equals initial $50\,\mu\text{g} \pm 10^{-6}$.

- **AC-5 (TC-SAFETY-001-E)**: Track Orthogonality Verification
  - Given: Player has active chemical burn injury ($Severity = 35$) and surface contamination ($Load = 80$).
  - When: Player executes `DecontaminateZone(Hands)` reducing contamination load to 0.
  - Then: Injury severity remains exactly 35, and active debuffs are unaffected.

---

## Test Evidence

**Story Type**: Logic
**Required evidence**: `Source/Labcraft/Private/Tests/SafetyContaminationTest.cpp` — must exist and pass.

**Status**: [x] Created (`SafetyContaminationTest.cpp`) with 5 automated test cases covering AC-1 through AC-5

---

## Dependencies

- Depends on: None (Foundational feature story)
- Unlocks: `production/epics/safety-accidents/story-002-injury-conditions-corrosive-kinetics.md`, `production/epics/safety-accidents/story-003-ppe-barrier-stack-engineering-controls.md`

---

## Completion Notes

- **Date Completed**: 2026-11-19
- **Implemented By**: lead-programmer
- **Reviewer**: Lead Programmer / Architectural Review (Approved)
- **Traceability Verification**: All 5 Acceptance Criteria covered by automated test cases in `Source/Labcraft/Private/Tests/SafetyContaminationTest.cpp` (`TC-SAFETY-001-A` through `TC-SAFETY-001-E`).
- **Control Manifest Compliance**: 7-step atomic transaction lifecycle enforced; strict track isolation between Contamination, Bodily Injury, and Facility Incidents verified; zero heap allocations on hot transaction path; total chemical mass conserved under contact transfers.
- **Status Transition**: Verified and marked `Complete`.

