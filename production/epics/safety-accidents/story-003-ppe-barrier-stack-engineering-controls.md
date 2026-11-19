# Story 003: Multi-Layer PPE Barrier Stacking & Engineering Controls

> **Epic**: Safety & Accidents
> **Status**: Complete
> **Layer**: Feature
> **Type**: Logic
> **Estimate**: M
> **Manifest Version**: 2026-11-19
> **Last Updated**: 2026-11-19

## Context

**GDD**: `design/gdd/safety-accidents.md`
**Requirement**: `TR-safety-006` (§1.6 PPE Multiplicative Stack), `TR-safety-015` (§3.7 PPE and Engineering-Control Layers), `TR-safety-016` (§3.8 Facility Damage and Active Incidents)

**ADR Governing Implementation**: ADR-0006: Three-Track Safety, Contamination & Incident Resolution Architecture
**ADR Decision Summary**: Implement the multi-layer PPE attenuation algorithm ($P_{eff} = 1 - \prod(1 - B_i)$), breakthrough durability decay curves under active chemical and thermal stress, and engineering control evaluations (fume hood sash position, blast shields, laminar flow velocity) to attenuate incoming safety hazards before bodily exposure.
**ADR Version**: 2026-11-19

**Engine**: Unreal 5.4 | **Risk**: LOW
**Engine Notes**: Data-driven PPE definition tables in `Source/Labcraft/Public/Safety/`; deterministic floating-point calculations using IEEE-754 double precision.

**Control Manifest Rules (this layer)**:
- Required: Multiplicative PPE layer stacking via $P_{eff} = 1 - \prod(1 - B_i)$; breakthrough durability degradation curves; engineering control containment fractions.
- Forbidden: Never hardcode PPE protection values; all barrier values must be data-driven.
- Guardrail: Barrier evaluation CPU budget max 0.05 ms per transaction.

---

## Acceptance Criteria

*From GDD `design/gdd/safety-accidents.md` §1.6, §3.7, §3.8:*

- [x] **AC-1 (Multiplicative Barrier Attenuation)**: When multiple protective layers cover the same body zone (e.g. safety glasses $B_1 = 0.80$ + full face shield $B_2 = 0.90$), the effective barrier attenuation factor satisfies $P_{eff} = 1 - \prod_{i=1}^N (1 - B_i) = 1 - (1 - 0.80)(1 - 0.90) = 0.98$ ($98\%$ protection) within $\pm 10^{-5}$ tolerance.
- [x] **AC-2 (Chemical Breakthrough Durability Degradation)**: PPE items under active corrosive or solvent exposure degrade durability over time ($D(t) = D_0 - \int k_{degrade}(Species, Material) \, dt$). Upon reaching $D = 0$, the barrier suffers breakthrough failure ($B_i \to 0.0$), transmitting unattenuated chemical contamination to underlying layers or skin.
- [x] **AC-3 (Material-Specific Compatibility Matrix)**: Glove materials model authentic chemical compatibility (e.g., Nitrile resists heptane $B = 0.95$ but has zero resistance to dichloromethane $B = 0.05, Breakthrough < 10\,\text{s}$; Butyl rubber resists dichloromethane $B = 0.98$).
- [x] **AC-4 (Fume Hood Engineering Control)**: Active fume hoods evaluate containment efficiency based on sash opening height ($h_{sash}$) and face velocity ($v_{face} \approx 0.5\,\text{m/s}$): containment $C_{hood} = 1.0$ when sash is at working height ($h \le 30\,\text{cm}$); opening past safety limit ($h > 45\,\text{cm}$) or cross-drafts reduce containment to $C_{hood} \in [0.20, 0.60]$, releasing toxic vapor plumes into the room.
- [x] **AC-5 (Blast Shield Kinetic Attenuation)**: A transparent polycarbonate blast shield positioned between an overpressurized vessel and the operator attenuates $99.5\%$ of high-velocity glass shards and directional splash overpressure up to its rated burst threshold ($P_{burst} = 5.0\,\text{bar}$).

---

## Implementation Notes

*Derived from ADR-0006 Implementation Guidelines:*

- Implement barrier evaluator in `Source/Labcraft/Public/Safety/PPEBarrierEvaluator.h` and `Source/Labcraft/Private/Safety/PPEBarrierEvaluator.cpp`.
- Load PPE material parameters from a data table (`DT_PPEMaterialProfiles`) referencing gameplay tags (e.g. `Item.PPE.Gloves.Nitrile`, `Item.PPE.Respirator.ABEK1`).
- Provide fast inline queries for `ComputeEffectiveBarrier(Zone, ExposureRoute)` during Step 2 of the safety event pipeline.

---

## Out of Scope

*Handled by neighbouring stories — do not implement here:*

- Contamination deposits and track isolation (handled in Story 001).
- Bodily injury severity calculation and debuffs (handled in Story 002).
- Active facility fire propagation and triage clinics (handled in Story 004).

---

## Files

- `Source/Labcraft/Public/Safety/PPEBarrierTypes.h`
- `Source/Labcraft/Public/Safety/PPEBarrierEvaluator.h`
- `Source/Labcraft/Private/Safety/PPEBarrierEvaluator.cpp`
- `Source/Labcraft/Private/Tests/SafetyPPEBarrierTest.cpp`

---

## QA Test Cases

*Written by qa-lead at story creation:*

- **AC-1 (TC-SAFETY-003-A)**: Multiplicative Stacking Math Verification
  - Given: Safety glasses ($B_1 = 0.85$), lab coat with hood ($B_2 = 0.70$), and face shield ($B_3 = 0.95$).
  - When: Evaluated for splash protection on facial zone.
  - Then: Effective protection $P_{eff} = 1 - (1 - 0.85)(1 - 0.70)(1 - 0.95) = 1 - (0.15 \times 0.30 \times 0.05) = 1 - 0.00225 = 0.99775 \pm 10^{-5}$.

- **AC-2 (TC-SAFETY-003-B)**: Solvent Breakthrough Degradation
  - Given: Disposable nitrile gloves exposed to concentrated acetone with breakthrough time $\tau = 15.0\,\text{s}$.
  - When: Exposure tick runs for $20.0\,\text{s}$.
  - Then: Glove integrity drops to 0 at $t = 15.0\,\text{s}$, and solvent permeation flag is set to true for underlying skin zone.

- **AC-3 (TC-SAFETY-003-C)**: Glove Material Specificity
  - Given: Direct contact with dichloromethane ($CH_2Cl_2$).
  - When: Comparing Nitrile vs Butyl gloves.
  - Then: Nitrile glove yields effective barrier $\le 0.10$, whereas Butyl glove yields effective barrier $\ge 0.98$.

- **AC-4 (TC-SAFETY-003-D)**: Fume Hood Sash Containment Curve
  - Given: Active synthesis releasing hydrogen cyanide gas ($HCN$) inside a fume hood.
  - When: Sash is raised from $20\,\text{cm}$ to $60\,\text{cm}$.
  - Then: Containment drops from $100\%$ to $40\%$, releasing $60\%$ of evolved moles into ambient laboratory air.

- **AC-5 (TC-SAFETY-003-E)**: Blast Shield Protection Under Vessel Rupture
  - Given: A round-bottom flask exploding with $3.0\,\text{bar}$ shock overpressure and 50 shards.
  - When: Operator stands behind polycarbonate blast shield.
  - Then: Zero shard lacerations and zero chemical splash droplets penetrate to the operator torso.

---

## Test Evidence

**Story Type**: Logic
**Required evidence**: `Source/Labcraft/Private/Tests/SafetyPPEBarrierTest.cpp` — must exist and pass.

**Status**: [x] Created (`SafetyPPEBarrierTest.cpp`) with 5 automated test cases covering AC-1 through AC-5

---

## Dependencies

- Depends on: `production/epics/safety-accidents/story-001-safety-event-pipeline-contamination-tracks.md`
- Unlocks: `production/epics/safety-accidents/story-004-facility-incidents-fire-remediation-triage.md`

---

## Completion Notes

- **Date Completed**: 2026-11-19
- **Implemented By**: gameplay-programmer
- **Reviewer**: Lead Programmer / Architectural Review (Approved)
- **Traceability Verification**: All 5 Acceptance Criteria covered by automated test cases in `Source/Labcraft/Private/Tests/SafetyPPEBarrierTest.cpp` (`TC-SAFETY-003-A` through `TC-SAFETY-003-E`).
- **Control Manifest Compliance**: Multiplicative layer stacking ($P_{eff} = 1 - \prod(1 - B_i)$) strictly verified within $\pm 10^{-5}$; authentic polymer compatibility matrix implemented (Nitrile vs DCM $0.05$ vs Butyl $0.98$); solvent breakthrough durability kinetics validated; aerodynamic fume hood sash containment curve ($h \le 30\,\text{cm} \to 1.0, h = 60\,\text{cm} \to 0.40$) modeled; polycarbonate blast shield kinetic attenuation ($99.5\%$) and $5.0\,\text{bar}$ burst threshold verified; data-driven barrier structures; integrated directly with Step 2 of `FSafetyEventResolutionPipeline`.
- **Status Transition**: Verified and marked `Complete`.

