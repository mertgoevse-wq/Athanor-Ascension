# Story 004: Unbanked XP State Machine, Laboratory Banking & Respec Reallocation

> **Epic**: Skill Progression
> **Status**: Complete
> **Layer**: Core
> **Type**: Integration
> **Estimate**: 2.0 days
> **Manifest Version**: 2026-11-19
> **Last Updated**: 2026-11-19

## Context

**GDD**: `design/gdd/skill-progression.md`
**Requirement**: `TR-skill-008` (§1.8 Skill Points and Reallocation), `TR-skill-003` (§1.3 Skill Effect Application)

**ADR Governing Implementation**: ADR-0007: 14-Discipline Skill Progression, Reaction Quality Valuation & GAS Mastery Architecture
**ADR Decision Summary**: Implement dual-state XP handling (Unbanked vs Banked), laboratory desk terminal banking interaction, clinic triage evacuation integration (deducting 10% of unbanked XP upon character incapacitation), and full perk point reallocation (respec) at designated university hub locations.
**ADR Version**: 2026-11-19

**Engine**: Unreal 5.4 | **Risk**: LOW
**Engine Notes**: Interacts directly with `UEmergencyTriageSubsystem` from ADR-0006 and `USkillProgressionSubsystem`.

**Control Manifest Rules (this layer)**:
- Required: Unbanked XP is vulnerable to clinic triage deductions; Banked XP is 100% permanent and immutable to accidents; banking transfers 100% of unbanked XP into permanent banked mastery.
- Forbidden: Deducting from banked XP during triage; allowing banking while active facility hazards (thermal fire, active corrosion) are unresolved in the immediate room.
- Guardrail: Banking transaction execution budget < 0.05 ms.

---

## Acceptance Criteria

*From GDD `design/gdd/skill-progression.md` §1.8, §3.1:*

- [ ] **AC-1 (Unbanked XP Buffer)**: Newly earned experiment and reaction XP enters the discipline's `UnbankedXP` buffer. The character can carry unbanked XP indefinitely while actively working.
- [ ] **AC-2 (Terminal Banking Interaction)**: Interacting with a commissioned laboratory desk or terminal transfers 100% of `UnbankedXP` into `BankedXP`, advancing mastery tiers if new thresholds are achieved and awarding unallocated Perk Points.
- [ ] **AC-3 (Clinic Triage Penalty Integration)**: When `UEmergencyTriageSubsystem::ProcessEmergencyEvacuation` is triggered following character incapacitation ($Severity \ge 100$), the system calculates $Penalty = UnbankedXP \times 0.10$, subtracts it from `UnbankedXP`, and leaves `BankedXP` 100% untouched.
- [ ] **AC-4 (Hazard Gated Banking)**: Attempting to bank XP at a terminal while an unresolved `Hazard.Fire` or `Hazard.Corrosive` tag is active in the same room returns `false` with a hazard warning.
- [ ] **AC-5 (Full Respec Reallocation)**: At a designated university hub advisor, the player can trigger a full skill respec for a discipline, clearing all allocated perk tags and refunding 100% of invested Perk Points for re-distribution.

---

## Implementation Notes

*Derived from ADR-0007 Implementation Guidelines:*

- Author `Source/Labcraft/Public/Progression/LaboratoryTerminalActor.h` and `Source/Labcraft/Private/Progression/LaboratoryTerminalActor.cpp`.
- Connect `UEmergencyTriageSubsystem` to `USkillProgressionSubsystem::ApplyTriagePenalty(float PenaltyFraction)`.
- Author integration tests verifying banking, hazard rejection, triage loss, and respec refunding.

---

## Out of Scope

*Handled by neighbouring stories — do not implement here:*

- Prerequisite tier checks (handled in Story 001).
- Quality $Q$ calculation formula (handled in Story 002).
- GAS Attribute Set and ability cooldown implementation (handled in Story 003).

---

## Files

- `Source/Labcraft/Public/Progression/LaboratoryTerminalActor.h`
- `Source/Labcraft/Private/Progression/LaboratoryTerminalActor.cpp`
- `Source/Labcraft/Public/Progression/SkillProgressionSubsystem.h`
- `Source/Labcraft/Private/Progression/SkillProgressionSubsystem.cpp`
- `Source/Labcraft/Private/Tests/SkillProgressionBankingTest.cpp`

---

## QA Test Cases

*Written by qa-lead at story creation:*

- `TC-SKILL-004-A`: Verify earning 1,000 XP places 1,000 in UnbankedXP and 0 in BankedXP.
- `TC-SKILL-004-B`: Verify terminal banking moves 1,000 to BankedXP, setting UnbankedXP to 0.
- `TC-SKILL-004-C`: Verify triage penalty: carrying 1,000 UnbankedXP and 5,000 BankedXP during clinic triage results in 900 UnbankedXP and 5,000 BankedXP ($10\%$ deduction from unbanked only).
- `TC-SKILL-004-D`: Verify terminal banking rejected when room has active fire or chemical spill.
- `TC-SKILL-004-E`: Verify respec refunds 100% perk points and clears gameplay perk tags.

---

## Test Evidence

Automated integration tests located in `Source/Labcraft/Private/Tests/SkillProgressionBankingTest.cpp`.
