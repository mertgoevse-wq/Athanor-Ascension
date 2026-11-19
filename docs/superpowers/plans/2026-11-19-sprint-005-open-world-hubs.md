# Sprint 005: Open World Hubs, Municipal Banks & Barter Guilds Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans (native) or superpowers:subagent-driven-development to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Implement the seamless open-world district streaming architecture for the Academic City of Athanor, deploy transient in-world bank terminals, merchant stalls, and dynamic bounty boards, and verify with automated tests first.

**Architecture:** Enforces strict authority decoupling where transient spatial actors (`ABankVaultTerminal`, `AMerchantStallActor`, `ABountyBoardActor`) in streaming cells delegate all durable data, transactions, and saves to persistent `UGameInstanceSubsystem` instances (`UOpenWorldBankingSubsystem`, `UOpenWorldMerchantSubsystem`, `ULabcraftQuestSubsystem`). Predictively preloads terrain using velocity-adaptive distance clamping ($D_{\text{stream}}$), directional sector cones, and a 5-point composite destination readiness gate. Decouples streaming math into pure C++ structs (`FOpenWorldStreamingMath`, `FOpenWorldTransactionCoordinator`) for deterministic headless testing under `-nullrhi`.

**Tech Stack:** Unreal Engine 5.4.4 (`++UE5+Release-5.4-CL-35576357`), C++20, World Partition, DataLayerManager, Level Streaming Dynamic, Gameplay Ability System (GAS).

**Spec:** `design/gdd/open-world.md`, `design/gdd/storyline-quests.md`, `design/gdd/character-customization.md`, `docs/architecture/adr-0009-open-world-hubs-world-partition-streaming.md`.

---

## Global Constraints

- **Engine Version Floor**: Strictly target Unreal Engine 5.4.4 headers. Never use post-cutoff APIs (`UDataLayerSubsystem` deprecated in UE 5.3+, `TargetHLODLayers`, `ChaosMover`, production `Substrate`).
- **Canonical 6-Region Hierarchy**: Maintain the 6 canonical regions from `design/gdd/open-world.md` §1.1. The 3 roadmap districts are nested Content Hubs / Data Layers within `University_District`, `Industrial_Park`, and `Underground_Network`.
- **Transient Actor Authority Decoupling**: In-world actors hold zero persistent inventory, gold, or quest progress. All state resides in `UGameInstanceSubsystem` instances.
- **Data-Driven Tuning**: No hardcoded streaming thresholds or price multipliers in C++ code; all constants are driven by `UOpenWorldTuningDataAsset`.
- **Monotonic Generation Fencing**: All streaming and teleport transactions use a monotonic `uint64 GenerationID` to discard stale asynchronous callbacks.
- **Automated Tests First**: Every system must be implemented test-first using headless automation tests runnable under `-nullrhi`.

---

## Review Focus

1. **Cell Unload State Loss Prevention**: Despawning an interactive actor (`ABankVaultTerminal`, `AMerchantStallActor`, `ABountyBoardActor`) upon streaming cell unload must never lose deposited items, gold, or active quest progress.
2. **Predictive Distance Clamping Boundary**: Velocity-adaptive streaming distance must strictly clamp to $[D_{\text{min}}, D_{\text{max}}]$ across zero, normal, and extreme velocities ($v \ge 500\,\text{m/s}$).
3. **Composite Readiness Integrity**: Fast-travel or teleportation must strictly gate input until all 5 conditions (WP cells active, sublevel visible, Chaos collision ready, NavMesh valid, persistent records rebound) are fulfilled.
4. **Active Quest Concurrency Ceiling**: Accepting contracts at the bounty board must strictly reject a 6th active quest when 5 are already active (`design/gdd/storyline-quests.md` §2.3).
5. **Sealed Glassware Isolation**: Reagent deposits in the bank must enforce the sealed glassware flag to prevent hazardous material cross-contamination.

---

## Tasks

### Task 1: Scaffolding, ADR Acceptance & Story Unblocking

**Files:**
- Modify: `docs/architecture/adr-0009-open-world-hubs-world-partition-streaming.md`
- Modify: `production/epics/open-world-hubs/EPIC.md`
- Modify: `production/epics/open-world-hubs/story-001-world-partition-districts.md`
- Modify: `production/epics/open-world-hubs/story-002-bank-vault-terminals.md`
- Modify: `production/epics/open-world-hubs/story-003-merchant-stall-guilds.md`
- Modify: `production/epics/open-world-hubs/story-004-dynamic-bounty-boards.md`
- Modify: `production/sprint-status.yaml`

- [ ] **Step 1: Verify ADR-0009 completeness and transition Status to Accepted**
- [ ] **Step 2: Update story files from `Status: Blocked` to `Status: Ready`**
- [ ] **Step 3: Update `production/sprint-status.yaml` stories to `status: ready-for-dev`**

---

### Task 2: Pure C++ Streaming Types & Predictive Math (Story 005-1, Part 1)

**Files:**
- Create: `Source/Labcraft/Public/OpenWorld/OpenWorldStreamingTypes.h`
- Create: `Source/Labcraft/Public/OpenWorld/OpenWorldStreamingMath.h`
- Create: `Source/Labcraft/Private/OpenWorld/OpenWorldStreamingMath.cpp`
- Test: `Source/Labcraft/Private/Tests/OpenWorldStreamingTests.cpp`

**Interfaces:**
- Produces: `FOpenWorldStreamingMath::CalculateStreamingDistance(float BaseDist, float Velocity, float PreloadTime, float MinDist, float MaxDist)`
- Produces: `FOpenWorldStreamingMath::CalculateSectorCone(const FVector& Velocity, float SectorAngleDeg, FVector& OutForward, float& OutAngle)`

- [ ] **Step 1: Write failing automation tests for foot and vehicle streaming distance formulas in `OpenWorldStreamingTests.cpp`**
- [ ] **Step 2: Implement `FOpenWorldStreamingMath` and data structs in `Source/Labcraft/Public/OpenWorld/`**
- [ ] **Step 3: Verify tests pass**

---

### Task 3: Monotonic Generation Coordinator & Readiness State Machine (Story 005-1, Part 2)

**Files:**
- Create: `Source/Labcraft/Public/OpenWorld/OpenWorldTransactionCoordinator.h`
- Create: `Source/Labcraft/Private/OpenWorld/OpenWorldTransactionCoordinator.cpp`
- Test: `Source/Labcraft/Private/Tests/OpenWorldStreamingTests.cpp`

**Interfaces:**
- Produces: `FOpenWorldTransactionCoordinator::BeginTransaction()` returns `uint64 GenerationID`
- Produces: `FOpenWorldTransactionCoordinator::SetReadinessFlag(uint64 GenID, EOpenWorldReadinessCondition Condition, bool bFulfilled)`
- Produces: `FOpenWorldTransactionCoordinator::IsDestinationReady(uint64 GenID)` returns `bool`
- Produces: `FOpenWorldTransactionCoordinator::ValidateCallback(uint64 CallbackGenID)` returns `bool`

- [ ] **Step 1: Write failing automation tests for monotonic generation rejection and 5-point readiness gate**
- [ ] **Step 2: Implement `FOpenWorldTransactionCoordinator` with bitmask flag tracking**
- [ ] **Step 3: Verify tests pass**

---

### Task 4: District Manager & Data Layer Bridge (Story 005-1, Part 3)

**Files:**
- Create: `Source/Labcraft/Public/OpenWorld/WorldPartitionDistrictManager.h`
- Create: `Source/Labcraft/Private/OpenWorld/WorldPartitionDistrictManager.cpp`
- Test: `Source/Labcraft/Private/Tests/OpenWorldStreamingTests.cpp`

**Interfaces:**
- Produces: `UWorldPartitionDistrictManager::ResolveDistrictDataLayer(const FGameplayTag& DistrictTag)`
- Produces: `UWorldPartitionDistrictManager::RequestInteriorSublevel(const FString& SublevelName, bool bInitiallyVisible)`

- [ ] **Step 1: Write tests for district-to-DataLayer resolution and sublevel load parameters**
- [ ] **Step 2: Implement `UWorldPartitionDistrictManager` bridging `UDataLayerManager`**
- [ ] **Step 3: Verify tests pass**

---

### Task 5: Bank Vault Terminal Actor (Story 005-2)

**Files:**
- Create: `Source/Labcraft/Public/Character/BankVaultTerminal.h`
- Create: `Source/Labcraft/Private/Character/BankVaultTerminal.cpp`
- Test: `Source/Labcraft/Private/Tests/OpenWorldBankingTests.cpp`

**Interfaces:**
- Consumes: `UOpenWorldBankingSubsystem::DepositItem`, `WithdrawItem`, `GetOccupiedSlotCount`
- Produces: `ABankVaultTerminal::Interact(AActor* Interactor)`
- Produces: `ABankVaultTerminal::DepositReagent(const FString& ItemId, int32 Quantity, float Purity, bool bSealed)`

- [ ] **Step 1: Write failing automation tests for bank deposit, withdrawal, capacity limit, and cell unload invariance in `OpenWorldBankingTests.cpp`**
- [ ] **Step 2: Implement `ABankVaultTerminal` delegating to `UOpenWorldBankingSubsystem`**
- [ ] **Step 3: Verify tests pass**

---

### Task 6: Merchant Stall Actor & Psychometric Attitude (Story 005-3)

**Files:**
- Create: `Source/Labcraft/Public/Character/MerchantStallActor.h`
- Create: `Source/Labcraft/Private/Character/MerchantStallActor.cpp`
- Test: `Source/Labcraft/Private/Tests/OpenWorldMerchantTests.cpp`

**Interfaces:**
- Consumes: `UOpenWorldMerchantSubsystem::EvaluateMerchantInteraction`, `PurchaseMarketListing`
- Produces: `AMerchantStallActor::Interact(AActor* Interactor)`
- Produces: `AMerchantStallActor::GetDialogueAndPrices(const FPsychometricRadarData& RadarData, FString& OutDialogue, float& OutPriceMultiplier)`

- [ ] **Step 1: Write failing tests for academic vs undercroft psychometric attitude and hazard purchase refusals in `OpenWorldMerchantTests.cpp`**
- [ ] **Step 2: Implement `AMerchantStallActor` with faction tags and subsystem delegates**
- [ ] **Step 3: Verify tests pass**

---

### Task 7: Dynamic Bounty Notice Board Actor (Story 005-4)

**Files:**
- Create: `Source/Labcraft/Public/RPG/BountyBoardActor.h`
- Create: `Source/Labcraft/Private/RPG/BountyBoardActor.cpp`
- Test: `Source/Labcraft/Private/Tests/OpenWorldBountyTests.cpp`

**Interfaces:**
- Consumes: `UOpenWorldMerchantSubsystem::GenerateAdaptiveQuests`
- Consumes: `ULabcraftQuestSubsystem::RegisterObjective`, `RecordAnalyticalVerification`, `IsObjectiveCompleted`
- Produces: `ABountyBoardActor::Interact(AActor* Interactor)`
- Produces: `ABountyBoardActor::AcceptBounty(const FString& BountyId)`

- [ ] **Step 1: Write failing tests for adaptive bounty population, 5-quest concurrency limit, and analytical verification completion in `OpenWorldBountyTests.cpp`**
- [ ] **Step 2: Implement `ABountyBoardActor` bridging procedural recommendations with canonical quest subsystem**
- [ ] **Step 3: Verify tests pass**

---

### Task 8: Verification & Regression Sweep

**Files:**
- Run: Automation test runner across all OpenWorld test groups
- Verify: Reaction Engine, Safety, and Inventory regression suites

- [ ] **Step 1: Execute all unit and integration tests headlessly**
- [ ] **Step 2: Verify zero regression in existing test suites**
- [ ] **Step 3: Document test outputs**

---

### Task 9: Checkpoint & Sprint Finalization

**Files:**
- Modify: `production/sprint-status.yaml`
- Modify: `production/session-state/active.md`

- [ ] **Step 1: Update sprint-status.yaml marking completed stories**
- [ ] **Step 2: Update production/session-state/active.md checkpoint**
