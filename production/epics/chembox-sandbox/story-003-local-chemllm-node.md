# Story 006-3: Local ChemLLM-7B Inferenz Node Integration

> **Epic**: [chembox-sandbox](EPIC.md)  
> **Type**: Logic  
> **Status**: Complete  
> **Estimate**: 2.0 days  
> **Requirement**: `TR-creative-008` (from `design/gdd/creative-mode.md` §3.5)  
> **ADR Governing Implementation**: [ADR-0010](../../docs/architecture/adr-0010-chembox-sandbox-and-ai-grounding-architecture.md) (Accepted)  
> **ADR Decision Summary**: `UChemLLMInferenceSubsystem` (`UGameInstanceSubsystem`) manages asynchronous non-blocking HTTP streaming to local Ollama daemon at `http://127.0.0.1:11434/api/generate` (or `/api/chat`). Parameters: `model: "chemllm:7b"`, `temperature: 0.05`, `num_predict: 512`. Request lifecycle uses `FHttpModule::CreateRequest()` dispatched on background thread pool. Streaming NDJSON chunks aggregated and parsed with boundary accumulator. 2.0-second connection timeout triggers failover to analytical deterministic solver (Tier 1). Pure C++ `FChemInferenceCoordinator` handles cascade state transitions for headless testing.  
> **ADR Version**: 2026-11-19  
> **Manifest Version**: 2026-11-19  
> **Control Manifest Rules**: Feature Layer Rules  
> **Engine**: Unreal Engine 5.4.4  
> **Risk**: MEDIUM  
> **Engine Notes**: Zero synchronous HTTP on GameThread. `IHttpRequest::ProcessRequest()` runs on background pool. `FChemInferencePayload` validation rejects malformed JSON. External dependency: Ollama + ChemLLM-7B model (~4.5 GB VRAM). Automated fallback when Ollama unavailable.

---

## Context

When players combine reagents not present in the local deterministic catalog, the ChemBox must provide chemically valid reaction predictions. Tier 2 of the 4-tier AI cascade uses a locally hosted ChemLLM-7B model via Ollama for streaming inference. The subsystem must never block the GameThread, gracefully handle Ollama downtime, and emit structured predictions (`reagents`, `conditions`, `predicted_products`, `enthalpy_delta`, `rate_constant_k`) that the reaction chamber can execute.

---

## Acceptance Criteria

1. **Subsystem Lifecycle**: `UChemLLMInferenceSubsystem` initializes on `GameInstance::Init()`, registers with `FChemInferenceCoordinator` as Tier 2 handler.
2. **Async HTTP Streaming**: `PredictReaction(Reagents, Conditions)` dispatches `POST http://127.0.0.1:11434/api/generate` with `stream: true` using `FHttpModule::CreateRequest()` on background thread.
3. **Strict Sampling Parameters**: Request body includes `"temperature": 0.05`, `"num_predict": 512`, `"model": "chemllm:7b"`.
4. **NDJSON Streaming Parser**: Response chunks (`{"response": "...", "done": false}`) are aggregated by a boundary accumulator. Partial tokens are buffered until newline delimiter. Final `done: true` chunk triggers payload validation.
5. **Schema Validation**: Parsed JSON is validated against `FChemInferencePayload` (required fields: `predicted_products[TArray<FString>]`, `conditions[FReactionConditions]`, `enthalpy_delta[float]`, `rate_constant_k[float]`). Invalid JSON is rejected; cascade proceeds to Tier 3.
6. **Timeout & Failover**: If initial connection byte latency exceeds 2.0 seconds, or total request exceeds 30 seconds, request is aborted and `FChemInferenceCoordinator` advances to Tier 3.
7. **Ollama Unavailable Handling**: If Ollama process is not running or returns HTTP 503/Connection Refused, immediate failover to Tier 3 without retry spam.
8. **Headless Testability**: `FChemInferenceCoordinator` exposes pure C++ `MockTransportDelegate` for deterministic testing without network runtime.

---

## QA Test Cases

### Test 1: `FChemLLMAsyncStreamingTest` (Automated Unit Test)
- **Given**: Mock HTTP handler returning NDJSON stream: `{"response": "C", "done": false}`, `{"response": "O", "done": false}`, `{"response": "2", "done": false}`, `{"response": "", "done": true}`.
- **When**: Calling `UChemLLMInferenceSubsystem::PredictReaction({"CH4", "O2"}, Conditions)`.
- **Then**: Callback receives concatenated `"CO2"` in `FChemInferencePayload.PredictedProducts`. Total async time < 10 ms overhead (excluding mock latency).

### Test 2: `FChemLLMSchemaValidationTest` (Automated Unit Test)
- **Given**: Mock HTTP returns malformed JSON (missing `enthalpy_delta`).
- **When**: `PredictReaction` completes.
- **Then**: Payload validation fails. `FChemInferenceCoordinator` logs rejection and sets cascade state to `Tier3_Pending`.

### Test 3: `FChemLLMTimeoutFailoverTest` (Automated Integration Test)
- **Given**: Mock HTTP handler delays first byte by 3.0 seconds (> 2.0s timeout).
- **When**: `PredictReaction` dispatched.
- **Then**: Request aborted after 2.0s. Coordinator state = `Tier3_Pending`. No crash or hang.

### Test 4: `FChemLLMOllamaUnavailableTest` (Automated Unit Test)
- **Given**: Mock HTTP handler returns connection refused / HTTP 503.
- **When**: `PredictReaction` dispatched.
- **Then**: Immediate failover to Tier 3. Coordinator state = `Tier3_Pending`. No retry attempts.

### Test 5: `FChemLLMDeterministicFallbackTest` (Automated Unit Test)
- **Given**: All tiers exhausted (Ollama down, cloud down).
- **When**: Coordinator resolves cascade.
- **Then**: Returns `FChemInferencePayload` generated by `FMayrPatzHeuristicSolver` (Mayr-Patz approximation: $\log_{10} k = s_N(N+E)$).

---

## Test Evidence

- Automated unit and integration tests passing in headless `-nullrhi` mode (`Source/Labcraft/Private/Tests/ChemLLMInferenceTests.cpp`).
- No visual evidence required (Logic story type).

---

## Dependencies

- Depends on: ADR-0010 (Accepted), ADR-0001 (Kinetic Solver for fallback), `FChemInferenceCoordinator` (pure C++)
- Blocks: Story 006-4 (Cloud bridge is next tier in cascade)

---

## Implementation Files

- `Source/Labcraft/Public/ChemBox/ChemLLMInferenceSubsystem.h` & `.cpp`
- `Source/Labcraft/Public/ChemBox/ChemInferenceCoordinator.h` & `.cpp` (Pure C++ struct)
- `Source/Labcraft/Private/Tests/ChemLLMInferenceTests.cpp`