# Epic: Skill Progression

> **Layer**: Core
> **GDD**: design/gdd/skill-progression.md
> **Architecture Module**: Labcraft
> **Status**: Ready
> **Stories**: 4 stories (0/4 Complete)

## Overview

The Skill Progression epic establishes the 14 discipline skill trees across 5 mastery tiers (Novice, Adept, Expert, Master, Grandmaster). It translates authentic experimental outcomes into RPG advancement via an objective Reaction Quality formula ($Q = 0.40Y + 0.30P + 0.15S + 0.10N + 0.05E$), integrates with the Gameplay Ability System (GAS) for attribute buffs and active abilities, and enforces risk-reward through an unbanked/banked XP state machine that penalizes catastrophic accidents (10% unbanked XP triage loss) while protecting banked permanent mastery.

## Governing ADRs

| ADR | Decision Summary | Engine Risk |
|-----|------------------|-------------|
| ADR-0007 | 14-Discipline Skill Progression, Reaction Quality Valuation & GAS Mastery Architecture | LOW |

## Scope

- 14 discipline skill trees (`EDisciplineSkillTree`) matching the 14 laboratory disciplines.
- 5-tier mastery hierarchy (`Novice`, `Adept`, `Expert`, `Master`, `Grandmaster`) with strict prerequisite gating.
- Reaction Quality calculation ($Q = 0.40Y + 0.30P + 0.15S + 0.10N + 0.05E$) evaluating chemical yield, purity, thermodynamic stability, novelty, and experimental rigor.
- Raw and scaled XP curves ($X_{raw} = B \cdot (Q/100) \cdot D \cdot M$) with difficulty weights and time bonuses.
- Gameplay Ability System (`GAS`) integration via `ULabcraftAttributeSet`, passive attribute buffs (yield bonuses, slot unlocks, XP multipliers), and active cooldown-managed abilities.
- Dual-state unbanked vs banked XP buffer, laboratory desk banking interaction, clinic triage deduction (10% unbanked XP loss), and full perk reallocation (respec).

## Stories

| # | Story | Type | Status | ADR |
|---|-------|------|--------|-----|
| 001 | [14-Discipline Trees, Mastery Tiers & Prerequisite Hierarchy](story-001-discipline-trees-tier-hierarchy.md) | Logic | Ready | ADR-0007 |
| 002 | [Reaction Quality Evaluation Engine & Exponential XP Curves](story-002-reaction-quality-xp-curves.md) | Logic | Ready | ADR-0007 |
| 003 | [Gameplay Ability System (GAS) Perks, Attributes & Tier Abilities](story-003-gas-ability-attribute-perks.md) | Logic | Ready | ADR-0007 |
| 004 | [Unbanked XP State Machine, Laboratory Banking & Respec Reallocation](story-004-unbanked-xp-banking-respec.md) | Integration | Ready | ADR-0007 |

## Definition of Done

- Every story implemented, reviewed, and closed with `/story-done`
- Every acceptance criterion of `design/gdd/skill-progression.md` verified
- Logic and Integration stories have passing tests in the test root (`Source/Labcraft/Private/Tests/`)
- Zero regression against Reaction Engine, Inventory System, or Safety Subsystems
