# Sprint 007 — 2026-11-19 to 2026-12-03

> **Gate PR-SPRINT**: REALISTIC (Verified by `producer` subagent)  
> **QA Plan**: `production/qa/qa-plan-sprint-007-2026-11-19.md` (to be generated via `/qa-plan sprint`)  

## Sprint Goal
Deliver the Presentation Layer for Spagyric Constructs and Laboratory Acoustics: Five Alchemical Primes Niagara GPU particle systems (< 50,000 particles, < 1.2 ms GPU), opalescent spectral construct shading with 1.5-second dithered dissolution upon Anima Resonance ($R_A$) expiration, and procedural MetaSound synthesis for glassware physical resonance and dynamic reaction bubbling.

## Goal Prerequisites
| Needed to show the goal | Status |
|-------------------------|--------|
| `UNiagaraConstructVFXComponent` & Emitter Systems | **built by 007-1** |
| `M_SpagyricConstruct_Master` & `FConstructMaterialPool` | **built by 007-2** |
| `ULabAcousticsMetaSoundSubsystem` & Modal Synth Graphs | **built by 007-3** |
| `USpagyricSummoningSubsystem` (ADR-0008) | exists (`Source/Labcraft/Public/Spagyric/`) |
| `AChemBoxReactionChamberActor` (ADR-0010) | exists (`Source/Labcraft/Public/ChemBox/`) |
| `ADR-0011` accepted | **accepted** (2026-11-19) |
| Pure C++ Headless Test Suite | **ready** (all stories have decoupled pure C++ structs) |

## Capacity
- **Total days**: 10 working days (80 dev hours)
- **Buffer (20%)**: 2.0 days (16 dev hours reserved for shader/audio tuning)
- **Net Available**: 8.0 days (64 net dev hours)
- **Planned**: 8.0 days (64 dev hours) across 3 Must-Have stories
- **Schedule Slack**: 0.0 days (exact fit; buffer absorbs variance)

## Tasks

### Must Have (Critical Path: 007-1 & 007-2 parallelizable; 007-3 integration)
| ID | Task | Agent/Owner | Est. Days | Dependencies | Acceptance Criteria |
|----|------|-------------|-----------|-------------|-------------------|
| 007-1 | [Five Alchemical Primes Niagara GPU Particle Emitters](production/epics/constructs-vfx-audio/story-001-five-primes-niagara-emitters.md) | technical-artist | 2.5 | ADR-0011 | 5 distinct Prime emitters (Azurschwefel, Quecksilber, Vitriolsalz, Azoth, Terra Damnata), global cap $\le 50,000$ particles, < 1.2 ms GPU budget, distance LOD culling, pure C++ descriptor test suite |
| 007-2 | [Opalescent Spectral Shading & Dithered Construct Dissolution Pipeline](production/epics/constructs-vfx-audio/story-002-construct-spectral-dissolution-shading.md) | technical-artist | 2.5 | ADR-0011 | Thin-film interference Fresnel iridescence, 3D triplanar noise dissolution mask, emissive burn fringe, smooth 1.5s fade out when $R_A \le 0.0$, dynamic material instance pooling |
| 007-3 | [Procedural MetaSound Laboratory Acoustics & Construct Synthesizer](production/epics/constructs-vfx-audio/story-003-metasound-procedural-audio-suite.md) | audio-director | 3.0 | ADR-0011, ADR-0001 | Modal glassware resonance from flask volume/fill, dynamic bubbling synthesis driven by $\dot{n}_{gas}$ & $T$, construct operational soundscapes, 32-voice concurrency clamp (< 2.0 ms CPU audio thread budget) |

### Should Have
| ID | Task | Agent/Owner | Est. Days | Dependencies | Acceptance Criteria |
|----|------|-------------|-----------|-------------|-------------------|
| — | None | — | — | — | — |

### Nice to Have
| ID | Task | Agent/Owner | Est. Days | Dependencies | Acceptance Criteria |
|----|------|-------------|-----------|-------------|-------------------|
| — | None | — | — | — | — |

## Carryover from Previous Sprint
| Task | Reason | New Estimate |
|------|--------|-------------|
| *None* | Sprint 006 delivered 100% of Must-Have stories | N/A |

## Risks
| Risk | Probability | Impact | Mitigation |
|------|------------|--------|------------|
| Overdraw in cluttered laboratory spaces during multiple summons | Medium | High | Hard clamp at 50,000 particles globally; distance-based emitter throttling; particle size culling near camera |
| GC hitches from Dynamic Material Instance allocation during rapid summoning | Medium | High | Pre-allocated `FConstructMaterialPool` reuses instances across spawn/destroy cycles |
| Audio thread buffer underrun under heavy chemical boiling | Low | High | Strict 32-voice concurrency limit with distance-based volume rolloff and silent virtualization |
| Headless CI failure due to missing GPU/Audio hardware | Low | Medium | Pure C++ descriptor structs (`FConstructVFXDescriptor`, `FConstructDissolutionState`, `FMetaSoundLabAcoustics`) allow 100% offline verification |

## Definition of Done for this Sprint
- [ ] All 3 Must Have tasks completed
- [ ] All tasks pass acceptance criteria
- [ ] QA plan exists (`production/qa/qa-plan-sprint-007-2026-11-19.md`, from `/qa-plan sprint`)
- [ ] All Logic/Integration stories have passing unit/integration tests
- [ ] Retained visual evidence documented in `production/qa/evidence/`
- [ ] Smoke check passed (`/smoke-check sprint`)
- [ ] QA sign-off report: APPROVED (`/team-qa sprint`)
- [ ] No S1 or S2 bugs in delivered features
- [ ] Code reviewed and merged
