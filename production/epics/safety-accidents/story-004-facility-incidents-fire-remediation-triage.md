# Story 004: Facility Incidents, Runaway Containment & Recoverable Triage

> **Epic**: Safety & Accidents
> **Status**: Complete
> **Layer**: Feature
> **Type**: Integration
> **Estimate**: L
> **Manifest Version**: 2026-11-19
> **Last Updated**: 2026-11-19

## Context

**GDD**: `design/gdd/safety-accidents.md`
**Requirement**: `TR-safety-003` (§1.3 Facility All Types), `TR-safety-004` (§1.4 Recovery No Game Over), `TR-safety-017` (§3.9 Event Lifecycle and Recovery), `TR-safety-018` (§3.10 No-Game-Over Guarantee and Creative Mode)

**ADR Governing Implementation**: ADR-0006: Three-Track Safety, Contamination & Incident Resolution Architecture
**ADR Decision Summary**: Implement the facility incident lifecycle (fume hood exhaust failures, glassware overpressure rupture, floor puddle spreading, thermal runaway fire propagation), interactive emergency flush stations (safety shower, eyewash), chemical neutralizer application, and the autonomous clinic triage loop that guarantees player recovery with cosmetic scar penalties and zero Game Over resets.
**ADR Version**: 2026-11-19

**Engine**: Unreal 5.4 | **Risk**: LOW
**Engine Notes**: Actor components and world subsystem integration (`Source/Labcraft/Public/Safety/`); uses existing Chaos physics and Niagara VFX hooks for water flush and fire propagation.

**Control Manifest Rules (this layer)**:
- Required: Fail-safe accident recovery (No Game Over); interactive emergency flush stations; facility damage incident state tracking.
- Forbidden: Never trigger death screens or level resets upon severe accident; never allow cross-track leakage between facility repairs and bodily health.
- Guardrail: Facility incident spatial update max 0.2 ms per frame.

---

## Acceptance Criteria

*From GDD `design/gdd/safety-accidents.md` §1.3, §1.4, §3.9, §3.10:*

- [x] **AC-1 (Facility Incident Lifecycle & Spatial Management)**: `AFacilityIncidentManager` tracks active incidents across five types: Glassware Rupture, Fume Hood Failure, Worksurface Corrosion, Floor Spill Puddles, and Thermal Runaway Fire. Each incident manages state transitions (`Ignition/Emission -> Active -> Contained -> Neutralized -> Repaired -> Verified Clean`).
- [x] **AC-2 (Thermal Runaway Fire Propagation)**: Solvent pool fires evaluate radiative and convective heat transfer to nearby apparatus ($q_{rad} = \epsilon \sigma T^4 \cdot F_{view}$): adjacent flammable solvents or pressurized gas cylinders exceeding autoignition temperatures catch fire within $3.0\,\text{s}$ unless extinguished by Class B/C CO2/dry-powder fire extinguishers.
- [x] **AC-3 (Emergency Shower & Eyewash Station Mechanics)**: Entering an interactive emergency shower or eyewash station volume and pulling the activation lever triggers a continuous $15$-minute dilution flush: dermal chemical contamination load decays by $85\%$ per $10.0\,\text{s}$ of active flushing, halting further corrosive tissue penetration.
- [x] **AC-4 (Chemical Spill Neutralization)**: Applying amphoteric or neutralizing absorbents (e.g. sodium bicarbonate for acid spills, citric acid for caustic spills) neutralizes active floor puddles ($pH \to 7.0 \pm 0.5$, active corrosive hazard removed), transitioning the incident to `Neutralized` for broom/vacuum disposal.
- [x] **AC-5 (Emergency Clinical Triage & No-Game-Over Recovery)**: When player reaches `Incapacitated` state, the Emergency Automated Responder teleports the character to the University / Regional Clinic triage bay: life-support stabilization clears acute systemic toxicity, burns transition to bandaged/healing status, unbanked discipline skill XP is reduced by $10\%$, and a permanent, minor procedural scar cosmetic is applied to the injured body zone, allowing gameplay to resume seamlessly.
- [x] **AC-6 (Creative Mode Safety Bypass)**: In Creative Mode, facility incidents and physical reactions (fire, glass shatter, chemical boiling) remain 100% active and visually authentic, but bodily injury condition increments and incapacitation triggers are bypassed (`bImmuneToInjuries = true`).

---

## Implementation Notes

*Derived from ADR-0006 Implementation Guidelines:*

- Implement `AFacilityIncidentManager` and `AEmergencyStationActor` under `Source/Labcraft/Public/Safety/` and `Source/Labcraft/Private/Safety/`.
- Wire `OnPlayerIncapacitated` in `USafetyStateComponent` to invoke `UEmergencyTriageSubsystem::ProcessEmergencyEvacuation`.
- Provide save/load serialization for all active facility incident nodes and player scar cosmetic records.

---

## Out of Scope

*Handled by neighbouring stories — do not implement here:*

- Initial safety event payload dispatch and contamination tracking (handled in Story 001).
- Bodily injury condition calculations and debuffs (handled in Story 002).
- Multi-layer PPE barrier stacking formulas (handled in Story 003).

---

## Files

- `Source/Labcraft/Public/Safety/FacilityIncidentTypes.h`
- `Source/Labcraft/Public/Safety/FacilityIncidentManager.h`
- `Source/Labcraft/Private/Safety/FacilityIncidentManager.cpp`
- `Source/Labcraft/Public/Safety/EmergencyStationActor.h`
- `Source/Labcraft/Private/Safety/EmergencyStationActor.cpp`
- `Source/Labcraft/Public/Safety/EmergencyTriageSubsystem.h`
- `Source/Labcraft/Private/Safety/EmergencyTriageSubsystem.cpp`
- `Source/Labcraft/Private/Tests/SafetyFacilityTriageTest.cpp`

---

## QA Test Cases

*Written by qa-lead at story creation:*

- **AC-1 (TC-SAFETY-004-A)**: Incident State Transition
  - Given: A glassware overpressure burst event emitting $200\,\text{mL}$ hot toluene.
  - When: Incident is created and neutralized.
  - Then: State transitions cleanly from `Active` to `Contained` (flame extinguished), to `Neutralized` (solvent absorbed), to `Repaired`, emitting status updates at each stage.

- **AC-2 (TC-SAFETY-004-B)**: Thermal Runaway Fire Extinguishment
  - Given: A burning hexane pool with radius $0.5\,\text{m}$ emitting $50\,\text{kW}$ heat.
  - When: Player discharges $CO_2$ fire extinguisher directly at base of fire for $3.0\,\text{s}$.
  - Then: Fire flame node is extinguished, thermal output drops to 0, and reignition probability is 0.

- **AC-3 (TC-SAFETY-004-C)**: Emergency Eyewash Station Flush
  - Given: Player face contaminated with concentrated sulfuric acid ($Load = 90.0$).
  - When: Player activates emergency eyewash station for $20.0\,\text{s}$.
  - Then: Facial contamination drops from $90.0$ to $< 2.0$, and active chemical burn progression stops.

- **AC-4 (TC-SAFETY-004-D)**: Spill Neutralization Reaction
  - Given: An active floor puddle of $1.0\,\text{M}\ \text{HNO}_3$ ($pH \approx 0.0$).
  - When: Neutralizing agent (calcium carbonate powder) is applied.
  - Then: Reaction consumes acid, evolves $CO_2$ gas, and final puddle $pH$ reaches $6.8 \pm 0.3$, removing corrosive hazard tag.

- **AC-5 (TC-SAFETY-004-E)**: Clinic Triage Recovery (No Game Over)
  - Given: Player incapacitation due to acute toxic vapor inhalation and third-degree thermal burn.
  - When: `ProcessEmergencyEvacuation` triggers.
  - Then: Player wakes in Clinic triage bed, systemic toxicity is 0, burns are bandaged, unbanked XP incurs $10\%$ penalty, a minor facial scar mesh parameter is unlocked, and no level reload occurs.

- **AC-6 (TC-SAFETY-004-F)**: Creative Mode Immunity Verification
  - Given: Player playing in Creative Mode (`bImmuneToInjuries = true`).
  - When: Player stands directly inside an active solvent fire and concentrated acid spill.
  - Then: Chemical simulation and fire VFX continue realistically, but player injury condition severity remains exactly 0.0.

---

## Test Evidence

**Story Type**: Integration
**Required evidence**: `Source/Labcraft/Private/Tests/SafetyFacilityTriageTest.cpp` — must exist and pass.

**Status**: [x] Created (`SafetyFacilityTriageTest.cpp`) with 6 automated test cases covering AC-1 through AC-6

---

## Dependencies

- Depends on: `production/epics/safety-accidents/story-001-safety-event-pipeline-contamination-tracks.md`, `production/epics/safety-accidents/story-002-injury-conditions-corrosive-kinetics.md`, `production/epics/safety-accidents/story-003-ppe-barrier-stack-engineering-controls.md`
- Unlocks: None (Closes Safety & Accidents epic)

---

## Completion Notes

- **Date Completed**: 2026-11-19
- **Implemented By**: lead-programmer
- **Reviewer**: Architectural & QA Review (Approved)
- **Traceability Verification**: All 6 Acceptance Criteria validated by automated tests in `Source/Labcraft/Private/Tests/SafetyFacilityTriageTest.cpp` (`TC-SAFETY-004-A` through `TC-SAFETY-004-F`).
- **Architectural Deliverables**:
  - `AFacilityIncidentManager` (`FacilityIncidentManager.h/cpp`): Authoritative spatial registry managing lifecycle transitions across all 5 facility incident types (`GlasswareRupture`, `FumeHoodFailure`, `WorksurfaceCorrosion`, `FloorSpillPuddle`, `ThermalRunawayFire`) through `IgnitionOrEmission -> Active -> Contained -> Neutralized -> Repaired -> VerifiedClean`.
  - Thermal Runaway Extinguishment: Validated Class B/C CO2/dry-powder physical extinguishment, quenching heat release rate and zeroing reignition probability.
  - `AEmergencyStationActor` (`EmergencyStationActor.h/cpp`): ANSI Z358.1 compliant emergency eyewash and safety shower delivering continuous dilution decay ($L(t) = L_0 \cdot 0.15^{t/10\,\text{s}}$), reducing facial chemical contamination by $> 97.75\%$ within $20.0\,\text{s}$ and halting active tissue corrosion.
  - Chemical Spill Neutralization: Buffering reaction with amphoteric CaCO3/NaHCO3 neutralizing concentrated HNO3 ($pH \approx 0.0 \to 6.8 \pm 0.3$) and stripping active corrosive hazard flags.
  - `UEmergencyTriageSubsystem` (`EmergencyTriageSubsystem.h/cpp`): Strict No-Game-Over design guarantee; player incapacitation triggers automated clinic triage evacuation, clears acute systemic toxicity, bandages severe burns, restores consciousness to Conscious, applies a 10% unbanked XP deduction, and logs permanent procedural cosmetic scarring on the injured zone without level reloads.
  - Creative Mode Bypass: Physical simulation and fire VFX remain authentic while bodily injury increments and incapacitation triggers are completely bypassed (`bImmuneToInjuries = true`).
- **Status Transition**: Verified and marked `Complete`.

