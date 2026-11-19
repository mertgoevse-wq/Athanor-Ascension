# Sprint 008 — 2026-11-19 to 2026-12-03

## Sprint Goal
Deliver the Master World & Transmutation Endgame: Implement the Magnum Opus Transmutation Reactor (stoichiometric Chrysopoeia and Alkahest containment), the Celestial Astrolabe (continuous orbital mechanics and harmonic aspects), and the Principal Investigator Academic Accreditation Defense jury trial, verified by automated tests.

## Goal Prerequisites
| Needed to show the goal | Status |
|---|---|
| Transmutation Reactor Subsystem (`UTransmutationReactorSubsystem`) | built by story 008-1 |
| Celestial Astrolabe Component (`UCelestialAstrolabeComponent`) | built by story 008-2 |
| PI Defense Subsystem (`UPIDefenseSubsystem`) | built by story 008-3 |
| Transmutation Endgame Automated Test Suite | built by story 008-1, 008-2, 008-3 |

## Capacity
- Total days: 10 days
- Buffer (20%): 2 days
- Available: 8 days

## Tasks

### Must Have (Critical Path)
| ID | Task | Agent/Owner | Est. Days | Dependencies | Acceptance Criteria |
|---|---|---|---|---|---|
| **008-1** | Magnum Opus Transmutation Reactor & Alkahest Containment | `lead-programmer` | 3.0 | ADR-0012 | Stoichiometric Lead $\to$ Gold conversion ($m_{\text{Au}} + m_{\text{slag}} = m_{\text{Pb}}$), Alkahest vessel erosion kinetics, 8-stage state machine |
| **008-2** | Celestial Astrolabe Orbital Mechanics & Planetary Influence Modifiers | `systems-designer` | 2.5 | ADR-0012 | 7 classical celestial bodies, continuous orbital phase wrapping $\pmod{360^\circ}$, harmonic aspect detection (Conjunction, Trine, Opposition), $\Psi_{\text{astral}}$ scaling |
| **008-3** | Principal Investigator Academic Accreditation Jury Defense | `game-designer` | 2.5 | ADR-0012, 008-1, 008-2 | Tripartite jury scoring (Academic, Safety, Mastery), spectral evidence validation, challenge rebuttal handling, high distinction threshold |

### Should Have
- None (Sprint 008 is dedicated to the Endgame Critical Path)

### Nice to Have
- None

## Carryover from Previous Sprint
| Task | Reason | New Estimate |
|---|---|---|
| None | Sprints 001 - 007 are 100% Complete | - |

## Risks
| Risk | Probability | Impact | Mitigation |
|---|---|---|---|
| Mass conservation drift in floating-point transmutation | Low | High | Enforce double precision molar tracking with exact delta balancing |
| Alkahest catastrophic breach cascading into unrelated systems | Low | Medium | Bound breach radius and spawn recoverable environmental hazard pools |
| Astrolabe continuous tick performance overhead | Low | Low | Execute orbital angular updates only on low-frequency timer or demand |

## Definition of Done for this Sprint
- [x] All Must Have tasks completed
- [x] All tasks pass acceptance criteria
- [x] QA plan exists (`production/qa/qa-plan-sprint-008-2026-11-19.md`)
- [x] All Logic/Integration stories have passing unit/integration tests
- [x] Smoke check passed
- [x] Zero S1/S2 bugs in delivered features
- [x] Design documents and ADRs updated and accepted
