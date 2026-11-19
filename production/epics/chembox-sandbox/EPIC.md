# Epic: ChemBox Sandbox Mode & Multi-Tier AI Grounding

> **Epic ID**: `chembox-sandbox`  
> **Status**: Complete  
> **Sprint Allocation**: Sprint 006  
> **Layer**: Feature  
> **Architecture Module**: `Labcraft`  
> **Dependencies**: `reaction-engine`, `inventory-system`, `creative-mode`, `spagyric-summoning`

---

## 1. Executive Summary

This epic delivers the **ChemBox Sandbox Mode**—an unconstrained universal chemical simulation laboratory accessible from the main menu. Players gain instantaneous access to all 50,000+ chemical compounds, unbounded thermodynamic parameters, God Mode hazard immunity, one-click environmental remediation, and real-time Arrhenius kinetics visualization. The epic further introduces the **Multi-Tier AI Grounding Engine**, a 4-tier cascade (Local Deterministic DB → Local ChemLLM-7B via Ollama → Google AI Pro Cloud → Heuristic Fallback) that provides chemically valid reaction predictions for any reagent combination, including novel or uncataloged syntheses.

---

## 2. Governing ADRs

| ADR | Title | Layer | Status | Impact on Epic |
|---|---|---|---|---|
| [ADR-0010](../../docs/architecture/adr-0010-chembox-sandbox-and-ai-grounding-architecture.md) | ChemBox Sandbox Mode, UMG Slate Reaction Chamber & Multi-Tier AI Grounding Architecture | Feature | **Accepted** | Primary architecture governing palette search index, reaction chamber physics, Slate kinetics graphing, and AI inference cascade |
| [ADR-0001](../../docs/architecture/adr-0001-pure-cpp-kinetic-solver.md) | Pure C++ Kinetic Solver | Foundation | Accepted | Core ODE integration backend used by reaction chamber and AI ground truth |
| [ADR-0003](../../docs/architecture/adr-0003-dual-resource-inventory-molar-accounting.md) | Dual-Resource Inventory & Molar Accounting | Core | Accepted | Supplies infinite reagent dispenser logic and molar accounting for creative mode |
| [ADR-0005](../../docs/architecture/adr-0005-thermodynamics-phase-equilibrium.md) | Thermodynamics Phase Equilibrium | Core | Accepted | Provides Van der Waals and equation-of-state physics for extreme extrapolation |
| [ADR-0006](../../docs/architecture/adr-0006-three-track-safety-accidents.md) | Three-Track Safety & Accidents Simulation | Feature | Accepted | Supplies God Mode damage immunity and environmental hazard remediation |
| [ADR-0008](../../docs/architecture/adr-0008-spagyric-anima-summoning-auxiliary-system.md) | Spagyric Anima Summoning | Feature | Accepted | Enables construct summoning via the same reaction chamber in creative mode |

---

## 3. GDD Requirements Mapping

| Requirement ID | Description | Source GDD | Story | Governing ADR |
|---|---|---|---|---|
| `TR-creative-001` | God Mode Sandbox (HP clamped to max) | `design/gdd/creative-mode.md` | Story 006-2 | ADR-0010 |
| `TR-creative-002` | Infinite Resources & Universal Reagent Dispenser | `design/gdd/creative-mode.md` | Story 006-1 | ADR-0010 |
| `TR-creative-003` | Global Facility & Credential Commissioning | `design/gdd/creative-mode.md` | Story 006-1 | ADR-0010 |
| `TR-creative-004` | Unmodified Authentic Reaction Kinetics | `design/gdd/creative-mode.md` | Story 006-2 | ADR-0010, ADR-0001 |
| `TR-creative-005` | 50,000+ Molecule Search & Dispensing | `design/gdd/creative-mode.md` | Story 006-1 | ADR-0010 |
| `TR-creative-006` | One-Click Environmental Hazard Remediation | `design/gdd/creative-mode.md` | Story 006-2 | ADR-0010, ADR-0006 |
| `TR-creative-007` | Real-Time Arrhenius Kinetics Vector Graphing | `design/gdd/creative-mode.md` | Story 006-2 | ADR-0010 |
| `TR-creative-008` | Multi-Tier AI Grounding Cascade | `design/gdd/creative-mode.md` | Stories 006-3, 006-4 | ADR-0010 |

---

## 4. Stories

| ID | Title | Layer | Type | Estimate | Status | Governing ADR |
|---|---|---|---|---|---|---|
| **006-1** | [Interactive 3D Periodic Table & Compound Palette Widget](story-001-3d-periodic-table-palette.md) | Feature | UI | 2.0 days | Complete | ADR-0010 (Accepted) |
| **006-2** | [Universal Reaction Chamber with Live Kinetics Graphing](story-002-universal-reaction-chamber.md) | Feature | Integration | 2.0 days | Complete | ADR-0010 (Accepted) |
| **006-3** | [Local ChemLLM-7B Inferenz Node Integration](story-003-local-chemllm-node.md) | Feature | Logic | 2.0 days | Complete | ADR-0010 (Accepted) |
| **006-4** | [Google AI Pro Cloud Grounding Bridge & Multi-Tier Failover](story-004-google-ai-pro-cloud-bridge.md) | Feature | Logic | 2.0 days | Complete | ADR-0010 (Accepted) |

---

## 5. Architectural Hierarchy & Authority Separation

1. **UI / Presentation Layer** (Story 006-1):
   - `UChemBoxPaletteWidget` (UMG Slate) owns the `FChemSearchIndex` and presents virtualized compound lists.
   - `SCompoundPaletteSlate` handles incremental trie/n-gram filtering on background thread.

2. **Simulation Layer** (Story 006-2):
   - `AChemBoxReactionChamberActor` (non-ticking spatial actor) hosts the reaction volume and delegates kinetics to `FReactionKineticsSolver` (pure C++ from ADR-0001).
   - `UChemBoxKineticsGraphWidget` renders `FSlateDrawElement::MakeLines` vector curves at 60 FPS.

3. **AI Inference Layer** (Stories 006-3, 006-4):
   - `UChemLLMInferenceSubsystem` (GameInstanceSubsystem) manages async HTTP to local Ollama daemon.
   - `UGoogleAIProBridgeSubsystem` (GameInstanceSubsystem) manages async HTTP to Gemini API.
   - Both subsystems implement the 4-tier cascade via `FChemInferenceCoordinator` (pure C++ struct).

4. **Durable Authority**:
   - All sandbox state (reaction histories, user reagent preferences, AI cache) persists in `UGameInstanceSubsystem` instances.
   - On cell unload or mode switch, zero transient state is lost.

---

## 6. Definition of Done (DoD)

- [ ] All 4 stories complete their acceptance criteria and automated test suites.
- [ ] ADR-0010 accepted by user.
- [ ] QA plan created (`production/qa/qa-plan-sprint-006-2026-11-19.md`).
- [ ] Automated unit and integration tests passing in headless mode (`-nullrhi`).
- [ ] Retained visual screenshots in `production/qa/evidence/` for UI stories.
- [ ] Zero regression across existing Reaction Engine, Safety, and Inventory subsystems.
- [ ] Code reviewed and documented.