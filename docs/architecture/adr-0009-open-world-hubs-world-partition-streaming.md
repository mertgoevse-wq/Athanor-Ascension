# ADR-0009: Open World Hubs, World Partition Spatial Streaming & District Macro-Loop Architecture

## Status
Accepted

## Date
2026-11-19

## Last Verified
2026-11-19

## Decision Makers
- Technical Director (World Architecture, Spatial Streaming & Concurrency)
- Unreal Specialist (UE 5.4.4 World Partition, DataLayerManager & Level Streaming)
- Lead Programmer (Subsystem Authority & Transient Actor Decoupling)
- Systems Designer (Municipal Economy & Psychometric District Progression)

## Summary
Establishes the architectural foundation for transitioning *Athanor Ascension: Labcraft* into a seamless open world within Unreal Engine 5.4.4 (`++UE5+Release-5.4-CL-35576357`). Reconciles the 3 metropolitan roadmap districts as nested content hubs and Data Layers within the 6 canonical world regions (`design/gdd/open-world.md` §1.1). Enforces a strict separation of authority: in-world physical terminals (`ABankVaultTerminal`, `AMerchantStallActor`, `ABountyBoardActor`) are transient, non-ticking spatial actors in streaming cells that delegate all durable state, transactions, and saves to `UGameInstanceSubsystem` instances (`UOpenWorldBankingSubsystem`, `UOpenWorldMerchantSubsystem`, `ULabcraftQuestSubsystem`). Defines a 5-point composite destination readiness gate, monotonic generation ID fencing, authored interior sublevel streaming via `ULevelStreamingDynamic`, and pure C++ algorithmic decoupling (`FOpenWorldStreamingMath`, `FOpenWorldTransactionCoordinator`) to enable deterministic headless testing under `-nullrhi`.

## Engine Compatibility

| Field | Value |
|-------|-------|
| **Engine** | Unreal Engine 5.4.4 (target) / 5.8 (reference) |
| **Domain** | World Architecture / World Partition / Level Streaming / Subsystems |
| **Layer** | Feature / Foundation Bridge |
| **Knowledge Risk** | LOW |
| **References Consulted** | `design/gdd/open-world.md`, `design/gdd/storyline-quests.md`, `project.yaml`, `Engine/Source/Runtime/Engine/Classes/WorldPartition/WorldPartitionStreamingSourceComponent.h`, `Engine/Source/Runtime/Engine/Classes/WorldPartition/DataLayer/DataLayerManager.h` |
| **Post-Cutoff APIs Avoided** | Deprecated `UDataLayerSubsystem` (UE 5.3+ deprecated; use `UDataLayerManager`), `TargetHLODLayers` (deprecated; use `TargetGrids`), `ChaosMover`, `MegaLights`, production `Substrate` |
| **Verification Required** | Pure C++ predictive streaming distance math, generation rejection on movement reversal, composite readiness state machine, and subsystem item/gold/quest persistence across cell unloads |

## ADR Dependencies

| Field | Value |
|-------|-------|
| **Depends On** | ADR-0003 (Dual-Resource Inventory & Molar Accounting), ADR-0006 (Three-Track Safety), ADR-0007 (Skill Progression & GAS Mastery), ADR-0008 (Spagyric Summoning) |
| **Enables** | Epic: `open-world-hubs`, Sprint 005 (Stories 005-1 through 005-4) |
| **Blocks** | Implementation of Stories 005-1, 005-2, 005-3, and 005-4 until Accepted by user |
| **Ordering Note** | Bridges core simulation and inventory subsystems into the spatial world partition runtime |

## Context

### Problem Statement
Laboratory simulation in prior sprints occurred in isolated workbenches. Sprint 005 introduces the metropolitan city of Athanor, requiring seamless spatial streaming across diverse municipal districts, high-security banking facilities, dynamic barter guild stalls, and adaptive bounty quest boards. The architecture must guarantee:
1. **Zero State Loss on Streaming Cell Unload**: In-world interactive actors can be spawned and despawned dynamically as the player moves through streaming cells without risking inventory corruption, gold duplication, or quest desynchronization.
2. **Deterministic Seamless Streaming**: Predictive preloading must adapt to player velocity without visual pop-in, hitching, or race conditions during rapid boundary crossings.
3. **Interior Enclosure Isolation**: Underground catacombs and bank vaults require distinct physics and lighting bounds, requiring dynamic sublevel streaming rather than monolithic exterior cells.
4. **Adherence to Canonical Region Registry**: GDD §1.1 defines 6 immutable world regions (`University_District`, `Industrial_Park`, `Underground_Network`, `Research_Campus`, `Environmental_Zone`, `Cosmetic_Valley`). Roadmap districts must integrate cleanly into this hierarchy.
5. **Headless Testability**: The core streaming decisions, distance curves, transaction fencing, and subsystem delegates must be verifiable in automated C++ tests without requiring heavy `.umap` editor assets.

---

## Decision

### 1. Canonical 6-Region Hierarchy & Nested Metropolitan Hubs
The 6 canonical world regions defined in `design/gdd/open-world.md` §1.1 remain the top-level immutable spatial containers. The three roadmap districts are authored as nested Content Hubs and Data Layers within their respective parent regions:

| Canonical World Region | Nested Metropolitan Hub | Primary Function | Authority Subsystems |
|---|---|---|---|
| `University_District` | **The Royal Sanctuary & University** | Academic towers, analytical facilities, strict safety governance | `UOpenWorldBankingSubsystem`, `ULabcraftQuestSubsystem` |
| `Industrial_Park` | **The Artisan Harbor & Guildworks** | Glassblowing furnaces, bulk reagent docks, merchant guilds | `UOpenWorldMerchantSubsystem`, `UOpenWorldBankingSubsystem` |
| `Underground_Network` | **The Undercroft Slums & Alchemical Black Market** | Catacombs, contraband trading, unlicensed synthesis | `UOpenWorldMerchantSubsystem`, `ULabcraftQuestSubsystem` |
| `Research_Campus` | *Future Expansion (Sprint 006)* | Advanced synthesis labs, cyclotron accelerators | — |
| `Environmental_Zone` | *Future Expansion (Sprint 007)* | Wilderness scavenging, geothermal field sites | — |
| `Cosmetic_Valley` | *Future Expansion (Sprint 008)* | Artisan residency, high-society alchemical salons | — |

Runtime district tags are structured hierarchically: `Region.University_District.Hub.RoyalSanctuary`.

### 2. World Partition Streaming Source & Predictive Distance Formula
Exterior streaming is driven by `UWorldPartitionStreamingSourceComponent` attached to the player pawn / vehicle controller using `FStreamingSourceShape`.
- **On-Foot Profile**: Spherical source radius ($D_{\text{base}} = 300\,\text{m}$, $T_{\text{preload}} = 4.0\,\text{s}$).
- **Occupied Vehicle Profile**: Directional sector cone (`bIsSector = true`, sector angle $90^\circ$, $D_{\text{base}} = 600\,\text{m}$, $T_{\text{preload}} = 8.0\,\text{s}$) oriented along the vehicle velocity vector $\vec{v}$.

**Predictive Streaming Distance Formula**:
$$D_{\text{stream}} = \text{clamp}\left(D_{\text{base}} + \|\vec{v}_{\text{source}}\| \times T_{\text{preload}}, D_{\text{min}}, D_{\text{max}}\right)$$

Tuning constants are externalized into `UOpenWorldTuningDataAsset`:
- On-Foot: $D_{\text{min}} = 150\,\text{m}$, $D_{\text{max}} = 600\,\text{m}$, $T_{\text{preload}} = 4.0\,\text{s}$.
- Vehicle: $D_{\text{min}} = 300\,\text{m}$, $D_{\text{max}} = 1500\,\text{m}$, $T_{\text{preload}} = 8.0\,\text{s}$.

Runtime Data Layer mutations must use `UDataLayerManager` via `UDataLayerManager::SetDataLayerRuntimeState()`, strictly avoiding the deprecated `UDataLayerSubsystem`.

### 3. Enclosed Interior Sublevel Streaming Contract
Enclosed spaces (subterranean catacombs, bank vaults) are authored as discrete sublevels instanced via `ULevelStreamingDynamic::LoadLevelInstance(FLoadLevelInstanceParams)`.
- Preloading must specify `bInitiallyVisible = false` to suppress visual pop-in while assets stream and physics warms up.
- Activation sets `SetShouldBeVisible(true)` only after the destination readiness gate clears.
- Unloading must execute `SetIsRequestingUnloadAndRemoval(true)` followed by garbage collection flushing.

### 4. Composite Destination Readiness Gate (5 Conditions)
Engine `IsStreamingCompleted()` is rejected as a sole readiness check because it returns trivial true on unconfigured sources, ignores dynamic level instances, and does not test collision or navigation. Readiness requires all five conditions:
1. **World Partition Cells Active**: Target spatial cells report `EWorldPartitionRuntimeCellState::Activated`.
2. **Sublevel Visibility Active**: Linked `ULevelStreamingDynamic` instances report `IsLevelVisible() == true`.
3. **Chaos Collision Ready**: Physics scene queries confirm collision geometry is active in the destination corridor.
4. **NavMesh Projection Valid**: `UNavigationSystemV1::ProjectPointToNavigation` returns a valid location for AI construct and NPC traversal.
5. **Durable Subsystem Rebound**: Persistent entity and facility records are re-bound to active actor proxies.

### 5. Monotonic Generation ID Fencing & Source Retention
To prevent race conditions during rapid boundary crossings or movement reversals:
- Every streaming transaction is tagged with a monotonic `uint64 GenerationID`.
- Asynchronous callbacks returning with an older `GenerationID` are rejected; their results cannot mutate player position, commit vault deposits, or trigger quest completions.
- Source recovery cells are retained in memory across an `UnloadHysteresisBuffer = 50.0\,\text{m}` until the destination gate confirms complete activation.

### 6. Authority Decoupling: Transient In-World Actors vs. Durable Subsystems
In-world physical actors are strictly spatial presentation proxies:
- `ABankVaultTerminal`: Owns static mesh, collision trigger, interaction prompt, and terminal audio. Holds **zero** inventory or slot state. Delegates all queries and transactions to `UOpenWorldBankingSubsystem`.
- `AMerchantStallActor`: Owns stall mesh, merchant NPC visual representation, dialogue trigger, and faction tag. Delegates psychometric attitude evaluation, catalog pricing, and purchasing to `UOpenWorldMerchantSubsystem`.
- `ABountyBoardActor`: Owns notice board mesh, interaction volume, and parchment visualizers. Reads recommended bounties from `UOpenWorldMerchantSubsystem` and routes quest activations to canonical `ULabcraftQuestSubsystem`.
- When a cell unloads, these actors despawn without data loss. When the cell streams back in, newly spawned actor proxies query the subsystems to populate their visual state.

### 7. Headless Test Architecture
Streaming formulas and transaction state machines are decoupled into pure C++ structs:
- `FOpenWorldStreamingMath`: Stateless calculation of $D_{\text{stream}}$, sector cones, and hysteresis.
- `FOpenWorldTransactionCoordinator`: Monotonic generation allocation, readiness bitmask tracking, and stale callback rejection.
This allows all automation tests to execute headlessly under `-nullrhi` without requiring engine `.umap` assets.

---

## Consequences

### Positive
- Strict systemic integrity: cell unloads cannot destroy items, gold, or quest progress.
- High performance: predictive streaming prevents hitching while directional sector cones minimize memory footprint.
- Full compliance with canonical 6-region design hierarchy while fulfilling the 3 metropolitan roadmap hubs.
- Headless test coverage ensures CI/CD verification without heavy graphical rendering.

### Negative
- Requires maintaining dual structures: transient in-world spatial actors and persistent subsystem records.
- Initial project scaffolding requires establishing `Config/DefaultEngine.ini` and placeholder level structures for full editor execution.

---

## GDD Requirements Addressed

| Requirement ID | Description | Architectural Solution |
|---|---|---|
| `TR-open-001` | Seamless Transition between districts | World Partition $64\,\text{m}$ grid streaming with predictive distance formula |
| `TR-open-002` | Facility Persistence across streaming unloads | Decoupled `UOpenWorldBankingSubsystem` managing durable vault slots |
| `TR-open-004` | World Partition spatial cells and Level Streaming | `UWorldPartitionStreamingSourceComponent` + `UDataLayerManager` |
| `TR-open-007` | Predictive streaming distance ($D_{\text{stream}}$ formula) | `FOpenWorldStreamingMath::CalculateStreamingDistance` |
| `TR-inventory-004` | Bank / Stash storage and glassware isolation | `UOpenWorldBankingSubsystem::DepositItem` with sealed glassware flags |
| `TR-character-005` | Psychometric radar attitude modulation | `UOpenWorldMerchantSubsystem::EvaluateMerchantInteraction` |
| `TR-story-002` | Mentor/Rival/Regulator Triad dialogue | Faction-specific merchant attitude response matrix |
| `TR-story-004` | Canonical Quest Record integrity | Dynamic bounty boards routing activations to `ULabcraftQuestSubsystem` |
| `TR-story-005` | Deterministic quest state transitions | Locked $\rightarrow$ Available $\rightarrow$ Active $\rightarrow$ Completed state machine |
| `TR-story-006` | Availability and conflict rules | 5 active quest limit and objective verification gating |
