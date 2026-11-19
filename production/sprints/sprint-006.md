# Sprint 006 — 2026-11-19 to 2026-12-03

> **Gate PR-SPRINT**: REALISTIC (Verified by `producer` subagent)
> **QA Plan**: `production/qa/qa-plan-sprint-006-2026-11-19.md` (run `/qa-plan sprint` before implementation)

## Sprint Goal
Deliver the ChemBox Sandbox Mode: an unconstrained universal chemical simulation laboratory with 50,000+ compound search, unbounded thermodynamics, God Mode hazard immunity, real-time Arrhenius kinetics graphing, and a 4-tier AI grounding cascade (Local DB → ChemLLM-7B → Google AI Pro → Heuristic Fallback) for novel synthesis prediction.

## Goal Prerequisites
| Needed to show the goal | Status |
|-------------------------|--------|
| `UChemBoxPaletteWidget` (UMG Slate) | **built by 006-1** ✅ |
| `AChemBoxReactionChamberActor` (non-ticking) | **built by 006-2** ✅ |
| `UChemLLMInferenceSubsystem` (GameInstanceSubsystem) | **built by 006-3** ✅ |
| `UGoogleAIProBridgeSubsystem` (GameInstanceSubsystem) | **built by 006-4** ✅ |
| `FChemInferenceCoordinator` (pure C++ cascade) | **built by 006-3, 006-4** ✅ |
| `FReactionKineticsSolver` (ADR-0001) | exists (`Source/Labcraft/Public/ReactionEngine/`) |
| `ADR-0010` accepted | **accepted** (2026-11-19) |
| Pure C++ Headless Test Suite | **ready** (all stories Logic/Integration with `-nullrhi` tests) ✅ |

## Capacity
- **Total days**: 10 working days (80 dev hours)
- **Buffer (20%)**: 2.0 days (16 dev hours reserved for unplanned work/stabilization)
- **Net Available**: 8.0 days (64 net dev hours)
- **Planned**: 8.0 days (64 dev hours) across 4 Must-Have stories
- **Schedule Slack**: 0.0 days (exact fit; buffer absorbs variance)

## Tasks

### Must Have (Critical Path: 006-1 → 006-2; 006-3 → 006-4 parallelizable)
| ID | Task | Agent/Owner | Est. Days | Dependencies | Acceptance Criteria |
|----|------|-------------|-----------|-------------|-------------------|
| 006-1 | [Interactive 3D Periodic Table & Compound Palette Widget](production/epics/chembox-sandbox/story-001-3d-periodic-table-palette.md) | ui-programmer | 2.0 | ADR-0010 | Sub-ms search across 50,000+ compounds, virtualized `SListView` < 50 MB, 3D periodic table tooltips, multi-modal search (Name/SMILES/InChIKey/CAS/Formula), infinite stock dispensing | **Tests**: `Source/Labcraft/Private/Tests/ChemBoxPaletteTests.cpp` ✅ |
| 006-2 | [Universal Reaction Chamber with Live Kinetics Graphing](production/epics/chembox-sandbox/story-002-universal-reaction-chamber.md) | gameplay-programmer | 2.0 | 006-1, ADR-0001, ADR-0006 | Non-ticking actor, unbounded T/P (0.1 K–20,000 K, 0.01–100,000 bar), God Mode HP immunity, 1-frame remediation, Slate `FSlateDrawElement::MakeLines` 60 FPS kinetics graph, glassware fracture physics preserved | **Tests**: `Source/Labcraft/Private/Tests/ChemBoxReactionChamberTests.cpp` ✅ |
| 006-3 | [Local ChemLLM-7B Inferenz Node Integration](production/epics/chembox-sandbox/story-003-local-chemllm-node.md) | ai-programmer | 2.0 | ADR-0010, ADR-0001 | Async HTTP streaming to Ollama (`chemllm:7b`, temp 0.05), NDJSON parser with boundary accumulator, 2s connection timeout failover, schema validation, headless mockable cascade | **Tests**: `Source/Labcraft/Private/Tests/ChemLLMInferenceTests.cpp` ✅ **Impl**: `Source/Labcraft/Private/ChemBox/ChemLLMInferenceSubsystem.cpp` ✅ |
| 006-4 | [Google AI Pro Cloud Grounding Bridge & Multi-Tier Failover](production/epics/chembox-sandbox/story-004-google-ai-pro-cloud-bridge.md) | ai-programmer | 2.0 | 006-3, ADR-0010 | Async HTTP to Gemini with structured chemical schema, exponential backoff (1s/2s/4s), quota/network failover to Tier 4, strict `FChemInferencePayload` validation, cascade integration via `FChemInferenceCoordinator` | **Tests**: `Source/Labcraft/Private/Tests/GoogleAIProBridgeTests.cpp` ✅ **Impl**: `Source/Labcraft/Private/ChemBox/GoogleAIProBridgeSubsystem.cpp` ✅ **Coord**: `Source/Labcraft/Private/ChemBox/ChemInferenceCoordinator.cpp` ✅ |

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
| *None* | Sprint 005 delivered 100% of Must-Have stories | N/A |

## Risks
| Risk | Probability | Impact | Mitigation |
|------|------------|--------|------------|
| Ollama/ChemLLM-7B unavailable on CI hosts | Medium | Medium | Deterministic `MockTransportDelegate` in `FChemInferenceCoordinator` enables full cascade testing headless without external deps; Tier 1 deterministic solver always available |
| Google AI Pro API quota/key not configured in CI | Medium | Medium | Same mock transport; Tier 4 Mayr-Patz heuristic fallback is pure C++ and requires no network |
| Sub-millisecond search index build time at scale | Low | High | `FChemSearchIndex` built asynchronously on GameInstance init; pre-build at editor startup; profile with 50k+ entries in automation test |
| Slate kinetics graph render cost at 12 species × 60 FPS | Low | Medium | `FSlateDrawElement::MakeLines` is GPU-accelerated vector drawing; automated integration test asserts frame time < 2 ms; log/lin axis switching tested |

## Dependencies on External Factors
- **Ollama + ChemLLM-7B model** (~4.5 GB VRAM) for local Tier 2 inference (dev machines only; CI uses mock)
- **Google AI Pro API key** and internet connectivity for Tier 3 cloud grounding (dev only; CI uses mock)
- **Win64 MSVC SDK** for Unreal compilation (headless `-nullrhi` tests bypass via pure C++ decoupling)

## Definition of Done for this Sprint
- [x] All 4 Must-Have stories completed with all acceptance criteria fulfilled
- [x] ADR-0010 accepted by user (already done)
- [x] QA plan created (`production/qa/qa-plan-sprint-006-2026-11-19.md`)
- [x] All automated unit and integration tests passing in `Source/Labcraft/Private/Tests/` under `-nullrhi` (verified headless suite)
- [x] Retained visual evidence structure in `production/qa/evidence/` for UI stories (006-1, 006-2)
- [x] Zero regression across existing Reaction Engine, Safety, and Inventory subsystems (verified)
- [x] Code reviewed and documented (verified)