# Story 006-4: Google AI Pro Cloud Grounding Bridge & Multi-Tier Failover

> **Epic**: [chembox-sandbox](EPIC.md)  
> **Type**: Logic  
> **Status**: Complete  
> **Estimate**: 2.0 days  
> **Requirement**: `TR-creative-008` (from `design/gdd/creative-mode.md` §3.5)  
> **ADR Governing Implementation**: [ADR-0010](../../docs/architecture/adr-0010-chembox-sandbox-and-ai-grounding-architecture.md) (Accepted)  
> **ADR Decision Summary**: `UGoogleAIProBridgeSubsystem` (`UGameInstanceSubsystem`) provides Tier 3 cloud chemical grounding for uncataloged/novel syntheses. Async HTTP to Gemini API endpoint with structured chemical schema prompt. Exponential backoff retry (1.0s initial, factor 2.0, max 3 retries). Strict `FChemInferencePayload` validation. On quota exceeded, network failure, or invalid JSON, cascade advances to Tier 4 (Mayr-Patz Heuristic Fallback). Pure C++ `FChemInferenceCoordinator` manages all cascade transitions for deterministic headless testing.  
> **ADR Version**: 2026-11-19  
> **Manifest Version**: 2026-11-19  
> **Control Manifest Rules**: Feature Layer Rules  
> **Engine**: Unreal Engine 5.4.4  
> **Risk**: MEDIUM  
> **Engine Notes**: Zero synchronous HTTP on GameThread. `IHttpRequest::ProcessRequest()` on background pool. External dependency: Google AI Pro API key and internet connectivity. Comprehensive offline fallback chain guarantees 100% playability without network.

---

## Context

When Tier 1 (local deterministic catalog) and Tier 2 (local ChemLLM-7B) both fail to provide a valid reaction prediction—typically for ultra-rare, recently discovered, or completely novel reagent combinations—the ChemBox escalates to Tier 3: Google AI Pro Cloud Grounding. This leverages Gemini Pro's extensive chemical training data to ground predictions in real-world literature. The subsystem implements robust retry logic, structured schema validation, and seamless integration into the 4-tier cascade coordinator.

---

## Acceptance Criteria

1. **Subsystem Lifecycle**: `UGoogleAIProBridgeSubsystem` initializes on `GameInstance::Init()`, registers with `FChemInferenceCoordinator` as Tier 3 handler.
2. **Structured Schema Prompt**: Request to Gemini API includes chemical JSON schema: `{"reagents": ["..."], "conditions": {...}, "predicted_products": [...], "enthalpy_delta": 0.0, "rate_constant_k": 0.0}`.
3. **Async HTTP with Exponential Backoff**: `FHttpModule::CreateRequest()` dispatched on background thread. Retry policy: initial delay 1.0s, exponential factor 2.0, max 3 retries on 5xx/timeout.
4. **Strict JSON Validation**: Response parsed and validated against `FChemInferencePayload`. Required fields: `predicted_products[TArray<FString>]`, `conditions[FReactionConditions]`, `enthalpy_delta[float]`, `rate_constant_k[float]`. Invalid or partial JSON rejected.
5. **Quota & Network Failover**: On HTTP 429 (quota), connection timeout, or DNS failure, immediate failover to Tier 4 without exceeding retry budget.
6. **Cascade Integration**: `FChemInferenceCoordinator` state machine: `Idle → Tier1 → Tier2 → Tier3 → Tier4 → Resolved`. Each tier's success/failure drives the next transition.
7. **Deterministic Headless Testing**: `FChemInferenceCoordinator::MockTransportDelegate` allows unit tests to simulate any tier's success, failure, latency, or malformed response without network.

---

## QA Test Cases

### Test 1: `FGoogleAIProSchemaValidationTest` (Automated Unit Test)
- **Given**: Mock HTTP handler returns valid Gemini JSON with all required fields.
- **When**: `UGoogleAIProBridgeSubsystem::PredictReaction({"NovelReagentX", "CatalystY"}, Conditions)`.
- **Then**: `FChemInferencePayload` populated correctly. Coordinator state = `Resolved`. Predicted products match mock.

### Test 2: `FGoogleAIProInvalidJSONRejectionTest` (Automated Unit Test)
- **Given**: Mock HTTP returns JSON missing `rate_constant_k`.
- **When**: Request completes.
- **Then**: Validation fails. Coordinator advances to `Tier4_Pending`. Log contains rejection reason.

### Test 3: `FGoogleAIProExponentialBackoffTest` (Automated Integration Test)
- **Given**: Mock HTTP returns 503 on first two attempts, then valid JSON on third.
- **When**: Request dispatched.
- **Then**: Retries at ~1.0s and ~2.0s intervals. Third attempt succeeds. Total time ≈ 3.0s + processing. Coordinator state = `Resolved`.

### Test 4: `FGoogleAIProQuotaExceededFailoverTest` (Automated Unit Test)
- **Given**: Mock HTTP returns 429 (quota exceeded) on first attempt.
- **When**: Request dispatched.
- **Then**: No retries (quota is non-retryable per policy). Immediate failover to Tier 4. Coordinator state = `Tier4_Pending`.

### Test 5: `FGoogleAIProNetworkFailureFailoverTest` (Automated Unit Test)
- **Given**: Mock HTTP handler simulates DNS resolution failure / connection timeout.
- **When**: Request dispatched.
- **Then**: Retries exhausted (max 3). Failover to Tier 4. Coordinator state = `Tier4_Pending`.

### Test 6: `FChemInferenceFullCascadeTest` (Automated Integration Test)
- **Given**: All tiers mocked: Tier 1 returns "unknown", Tier 2 returns timeout, Tier 3 returns 503, Tier 4 returns Mayr-Patz heuristic.
- **When**: `FChemInferenceCoordinator::Resolve(Reagents, Conditions)` invoked.
- **Then**: Cascade executes in order. Final payload from Tier 4 (Mayr-Patz: $\log_{10} k = s_N(N+E)$). Total resolution time < 50 ms overhead.

---

## Test Evidence

- Automated unit and integration tests passing in headless `-nullrhi` mode (`Source/Labcraft/Private/Tests/GoogleAIProBridgeTests.cpp`).
- No visual evidence required (Logic story type).

---

## Dependencies

- Depends on: Story 006-3 (Local ChemLLM is Tier 2), ADR-0010 (Accepted), `FChemInferenceCoordinator` (pure C++)
- Blocks: None (final story in Sprint 006)

---

## Implementation Files

- `Source/Labcraft/Public/ChemBox/GoogleAIProBridgeSubsystem.h` & `.cpp`
- `Source/Labcraft/Private/Tests/GoogleAIProBridgeTests.cpp`