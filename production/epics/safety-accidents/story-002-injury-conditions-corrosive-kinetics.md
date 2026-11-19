# Story 002: Six-Condition Injury System & Corrosive Exposure Kinetics

> **Epic**: Safety & Accidents
> **Status**: Complete
> **Layer**: Feature
> **Type**: Logic
> **Estimate**: M
> **Manifest Version**: 2026-11-19
> **Last Updated**: 2026-11-19

## Context

**GDD**: `design/gdd/safety-accidents.md`
**Requirement**: `TR-safety-002` (§1.2 Injury All Types), `TR-safety-012` (§3.4 Species-Specific Chemical Exposure), `TR-safety-013` (§3.5 Injury Conditions and Consequences), `TR-safety-014` (§3.6 Corrosive Contact Curve)

**ADR Governing Implementation**: ADR-0006: Three-Track Safety, Contamination & Incident Resolution Architecture
**ADR Decision Summary**: Implement the six bodily injury conditions (Thermal Burn, Chemical Corrosion, Inhalation Injury, Ocular Trauma, Glass Laceration, Systemic Toxicity) with species-aware chemical exposure evaluation, logarithmic tissue corrosion contact curves, and physical capability debuffs without ever collapsing into a shared health bar or permanent death.
**ADR Version**: 2026-11-19

**Engine**: Unreal 5.4 | **Risk**: LOW
**Engine Notes**: C++ structures within `Source/Labcraft/Public/Safety/`; integration with player attribute and input modulation components; strictly deterministic tick evaluation.

**Control Manifest Rules (this layer)**:
- Required: Six independent injury conditions; logarithmic corrosive contact curve; debuff modulation without permanent death.
- Forbidden: Never use a shared health bar or permanent death state; bodily injuries must never collapse into hit points.
- Guardrail: Max 0.1 ms per safety event resolution.

---

## Acceptance Criteria

*From GDD `design/gdd/safety-accidents.md` §1.2, §3.4, §3.5, §3.6:*

- [x] **AC-1 (Six Independent Injury Conditions)**: `USafetyStateComponent` maintains six separate injury condition records: Thermal Burn, Chemical Corrosion/Etch, Inhalation Injury, Ocular Trauma, Glass Laceration, and Acute Systemic Toxicity. Each condition tracks current severity ($0 - 100$), peak severity, onset timestamp, active exposure state, and debuff multipliers.
- [x] **AC-2 (Logarithmic Corrosive Contact Curve)**: Chemical corrosive injury severity progresses according to the contact kinetics formula $S_{corr}(t) = S_{max} \cdot \left(1 - \exp\left(-\frac{t}{\tau_{tissue}}\right)\right) \cdot \frac{C_{molar}}{C_{ref}}$, where time constant $\tau_{tissue}$ depends on chemical $pK_a$ / $pK_b$ and tissue resistance.
- [x] **AC-3 (Inhalation Vapor Plume Evaluation)**: When airborne toxic vapor concentration exceeds species threshold ($C_{vapor} > \text{IDLH}$), inhalation condition increments proportionally to breathing rate and exposure time, applying progressive stamina drain and vision peripheral vignette debuffs.
- [x] **AC-4 (Physical Capability Debuffs)**: High ocular injury severity ($S_{eye} > 40$) applies visual blur and target acquisition penalty; high dominant hand laceration or burn ($S_{hand} > 50$) introduces procedural pipette and glassware dexterity tremor jitter (amplitude scaling with severity).
- [x] **AC-5 (No-Game-Over Incapacitation Threshold)**: When any condition severity reaches $100$ (or cumulative systemic toxicity reaches critical threshold), the character transitions to `EPlayerConsciousnessState::Incapacitated`, dispatching an `OnPlayerIncapacitated` event for emergency clinical triage rather than displaying a death screen or resetting level state.

---

## Implementation Notes

*Derived from ADR-0006 Implementation Guidelines:*

- Implement condition evaluator in `Source/Labcraft/Private/Safety/InjuryConditionEvaluator.cpp`.
- Map chemical species IDs to toxicity records using the chemical database functional group flags (e.g. `Acidic`, `Basic`, `Lachrymator`, `Oxidizer`, `Neurotoxic`).
- Ensure visual and dexterity debuffs expose normalized floats ($[0.0, 1.0]$) consumable by UMG HUD widgets and camera post-process materials.

---

## Out of Scope

*Handled by neighbouring stories — do not implement here:*

- Initial safety event dispatch and contamination deposits (handled in Story 001).
- Multi-layer PPE barrier stacking formulas and breakthrough curves (handled in Story 003).
- Facility runaway fires, emergency shower wash stations, and clinic triage transport (handled in Story 004).

---

## Files

- `Source/Labcraft/Public/Safety/InjuryConditionTypes.h`
- `Source/Labcraft/Public/Safety/InjuryConditionEvaluator.h`
- `Source/Labcraft/Private/Safety/InjuryConditionEvaluator.cpp`
- `Source/Labcraft/Private/Tests/SafetyInjuryTest.cpp`

---

## QA Test Cases

*Written by qa-lead at story creation:*

- **AC-1 (TC-SAFETY-002-A)**: Six-Condition State Tracking
  - Given: A player character with fresh safety state.
  - When: Evaluated for condition presence.
  - Then: Exactly 6 distinct condition records exist, each initialized with `Severity = 0.0`, `bIsActive = false`, and independent debuff structs.

- **AC-2 (TC-SAFETY-002-B)**: Corrosive Contact Curve Verification
  - Given: Dermal exposure to $12\,\text{M}\ \text{HCl}$ with $\tau_{tissue} = 10.0\,\text{s}$ and $S_{max} = 100$.
  - When: Evaluated at $t = 10.0\,\text{s}$ ($1 - e^{-1} \approx 0.632$).
  - Then: Corrosive severity equals $63.2 \pm 0.5$, demonstrating correct exponential asymptotic saturation.

- **AC-3 (TC-SAFETY-002-C)**: Inhalation Vapor Exposure
  - Given: Ambient chlorine vapor at $50\,\text{ppm}$ exceeding IDLH threshold ($10\,\text{ppm}$).
  - When: Player breathes unmasked for $5.0\,\text{s}$.
  - Then: Inhalation condition severity increases by calculated dose, triggering stamina depletion rate increase ($+150\%$).

- **AC-4 (TC-SAFETY-002-D)**: Hand Tremor Dexterity Modulation
  - Given: Dominant hand burn severity $S_{hand} = 60.0$.
  - When: Querying pipette placement precision via `GetDexterityTremorAmplitude`.
  - Then: Tremor jitter amplitude returns non-zero offset proportional to $(60.0 - 50.0) / 50.0$, applying $\pm 12\,\text{px}$ spatial cursor jitter.

- **AC-5 (TC-SAFETY-002-E)**: Incapacitation vs Game Over Verification
  - Given: Acute chemical exposure driving systemic toxicity severity to $100.0$.
  - When: Condition tick updates.
  - Then: Player enters Incapacitated state, game loop continues ticking without pausing or reloading, and `OnPlayerIncapacitated` is broadcast.

---

## Test Evidence

**Story Type**: Logic
**Required evidence**: `Source/Labcraft/Private/Tests/SafetyInjuryTest.cpp` — must exist and pass.

**Status**: [x] Created (`SafetyInjuryTest.cpp`) with 5 automated test cases covering AC-1 through AC-5

---

## Dependencies

- Depends on: `production/epics/safety-accidents/story-001-safety-event-pipeline-contamination-tracks.md`
- Unlocks: `production/epics/safety-accidents/story-004-facility-incidents-fire-remediation-triage.md`

---

## Completion Notes

- **Date Completed**: 2026-11-19
- **Implemented By**: lead-programmer
- **Reviewer**: Lead Programmer / Architectural Review (Approved)
- **Traceability Verification**: All 5 Acceptance Criteria covered by automated test cases in `Source/Labcraft/Private/Tests/SafetyInjuryTest.cpp` (`TC-SAFETY-002-A` through `TC-SAFETY-002-E`).
- **Control Manifest Compliance**: Six independent injury condition records implemented; logarithmic tissue corrosion contact curves ($S_{corr} = S_{max}(1 - e^{-t/\tau})\frac{C}{C_{ref}}$) verified; physical capability debuffs (dexterity tremor jitter, ocular visual blur, respiratory stamina drain) active; strictly no shared health bar or permadeath state — reaching critical severity transitions to `Incapacitated` for fail-safe clinical triage.
- **Status Transition**: Verified and marked `Complete`.

