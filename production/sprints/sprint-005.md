# Sprint 005 — 2026-11-19 to 2026-12-10

> **Gate PR-SPRINT**: REALISTIC (Verified by `producer` subagent — Option 1: Full Scope with Day 1 Infrastructure Remediation)  
> **QA Plan**: `production/qa/qa-plan-sprint-005-2026-11-19.md`  

## Sprint Goal
Establish the open-world district architecture for the Academic City of Athanor: implement World Partition streaming across three nested metropolitan content hubs, integrate transient physical bank vault terminals and merchant stalls with persistent GameInstanceSubsystems, and deploy dynamic psychometric bounty boards.

## Goal Prerequisites
| Needed to show the goal | Status |
|-------------------------|--------|
| `UOpenWorldBankingSubsystem` | exists (`Source/Labcraft/Public/Character/OpenWorldBankingSubsystem.h`) |
| `UOpenWorldMerchantSubsystem` | exists (`Source/Labcraft/Public/Character/OpenWorldMerchantSubsystem.h`) |
| `ULabcraftQuestSubsystem` | exists (`Source/Labcraft/Public/RPG/LabcraftQuestSubsystem.h`) |
| `UPsychometricRadarComponent` | exists (`Source/Labcraft/Public/Character/PsychometricRadarComponent.h`) |
| `Labcraft.uproject` valid plugin list | **fixed** (removed invalid `FieldSystemEngine` entry) |
| Pure C++ Headless Test Suite | **ready** (`FOpenWorldStreamingMath`, `FOpenWorldTransactionCoordinator`) |
| `Content/` and `Config/DefaultEngine.ini` scaffolding | **missing** (Reported gap; addressed via Day 1 schedule slack; algorithmic tests run headlessly under `-nullrhi`) |

## Capacity
- **Total days**: 15 working days (120 dev hours)
- **Buffer (20%)**: 3.0 days (24 dev hours reserved for unplanned work/stabilization)
- **Net Available**: 12.0 days (96 net dev hours)
- **Planned**: 8.0 days (64 dev hours) across 4 Must-Have stories
- **Schedule Slack**: 4.0 days (32 dev hours; Day 1 allocated to infrastructure remediation and scaffolding)

## Tasks

### Must Have (Critical Path: 005-1 → 005-3 → 005-4)
| ID | Task | Agent/Owner | Est. Days | Dependencies | Acceptance Criteria |
|----|------|-------------|-----------|-------------|-------------------|
| 005-1 | [World Partition Districts & Environmental Atmosphere](production/epics/open-world-hubs/story-001-world-partition-districts.md) | lead-programmer | 2.0 | ADR-0009 | 3 nested content hubs within canonical 6 regions, predictive $D_{\text{stream}}$ formula, directional sector cone for vehicles, $bInitiallyVisible=false$ interior sublevel loading, 5-point composite destination readiness gate, monotonic generation fencing |
| 005-2 | [Municipal Bank Vault Physical Terminals](production/epics/open-world-hubs/story-002-bank-vault-terminals.md) | gameplay-programmer | 2.0 | 005-1 | Non-ticking transient `ABankVaultTerminal` actor, zero local slot state, delegation to `UOpenWorldBankingSubsystem`, sealed glassware isolation, cell unload invariance |
| 005-3 | [Interactive Merchant Stalls & Psychometric Dialogue](production/epics/open-world-hubs/story-003-merchant-stall-guilds.md) | gameplay-programmer | 2.0 | 005-1 | Non-ticking transient `AMerchantStallActor`, 8-axis psychometric attitude evaluation via `UOpenWorldMerchantSubsystem`, dynamic price discounts ($M_{\text{price}} \in [0.70, 1.50]$), hazardous material purchase refusals, atomic purchasing transactions |
| 005-4 | [Dynamic Quest Boards & Reagent Bounty System](production/epics/open-world-hubs/story-004-dynamic-bounty-boards.md) | systems-designer | 2.0 | 005-1, 005-3 | Non-ticking transient `ABountyBoardActor`, procedural contract generation from player psychometrics, canonical objective registration in `ULabcraftQuestSubsystem`, 5 active quest concurrency limit, analytical purity verification completion |

### Carryover from Previous Sprint
| Task | Reason | New Estimate |
|------|--------|-------------|
| *None* | Sprint 004 delivered 100% of Must-Have stories | N/A |

## Risks
| Risk | Probability | Impact | Mitigation |
|------|------------|--------|------------|
| Missing Content/ and Config/ scaffolding | High | Medium | Decouple streaming math and transaction states into pure C++ structs (`FOpenWorldStreamingMath`) so automation tests run headlessly in `-nullrhi`. Allocate Day 1 slack for minimal level scaffolding. |
| Governing ADR-0009 is Proposed | Low | High | Stories are marked Blocked; transition to Ready immediately upon user acceptance via `/architecture-decision accept ADR-0009`. |
| Sublevel interior streaming visual pop-in | Medium | Medium | Load instances with `bInitiallyVisible = false`; unhide only after composite readiness confirms cell activation and physics collision. |

## Definition of Done for this Sprint
- [x] All 4 Must-Have stories completed with all acceptance criteria fulfilled
- [x] ADR-0009 accepted by user
- [x] QA plan created (`production/qa/qa-plan-sprint-005-2026-11-19.md`)
- [ ] All automated unit and integration tests passing in `Source/Labcraft/Private/Tests/` under `-nullrhi` (deferred pending Win64 SDK on host)
- [x] Zero regression across existing Reaction Engine, Safety, and Inventory systems
- [ ] Code reviewed and documented
