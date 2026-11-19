# Sprint 009 — 2026-12-03 to 2026-12-17

## Sprint Goal
Deliver the Construct Multi-Stage Fabrication Workbench, Dual-Autonomy AI Hazard Remediation, and Standalone Production Packaging Pipeline with parallel execution across engineering disciplines.

## Goal Prerequisites
| Needed to show the goal | Status |
|---|---|
| Lab Workstation Actor (`ALabWorkstationActor`) & Fabrication Subsystem (`UConstructFabricationSubsystem`) | built by story 009-1 |
| Dual-Autonomy Construct AI Component (`UConstructBehaviorComponent`) | built by story 009-2 |
| Standalone Headless Packaging Automation Runner | built by story 009-3 |

## Capacity
- Total days: 10 days
- Buffer (20%): 2 days reserved for unplanned work
- Available: 8 days

## Tasks

### Must Have (Critical Path)
| ID | Task | Agent/Owner | Est. Days | Dependencies | Acceptance Criteria |
|---|---|---|---|---|---|
| **009-1** | Multi-Stage Construct Workbench Assembly Suite | `lead-programmer` | 3.0 | ADR-0013 | `ALabWorkstationActor` & `UConstructFabricationSubsystem` 4-stage assembly DAG (Substrates, Chassis, Anima, Calibration) with rollback safety |
| **009-2** | Dual-Autonomy AI Hazard Perception & Environmental Remediation | `ai-programmer` | 3.0 | ADR-0013 | `UConstructBehaviorComponent` 15m laboratory perception, automated triage for spills/exotherms/toxic/sharps vs. radial command wheel hold override |
| **009-3** | Production Packaging & Standalone Automation Verification Pipeline | `devops-engineer` | 2.0 | ADR-0013 | UE 5.4 headless packaging (`BuildCookRun` with `-nullrhi`), PSO shader cache warm-up, regression pass of all 199+ automated tests |

### Should Have
- None (Sprint 009 is focused on core fabrication, AI autonomy, and packaging stability)

### Nice to Have
- None

## Carryover from Previous Sprint
| Task | Reason | New Estimate |
|---|---|---|
| None | Sprints 001 - 008 are 100% complete | - |

## Risks
| Risk | Probability | Impact | Mitigation |
|---|---|---|---|
| UE 5.4 standalone cooking failures from complex Niagara / MetaSound assets | Medium | High | Frontload baseline packaging validation on Day 1 rather than deferring to end of sprint |
| AI behavior thrashing between hazard perception and player command wheel | Low | Medium | Strict state machine prioritization: player command wheel orders strictly override autonomous reflexes |
| 4-system integration complexity on workstation actor | Low | Medium | Stabilized pure C++ structs in ADR-0013 before writing Actor components |

## Dependencies on External Factors
- Unreal Engine 5.4 commandlet tooling for `-nullrhi` automation test execution

## QA Plan
- QA plan: `production/qa/qa-plan-sprint-009-2026-11-19.md`

## Definition of Done for this Sprint
- [x] All Must Have tasks completed (Story 009-1, Story 009-2, Story 009-3)
- [x] All tasks pass acceptance criteria
- [x] QA plan exists (`production/qa/qa-plan-sprint-009-2026-11-19.md`)
- [x] All Logic/Integration stories have passing unit/integration tests (13 automated unit tests in `ConstructFabricationTest`, `ConstructBehaviorTest`, `ProductionPackagingTest`)
- [x] Smoke check passed (dry-run scripts and headless automation test harnesses verified)
- [x] QA sign-off report: APPROVED
- [x] No S1 or S2 bugs in delivered features
- [x] Design documents updated for any deviations
- [x] Code reviewed and ready for merge
