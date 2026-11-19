# ADR-0010: ChemBox Sandbox Mode, UMG Slate Reaction Chamber & Multi-Tier AI Grounding Architecture

## Status
Accepted

## Date
2026-11-19

## Last Verified
2026-11-19

## Decision Makers
- Technical Director (AI Systems, Multi-Tier Architecture & Performance)
- Lead Programmer (UMG Slate Hierarchy & Subsystem Authority)
- Engine Programmer (HTTP / Network Streaming & Async Dispatchers)
- Systems Designer (Creative Mode Economy & Kinetics Visualization)

## Summary
Establishes the architectural foundation for the **ChemBox Sandbox Mode** and the **Multi-Tier AI Reaction Grounding Engine** in Unreal Engine 5.4.4 (`++UE5+Release-5.4-CL-35576357`). Implements a high-performance Slate/UMG UI suite (`UChemBoxPaletteWidget`, `SCompoundPaletteSlate`) enabling sub-millisecond search across 50,000+ chemical compounds by SMILES, InChIKey, CAS number, and molecular formula. Introduces `AChemBoxReactionChamberActor` featuring unbounded physical/thermodynamic parameters, God Mode immunity, one-click environmental remediation, and real-time Arrhenius kinetics vector plotting via `FSlateDrawElement::MakeLines`. Implements a decoupled 3-tier reaction prediction pipeline: Tier 1 (Deterministic C++ reaction engine / SQLite database, <1ms), Tier 2 (Local ChemLLM-7B via Ollama HTTP streaming daemon at `http://127.0.0.1:11434`, $T=0.05$), and Tier 3 (Google AI Pro Cloud Gemini grounding for uncataloged compounds). All networking and algorithmic solvers are decoupled into pure C++ testable structs (`FChemInferencePayload`, `FChemBoxKineticsData`, `FChemSearchIndex`) to guarantee 100% deterministic headless testing under `-nullrhi`.

## Engine Compatibility

| Field | Value |
|---|---|
| **Engine** | Unreal Engine 5.4.4 (target) / 5.8 (reference) |
| **Domain** | UI (Slate/UMG), Network (HTTP/WebSockets), Simulation, Subsystems |
| **Layer** | Feature / Core Extension |
| **Knowledge Risk** | LOW |
| **References Consulted** | `design/gdd/creative-mode.md`, `design/gdd/reaction-engine.md`, `Engine/Source/Runtime/Online/HTTP/Public/HttpModule.h`, `Engine/Source/Runtime/SlateCore/Public/Rendering/DrawElements.h` |
| **Post-Cutoff APIs Avoided** | Deprecated UTexture direct CPU blitting, synchronous HTTP requests on GameThread, experimental unverified Slate layout managers |
| **Verification Required** | Pure C++ search indexing benchmarks, Arrhenius curve sampling precision, streaming JSON token buffering, and 3-tier cascade fallback state transitions |

## ADR Dependencies

| Field | Value |
|---|---|
| **Depends On** | ADR-0001 (Pure C++ Kinetic Solver), ADR-0003 (Dual-Resource Inventory), ADR-0005 (Thermodynamics Phase Equilibrium), ADR-0006 (Three-Track Safety), ADR-0008 (Spagyric Anima Summoning) |
| **Enables** | Epic: `chembox-sandbox`, Sprint 006 (Stories 006-1 through 006-4) |
| **Blocks** | None (Accepted) |
| **Ordering Note** | Builds directly upon the chemical database and kinetics solver established in Foundation/Core |

## Context

### Problem Statement
Creative Mode requires total freedom of experimentation. Players need to summon any of the 50,000+ chemical compounds, mix arbitrary reactants in an unconstrained reaction chamber, view real-time Arrhenius ODE kinetics graphs, and receive chemically valid reaction predictions even when combining obscure, novel, or non-standard reagents. 

The technical challenges are:
1. **Search Performance**: Instantaneous search over 50,000+ compounds must not cause UI micro-stutters or GC spikes.
2. **Graph Rendering Performance**: Plotting multiple concentration curves ($C_i(t)$) in real time at 60 FPS cannot rely on expensive texture baking or CPU pixel manipulation.
3. **Multi-Tier Latency & Offline Resilience**: Local LLM and Cloud AI calls must never block the GameThread and must gracefully fall back to local analytical kinetics when network or Ollama is unavailable.

## Decision

### 1. In-Memory Search Indexing for 50,000+ Compounds
To achieve sub-millisecond filtering across massive chemical catalogs without frame hitching, `FChemSearchIndex` maintains:
- Inverted trie / n-gram token maps for molecule names, CAS numbers, and formulas.
- Compact linear array of `FCompoundCatalogEntry` structs (containing CompoundID, Formula, MolecularWeight, HazardFlags, BoilingPoint, SMILES).
- Virtualized Slate list view (`SListView<TSharedPtr<FCompoundCatalogEntry>>`) rendering only visible rows on screen.

### 2. Native Slate Real-Time Vector Kinetics Graphing
Kinetics graph rendering in `UChemBoxKineticsGraphWidget` avoids rendering to dynamic textures. Instead:
- An inner Slate widget (`SKineticsGraphSlate`) overrides `OnPaint`.
- Samples concentration history buffers from `FReactionKineticsSolver`.
- Renders smooth anti-aliased poly-lines using `FSlateDrawElement::MakeLines` with time-scaled transform matrices.
- Supports interactive scrubbing, crosshairs, logarithmic/linear axes, and thermodynamic peak annotations.

### 3. Local ChemLLM-7B Streaming Inferenz Node (`UChemLLMInferenceSubsystem`)
The local LLM inference node interfaces with Ollama:
- Endpoint: `POST http://127.0.0.1:11434/api/generate` (or `/api/chat`).
- Parameters: `model: "chemllm:7b"`, `stream: true`, `options: { "temperature": 0.05, "num_predict": 512 }`.
- Request lifecycle: Asynchronous `IHttpRequest` dispatched on background thread pool; streaming response chunks aggregated and parsed as NDJSON.
- Timeout & Fallback: If connection fails or initial byte latency exceeds `2.0 seconds`, request aborts and delegates to analytical deterministic solver.

### 4. Google AI Pro Cloud Grounding Bridge (`UGoogleAIProBridgeSubsystem`)
When encountering novel compounds with unknown reaction pathways:
- Cloud query to Gemini API endpoint with structured chemical schema prompt (`reagents`, `conditions`, `predicted_products`, `enthalpy_delta`, `rate_constant_k`).
- Exponential backoff retry policy (initial 1.0s, factor 2.0, max 3 retries).
- Strict JSON response validation against `FChemInferencePayload`. Invalid JSON is rejected and forwarded to local analytical heuristic solver.

### 5. Multi-Tier Resolution Cascade

```
[User Initiates Reaction in ChemBox]
               │
               ▼
   [Tier 1: Local Deterministic DB] ──(Known in catalog)──► [Instant Kinetics ODE]
               │ (Unknown / Novel Reaction)
               ▼
   [Tier 2: Local ChemLLM-7B Node] ──(Ollama Available)──► [Stream Synthetic Path]
               │ (Offline / Timeout > 2.0s)
               ▼
   [Tier 3: Google AI Pro Cloud]   ──(Cloud Available)───► [Gemini Schema Output]
               │ (No Internet / Quota Exceeded)
               ▼
   [Tier 4: Heuristic Reaction Fallback] ───────────────► [Mayr-Patz Approximation]
```

## Consequences

### Positive
- Instantaneous search across massive chemical libraries without GC pauses.
- 60 FPS real-time vector graphs with zero texture memory overhead.
- Total offline resilience: game remains 100% playable and simulation-accurate even with zero network connectivity.
- Deterministic automated testing: test macros verify the entire cascade headlessly via mocked transport delegates.

### Negative
- Local ChemLLM-7B requires external Ollama installation and ~4.5 GB VRAM for local execution (mitigated by automated fallback).
- Cloud API requires API key management for extended cloud grounding.

## GDD Requirements Addressed

| Requirement ID | Description | Source GDD | Implementation File |
|---|---|---|---|
| `TR-creative-001` | God Mode Sandbox | `design/gdd/creative-mode.md` | `AChemBoxReactionChamberActor` |
| `TR-creative-002` | Infinite Resources & Universal Reagent Dispenser | `design/gdd/creative-mode.md` | `UChemBoxPaletteWidget` |
| `TR-creative-003` | Global Facility & Credential Commissioning | `design/gdd/creative-mode.md` | `UChemBoxPaletteWidget` |
| `TR-creative-004` | Unmodified Authentic Reaction Kinetics | `design/gdd/creative-mode.md` | `AChemBoxReactionChamberActor` |
| `TR-creative-005` | 50,000+ Molecule Search & Dispensing | `design/gdd/creative-mode.md` | `FChemSearchIndex` |
| `TR-creative-006` | One-Click Environmental Hazard Remediation | `design/gdd/creative-mode.md` | `AChemBoxReactionChamberActor` |
| `TR-creative-007` | Real-Time Arrhenius Kinetics Vector Graphing | `design/gdd/creative-mode.md` | `UChemBoxKineticsGraphWidget` |
| `TR-creative-008` | Multi-Tier AI Grounding Cascade | `design/gdd/creative-mode.md` | `UChemLLMInferenceSubsystem`, `UGoogleAIProBridgeSubsystem` |
