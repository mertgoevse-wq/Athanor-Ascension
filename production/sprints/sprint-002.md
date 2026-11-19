# Sprint 002 — 2026-11-19 to 2026-12-10

> **Gate PR-SPRINT**: REALISTIC (Verified by `producer` subagent)  
> **QA Plan**: `production/qa/qa-plan-sprint-002-2026-11-19.md` (Approved)  

## Sprint Goal
Implement and verify the complete Safety & Accidents simulation suite (7-step atomic event pipeline, 3 independent contamination tracks, 6-condition bodily injury model, multi-layer PPE barrier stacking, facility incident containment, and fail-safe clinical triage recovery).

## Goal Prerequisites
| Needed to show the goal | Status |
|-------------------------|--------|
| `UReactionEngineSubsystem` | exists (`Source/LabcraftReactionEngine/`) |
| `UGlasswareComponent` | exists (`Source/Labcraft/`) |
| `ULabcraftInventoryComponent` | exists (`Source/Labcraft/`) |
| `LabcraftVerticalSliceGameMode` | exists (`Source/Labcraft/`) |
| `Content/Maps/LabBench.umap` | exists (`Content/Maps/LabBench.umap`) |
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
| 002-1 | [Safety Event Resolution Pipeline & Contamination Tracks](production/epics/safety-accidents/story-001-safety-event-pipeline-contamination-tracks.md) | lead-programmer | 2.0 | None | 7-step atomic transaction, payload validation/quarantine, 3 contamination categories (chemical, biological, radiological), carrier transfer matrix ($\alpha \in [0.15, 0.40]$), strict track orthogonality |
| 002-2 | [Six-Condition Injury System & Corrosive Exposure Kinetics](production/epics/safety-accidents/story-002-injury-conditions-corrosive-kinetics.md) | gameplay-programmer | 2.0 | 002-1 | 6 bodily conditions (thermal, chemical, inhalation, ocular, laceration, systemic), logarithmic corrosive contact kinetics ($S_{corr}(t)$), toxic vapor exposure against IDLH thresholds, physical dexterity tremor & visual blur debuffs, No-Game-Over incapacitation threshold ($Severity = 100$) |
| 002-3 | [Multi-Layer PPE Barrier Stacking & Engineering Controls](production/epics/safety-accidents/story-003-ppe-barrier-stack-engineering-controls.md) | gameplay-programmer | 1.5 | 002-1 | Multiplicative barrier attenuation formula ($P_{eff} = 1 - \prod(1 - B_i)$), breakthrough durability decay curves ($D(t)$), material compatibility matrix (Nitrile vs Butyl), fume hood sash containment curves, polycarbonate blast shield kinetic attenuation ($99.5\%$) |
| 002-4 | [Facility Incidents, Runaway Containment & Recoverable Triage](production/epics/safety-accidents/story-004-facility-incidents-fire-remediation-triage.md) | lead-programmer | 2.5 | 002-1, 002-2, 002-3 | 5 facility incident lifecycles, thermal runaway fire propagation & CO2 extinguishment, interactive emergency shower & eyewash flush (85% dilution per 10s), spill chemical neutralization ($pH \to 7.0$), clinic emergency triage transport with 10% XP penalty and minor procedural scar parameter, Creative Mode immunity bypass |

### Should Have
| ID | Task | Agent/Owner | Est. Days | Dependencies | Acceptance Criteria |
|----|------|-------------|-----------|-------------|-------------------|
| 002-5 | Extended PPE Material Data Tables (Neoprene, Viton, Cryogenic Gloves) | gameplay-programmer | 1.0 | 002-3 | Data table rows for specialized chemical compatibility lookups |

### Nice to Have
| ID | Task | Agent/Owner | Est. Days | Dependencies | Acceptance Criteria |
|----|------|-------------|-----------|-------------|-------------------|
| 002-6 | Niagara Procedural Chemical Burn Texture Decals | technical-artist | 0.5 | 002-2 | Dynamic skin material parameters for chemical etching and thermal erythema |

## Carryover from Previous Sprint
| Task | Reason | New Estimate |
|------|--------|-------------|
| *None* | Sprint 001 delivered 100% of Must-Have stories, and RE-001 verification was closed cleanly | N/A |

## Risks
| Risk | Probability | Impact | Mitigation |
|------|------------|--------|------------|
| Headless CI Test Execution without Viewport | Medium | Low | Ensure unit tests test debuffs and incident state through pure C++ method outputs and mock world ticks without requiring active Slate viewports. |
| Cross-Track State Leakage | Low | High | Enforce Control Manifest rule: strict track orthogonality (contamination, bodily injury, facility incidents). Unit tests in 002-1 explicitly assert cross-track invariance. |
| Inadvertent Game-Over Trigger | Low | High | Unit tests in 002-2 and 002-4 assert that $Severity = 100$ broadcasts `OnPlayerIncapacitated` and triggers clinic triage rather than resetting level state or pausing tick. |

## Dependencies on External Factors
- Unreal Engine 5.4 Gameplay Tags and World Subsystem architecture.

## Definition of Done for this Sprint
- [x] All Must Have tasks completed (`002-1`, `002-2`, `002-3`, `002-4`)
- [x] All tasks pass acceptance criteria
- [x] QA plan exists (`production/qa/qa-plan-sprint-002-2026-11-19.md`, from `/qa-plan sprint`)
- [x] All Logic/Integration stories have unit/integration tests in `Source/Labcraft/Private/Tests/`
- [x] Retrospective completed (`production/retrospectives/retro-sprint-002-2026-11-19.md`)
- [ ] Smoke check passed (`/smoke-check sprint`)
- [ ] QA sign-off report: APPROVED or APPROVED WITH CONDITIONS (`/team-qa sprint`)
- [ ] No S1 or S2 bugs in delivered features
- [ ] Design documents updated for any deviations
- [ ] Code reviewed and committed
