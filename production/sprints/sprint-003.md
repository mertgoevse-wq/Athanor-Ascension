# Sprint 003 — 2026-11-19 to 2026-12-10

> **Gate PR-SPRINT**: REALISTIC (Verified by `producer` subagent)  
> **QA Plan**: `production/qa/qa-plan-sprint-003-2026-11-19.md` (Approved)  

## Sprint Goal
Implement and verify the complete Skill Progression & GAS Mastery system (14 discipline skill trees across 5 mastery tiers, 5-factor Reaction Quality evaluation, exponential XP scaling, Gameplay Ability System perk & attribute integration, and risk-reward unbanked/banked XP state machine).

## Goal Prerequisites
| Needed to show the goal | Status |
|-------------------------|--------|
| `UReactionEngineSubsystem` | exists (`Source/LabcraftReactionEngine/`) |
| `UGlasswareComponent` | exists (`Source/Labcraft/`) |
| `ULabcraftInventoryComponent` | exists (`Source/Labcraft/`) |
| `UEmergencyTriageSubsystem` | exists (`Source/Labcraft/Public/Safety/`) |
| `ULaboratoryCatalogSubsystem` | exists (`Source/Labcraft/Public/Laboratories/`) |
| Gameplay Ability System (`GAS`) Plugin | enabled in `Labcraft.uproject` |
| Automation test runner | exists (`Source/Labcraft/Private/Tests/`) |

## Capacity
- Total days: 15 working days (120 dev hours)
- Buffer (20%): 3.0 days (24 dev hours reserved for stabilization, bug fixes, and edge cases)
- Available: 12.0 days (96 net dev hours)
- Retro Velocity Factor (0.7x): ~8.4 effective days available (Planned: 8.0 days / 64 dev hours)

## Tasks

### Must Have (Critical Path)
| ID | Task | Agent/Owner | Est. Days | Dependencies | Acceptance Criteria |
|----|------|-------------|-----------|-------------|-------------------|
| 003-1 | [14-Discipline Trees, Mastery Tiers & Prerequisite Hierarchy](production/epics/skill-progression/story-001-discipline-trees-tier-hierarchy.md) | lead-programmer | 2.0 | None | 14 discrete discipline trees, 5-tier monotonic hierarchy (Novice $\to$ Grandmaster), prerequisite completion validation, credential tag gating, cross-discipline orthogonality, state serialization |
| 003-2 | [Reaction Quality Evaluation Engine & Exponential XP Curves](production/epics/skill-progression/story-002-reaction-quality-xp-curves.md) | systems-designer | 2.0 | 003-1 | 5-factor quality evaluation ($Q = 0.40Y + 0.30P + 0.15S + 0.10N + 0.05E$), raw XP calculation ($X_{raw} = B \cdot (Q/100) \cdot D \cdot M$), monotonic exponential tier threshold curves (1k to 500k), boundary clamping |
| 003-3 | [Gameplay Ability System (GAS) Perks, Attributes & Tier Abilities](production/epics/skill-progression/story-003-gas-ability-attribute-perks.md) | gameplay-programmer | 2.0 | 003-1, 003-2 | GAS `ULabcraftAttributeSet` attributes, passive tier perks (+10% to +50% XP, +1 to +5 slots, +10% to +40% yield retention), active abilities with cooldown gameplay tag enforcement, clean perk stacking |
| 003-4 | [Unbanked XP State Machine, Laboratory Banking & Respec Reallocation](production/epics/skill-progression/story-004-unbanked-xp-banking-respec.md) | lead-programmer | 2.0 | 003-1, 003-2, 003-3 | In-field unbanked XP accumulation, laboratory terminal banking interaction, clinic triage 10% unbanked XP deduction integration, hazard-gated banking rejection, full perk refund respec |

### Should Have
| ID | Task | Agent/Owner | Est. Days | Dependencies | Acceptance Criteria |
|----|------|-------------|-----------|-------------|-------------------|
| 003-5 | Skill Progression Journal & Tier Visualization Data Asset | ui-programmer | 1.0 | 003-1 | Data assets mapping discipline icons, descriptions, and lore blurbs for UI presentation |

### Nice to Have
| ID | Task | Agent/Owner | Est. Days | Dependencies | Acceptance Criteria |
|----|------|-------------|-----------|-------------|-------------------|
| 003-6 | Ambient Mastery Particle Glow on Lab Bench Workstations | technical-artist | 0.5 | 003-3 | Subtle workstation lighting cue upon reaching Grandmaster tier in a discipline |

## Carryover from Previous Sprint
| Task | Reason | New Estimate |
|------|--------|-------------|
| *None* | Sprint 002 delivered 100% of Must-Have stories and passed retrospective cleanly | N/A |

## Risks
| Risk | Probability | Impact | Mitigation |
|------|------------|--------|------------|
| GAS Initialization in Headless Test Harness | Medium | Low | Ensure unit tests initialize minimal mock `UAbilitySystemComponent` on dummy actors without requiring full player controller viewport spawning. |
| Floating-Point Drift in XP Accumulation | Low | Medium | Use 64-bit double precision for internal XP buffers and integer rounding for display values. |
| Cross-Discipline State Coupling | Low | High | Unit tests in 003-1 explicitly assert cross-discipline invariance. |

## Dependencies on External Factors
- Unreal Engine 5.4 Gameplay Ability System (`GameplayAbilities`, `GameplayTags`, `GameplayTasks` modules).

## Definition of Done for this Sprint
- [ ] All Must Have tasks completed (`003-1`, `003-2`, `003-3`, `003-4`)
- [ ] All tasks pass acceptance criteria
- [ ] QA plan exists (`production/qa/qa-plan-sprint-003-2026-11-19.md`, from `/qa-plan sprint`)
- [ ] All Logic/Integration stories have unit/integration tests in `Source/Labcraft/Private/Tests/`
- [ ] Smoke check passed (`/smoke-check sprint`)
- [ ] QA sign-off report: APPROVED or APPROVED WITH CONDITIONS (`/team-qa sprint`)
- [ ] No S1 or S2 bugs in delivered features
- [ ] Design documents updated for any deviations
- [ ] Code reviewed and committed
