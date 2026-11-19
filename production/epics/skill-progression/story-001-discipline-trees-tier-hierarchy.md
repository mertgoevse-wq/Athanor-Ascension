# Story 001: 14-Discipline Trees, Mastery Tiers & Prerequisite Hierarchy

> **Epic**: Skill Progression
> **Status**: Complete
> **Layer**: Core
> **Type**: Logic
> **Estimate**: 2.0 days
> **Manifest Version**: 2026-11-19
> **Last Updated**: 2026-11-19

## Context

**GDD**: `design/gdd/skill-progression.md`
**Requirement**: `TR-skill-001` (§1.1 Novice Tier XP), `TR-skill-002` (§1.2 Tier Advancement), `TR-skill-005` (§1.5 Skill Trees (14 × 5 tiers)), `TR-skill-007` (§1.7 Tier-based Unlocks)

**ADR Governing Implementation**: ADR-0007: 14-Discipline Skill Progression, Reaction Quality Valuation & GAS Mastery Architecture
**ADR Decision Summary**: Implement 14 independent discipline skill trees across 5 tiers (Novice, Adept, Expert, Master, Grandmaster) with deterministic prerequisite checks, credential gating, and tier advancement events.
**ADR Version**: 2026-11-19

**Engine**: Unreal 5.4 | **Risk**: LOW
**Engine Notes**: ISO C++20 data structures and enums in `Source/Labcraft/Public/Progression/`; zero heap allocations on prerequisite queries.

**Control Manifest Rules (this layer)**:
- Required: Strict discipline isolation; tier advancement requires completion of previous tier prerequisites; monotonic tier indexing [1..5].
- Forbidden: Never bypass tier prerequisites; advancing one discipline must never alter progress in another discipline.
- Guardrail: Query execution budget < 0.05 ms per prerequisite validation check.

---

## Acceptance Criteria

*From GDD `design/gdd/skill-progression.md` §1.1, §1.2, §1.5, §1.7:*

- [ ] **AC-1 (14 Discrete Discipline Trees)**: The system defines and independently tracks all 14 laboratory disciplines (`OrganicChemistry`, `InorganicSynthesis`, `PhysicalThermodynamics`, `AnalyticalSpectrometry`, `Biochemistry`, `Radiochemistry`, `Astrochemistry`, `HighPressurePyrotechnics`, `Microfluidics`, `MaterialsScience`, `ChemicalEngineering`, `ComputationalCheminformatics`, `ArcheologicalAlchemy`, `SpagyricAlchemical`).
- [ ] **AC-2 (Five-Tier Monotonic Hierarchy)**: Each discipline tree contains exactly 5 sequential mastery tiers (`Novice = 1`, `Adept = 2`, `Expert = 3`, `Master = 4`, `Grandmaster = 5`). Tier advancement occurs monotonically with no skipping.
- [ ] **AC-3 (Prerequisite Validation & Credential Gating)**: Advancing to Tier $N$ ($N \ge 2$) strictly requires Tier $N-1$ mastery completion and possessing the corresponding laboratory credential Gameplay Tag (e.g. `Credential.Radiochemistry.Adept`). Advancing without prerequisite returns `false` and leaves tier unchanged.
- [ ] **AC-4 (Discipline Independence Invariance)**: Earning XP, advancing tiers, or unlocking perks in discipline $A$ (e.g. `OrganicChemistry`) results in exactly 0.0 change to banked XP, unbanked XP, or current tier in discipline $B$ (e.g. `Radiochemistry`).
- [ ] **AC-5 (State Serialization & Reset)**: Each discipline progress record can be serialized to a clean JSON/binary archive and restored identically with zero state drift or floating-point truncation.

---

## Implementation Notes

*Derived from ADR-0007 Implementation Guidelines:*

- Author `Source/Labcraft/Public/Progression/SkillProgressionTypes.h` declaring `EDisciplineSkillTree`, `EDisciplineMasteryTier`, `FDisciplineProgressRecord`, and `FDisciplinePrerequisiteSpec`.
- Implement `USkillProgressionSubsystem` in `Source/Labcraft/Public/Progression/SkillProgressionSubsystem.h` and `Source/Labcraft/Private/Progression/SkillProgressionSubsystem.cpp`.
- Validate all prerequisite checks via pure static or subsystem methods that do not allocate heap memory.

---

## Out of Scope

*Handled by neighbouring stories — do not implement here:*

- Reaction Quality $Q$ formula and XP gain math (handled in Story 002).
- GAS Attribute Set and active ability perk bindings (handled in Story 003).
- Terminal banking interactions and clinic triage unbanked XP penalties (handled in Story 004).

---

## Files

- `Source/Labcraft/Public/Progression/SkillProgressionTypes.h`
- `Source/Labcraft/Public/Progression/SkillProgressionSubsystem.h`
- `Source/Labcraft/Private/Progression/SkillProgressionSubsystem.cpp`
- `Source/Labcraft/Private/Tests/SkillProgressionHierarchyTest.cpp`

---

## QA Test Cases

*Written by qa-lead at story creation:*

- `TC-SKILL-001-A`: Verify all 14 disciplines initialize at Tier 1 (Novice) with 0.0 XP.
- `TC-SKILL-001-B`: Verify prerequisite gating: attempt advancing to Adept without Novice completion returns `false`.
- `TC-SKILL-001-C`: Verify credential tag requirement: Adept advancement fails if player lacks `Credential.<Discipline>.Adept`.
- `TC-SKILL-001-D`: Verify cross-discipline independence: maxing Organic Chemistry leaves all other 13 disciplines at pristine baseline.
- `TC-SKILL-001-E`: Serialization round-trip test asserting identical state restoration.

---

## Test Evidence

Automated unit tests located in `Source/Labcraft/Private/Tests/SkillProgressionHierarchyTest.cpp`.
