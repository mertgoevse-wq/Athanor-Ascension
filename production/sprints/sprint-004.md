# Sprint 004 — 2026-11-19 to 2026-12-10

> **Gate PR-SPRINT**: REALISTIC (Verified by `producer` subagent)  
> **QA Plan**: `production/qa/qa-plan-sprint-004-2026-11-19.md`  

## Sprint Goal
Implement and verify the complete Spagyric Summoning & Auxiliary Systems suite (The Five Alchemical Primes, sealed Anima Matrix Flask synthesis, 8 specialized construct archetypes, continuous Anima Resonance ($R_A$) dissipation and titration recharge, and the 5-mode tactical command wheel with level-gated army scaling up to 6 entities).

## Goal Prerequisites
| Needed to show the goal | Status |
|-------------------------|--------|
| `UReactionEngineSubsystem` | exists (`Source/LabcraftReactionEngine/`) |
| `UGlasswareComponent` | exists (`Source/Labcraft/`) |
| `ULabcraftInventoryComponent` | exists (`Source/Labcraft/`) |
| `USkillProgressionSubsystem` | exists (`Source/Labcraft/Public/Progression/`) |
| `UPsychometricRadarComponent` | exists (`Source/Labcraft/Public/Character/`) |
| `UOpenWorldProgressionTypes` | exists (`Source/Labcraft/Public/Character/`) |
| Automation test runner | exists (`Source/Labcraft/Private/Tests/`) |

## Capacity
- Total days: 15 working days (120 dev hours)
- Buffer (20%): 3.0 days (24 dev hours reserved for stabilization, bug fixes, and edge cases)
- Available: 12.0 days (96 net dev hours)
- Planned: 8.0 days (64 dev hours) across 4 Must-Have stories

## Tasks

### Must Have (Critical Path)
| ID | Task | Agent/Owner | Est. Days | Dependencies | Acceptance Criteria |
|----|------|-------------|-----------|-------------|-------------------|
| 004-1 | [Five Primes & Anima Matrix Flask Synthesis](production/epics/spagyric-summoning/story-001-five-primes-matrix-synthesis.md) | lead-programmer | 2.0 | None | 5 alchemical primes representation, stoichiometric matrix validation, quadratic purity resonance capacity ($R_{max}$), deterministic serialization |
| 004-2 | [Eight Construct Archetypes & Spatial Summoning](production/epics/spagyric-summoning/story-002-eight-construct-archetypes-spawning.md) | gameplay-programmer | 2.0 | 004-1 | 8 construct archetypes, spatial navmesh summoning from flasks, Vitreous Carrier 0% glassware drop guarantee, Cryo-Nixie endothermic thermal sink |
| 004-3 | [Anima Resonance ($R_A$) Dissipation & Upkeep Physics](production/epics/spagyric-summoning/story-003-anima-resonance-drainage-upkeep.md) | systems-designer | 2.0 | 004-1, 004-2 | Continuous ODE decay $\frac{dR_A}{dt} = -\mu_{class}(1 - L/200)$, skill-level decay reduction, in-field titration recharging, graceful entity dissolution at $R_A = 0$ |
| 004-4 | [Auxiliary Army Scaling & Tactical Command Wheel](production/epics/spagyric-summoning/story-004-auxiliary-army-command-wheel-gas.md) | ue-gas-specialist | 2.0 | 004-1, 004-2, 004-3 | Army scaling $N_{active} \le 6$, 5-order command wheel dispatch, AssistChemistry automatic thermal regulation, GAS Grandmaster Quintessence perk |

### Should Have
| ID | Task | Agent/Owner | Est. Days | Dependencies | Acceptance Criteria |
|----|------|-------------|-----------|-------------|-------------------|
| 004-5 | Circular Psychometric Radar HUD Integration | ui-programmer | 1.0 | 004-1 | UMG Canvas 2D polygon rendering of 8-axis psychometric spider graph |

### Nice to Have
| ID | Task | Agent/Owner | Est. Days | Dependencies | Acceptance Criteria |
|----|------|-------------|-----------|-------------|-------------------|
| 004-6 | Azure Sulfur Flame & Red Mercury Shimmer VFX | technical-artist | 0.5 | 004-2 | Niagara particle bursts upon construct materialization |

## Carryover from Previous Sprint
| Task | Reason | New Estimate |
|------|--------|-------------|
| *None* | Sprint 003 delivered 100% of Must-Have stories | N/A |

## Risks
| Risk | Probability | Impact | Mitigation |
|------|------------|--------|------------|
| Construct Navmesh Navigation in Cramped Laboratories | Medium | Medium | Include collision push radius and obstacle avoidance in `AAnimaConstructCharacter`. |
| Multi-Construct Upkeep Performance Overhead | Low | Low | Upkeep equation is pure analytical ODE, cached across 6 entities in < 0.02 ms. |

## Definition of Done for this Sprint
- [x] All Must Have tasks completed
- [x] All tasks pass acceptance criteria
- [x] Automated unit and integration tests passing in `Source/Labcraft/Private/Tests/`
- [x] Zero regression against Reaction Engine, Inventory, or Skill Progression
