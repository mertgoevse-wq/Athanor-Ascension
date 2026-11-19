# Story 005-4: Dynamic Bounty Quest Boards & Procedural Psychometric Contracts

> **Epic**: [open-world-hubs](EPIC.md)  
> **Type**: Logic  
> **Status**: Complete  
> **Estimate**: 2.0 days  
> **Requirement**: `TR-story-004`, `TR-story-005`, `TR-story-006` (from `design/gdd/storyline-quests.md` §2.1, §2.2, §2.3)  
> **ADR Governing Implementation**: [ADR-0009](../../docs/architecture/adr-0009-open-world-hubs-world-partition-streaming.md) (Accepted)  
> **ADR Decision Summary**: Physical notice boards (`ABountyBoardActor`) in streaming hubs read procedural bounty recommendations from `UOpenWorldMerchantSubsystem` based on player psychometric traits and dispatch activation requests to canonical `ULabcraftQuestSubsystem`, enforcing the 5-quest concurrency limit and analytical purity verification gates.  
> **ADR Version**: 2026-11-19  
> **Manifest Version**: 2026-11-19  
> **Control Manifest Rules**: Feature Layer Rules  
> **Engine**: Unreal Engine 5.4.4  
> **Risk**: LOW  
> **Engine Notes**: Non-ticking actor (`PrimaryActorTick.bCanEverTick = false`). Interfaces between procedural recommendation generators and canonical quest state machines without creating competing state stores.  

---

## Context

Each municipal district in Athanor features dynamic municipal bounty boards where guildmasters, university deans, and undercroft syndicates post urgent alchemical commissions (e.g. purifying $99.5\%$ ethanol, synthesizing pharmaceutical catalysts, neutralizing acid spills). Rather than static generic quest logs, postings dynamically adapt to player psychometric strengths and deficits (via `FPsychometricRadarData`). 

The board actor itself is transient in a streaming cell; all active quests must be held within the canonical `ULabcraftQuestSubsystem` to prevent progress loss when traveling between districts.

---

## Acceptance Criteria

1. **Transient Physical Notice Board Actor**: `ABountyBoardActor` is implemented as an `AActor` with a wooden/brass notice board mesh, interaction trigger volume, parchment notice decals, and interaction prompt.
2. **Zero Persistent State on Actor**: `ABountyBoardActor` holds zero active quest progression states or player tracking data.
3. **Adaptive Bounty Generation**: Interacting queries `UOpenWorldMerchantSubsystem::GenerateAdaptiveQuests(RadarData)`:
   - Evaluates radar spikes to offer tailored contracts (e.g. high Precision offers fractional distillation contracts; high Chaos offers black-market reagent syntheses).
4. **Canonical Quest Authority Bridge**: Selecting a bounty on the board registers an objective directly into canonical `ULabcraftQuestSubsystem::RegisterObjective(ObjectiveId, Title, TargetCompound, MinimumPurity)`.
5. **5 Active Quest Limit Enforcement**: Enforces the canonical maximum concurrency limit of 5 active quests (`design/gdd/storyline-quests.md` §2.3). Attempting to accept a 6th bounty fails with an explanatory notification.
6. **Analytical Verification & Reward Commitment**: Submitting analytical spectral verification via `ULabcraftQuestSubsystem::RecordAnalyticalVerification` verifies compound identity and purity against contract criteria. Meeting criteria marks the bounty completed, dispenses rewards, and updates the board display.
7. **Streaming Cell Despawn Invariance**: Despawning the board actor on cell unload causes zero loss of active bounty states in `ULabcraftQuestSubsystem`.

---

## QA Test Cases

### Test 1: `FOpenWorldAdaptiveBountyGenerationTest` (Automated Unit Test)
- **Given**: A player profile with high Precision ($P = 92.0$) and high Safety ($S = 80.0$).
- **When**: Generating adaptive quest recommendations via `UOpenWorldMerchantSubsystem::GenerateAdaptiveQuests`.
- **Then**: Returns synthesis contracts specifying high minimum purity ($\ge 98.0\%$) and zero illegal contraband objectives.

### Test 2: `FOpenWorldBountyQuestRegistrationTest` (Automated Integration Test)
- **Given**: An initialized `ULabcraftQuestSubsystem` with 0 active objectives.
- **When**: Interacting with `ABountyBoardActor` and accepting an adaptive bounty for `Pure_Ethanol_99`.
- **Then**: `ULabcraftQuestSubsystem` registers the objective, reports `IsObjectiveCompleted == false`, and objective count increases to 1.

### Test 3: `FOpenWorldBountyActiveLimitTest` (Automated Unit Test)
- **Given**: A player with 5 active objectives already registered in `ULabcraftQuestSubsystem`.
- **When**: Attempting to accept an additional bounty from the board.
- **Then**: Activation is rejected, active count remains clamped at 5, and an appropriate capacity warning is issued.

### Test 4: `FOpenWorldBountyVerificationCompletionTest` (Automated Integration Test)
- **Given**: An active bounty for `Azurschwefel_Sample` requiring minimum purity $95.0\%$.
- **When**: Calling `RecordAnalyticalVerification` with measured purity $96.5\%$ and valid spectral string.
- **Then**: Objective transitions to completed (`IsObjectiveCompleted == true`), reward signals fire, and subsequent duplicate completions are rejected.

---

## Test Evidence

- Automated unit and integration tests passing in headless `-nullrhi` mode (`Source/Labcraft/Private/Tests/OpenWorldBountyTests.cpp`).
- Retained screenshot of bounty board interaction interface in `production/qa/evidence/story-005-4-bounty-board.png` (once level scaffolding exists).

---

## Dependencies

- Depends on: ADR-0009 (Proposed), Story 005-1, Story 005-3, `ULabcraftQuestSubsystem`, `UOpenWorldMerchantSubsystem`
- Blocks: None

---

## Implementation Files

- `Source/Labcraft/Public/RPG/BountyBoardActor.h` & `.cpp` (Physical interactable bounty board actor)
- `Source/Labcraft/Private/Tests/OpenWorldBountyTests.cpp` (Automation test suite verifying contract generation, registration, limit clamping, and analytical completion)
