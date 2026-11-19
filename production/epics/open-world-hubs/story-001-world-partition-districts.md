# Story 005-1: World Partition District Streaming, Spatial Cells & Predictive Preloading

> **Epic**: [open-world-hubs](EPIC.md)  
> **Type**: Integration  
> **Status**: Complete  
> **Estimate**: 2.0 days  
> **Requirement**: `TR-open-001`, `TR-open-004`, `TR-open-007` (from `design/gdd/open-world.md` §1.1, §2.1, §2.4)  
> **ADR Governing Implementation**: [ADR-0009](../../docs/architecture/adr-0009-open-world-hubs-world-partition-streaming.md) (Accepted)  
> **ADR Decision Summary**: World Partition spatial grid ($64\,\text{m}$) with `UWorldPartitionStreamingSourceComponent`, directional sector cone for vehicles, predictive streaming distance formula ($D_{\text{stream}}$), `UDataLayerManager` activation, and 5-point composite destination readiness gate.  
> **ADR Version**: 2026-11-19  
> **Manifest Version**: 2026-11-19  
> **Control Manifest Rules**: Feature Layer Rules  
> **Engine**: Unreal Engine 5.4.4  
> **Risk**: LOW  
> **Engine Notes**: Strictly avoid deprecated `UDataLayerSubsystem` (deprecated in UE 5.3+; use `UDataLayerManager`). Use `TargetGrids` instead of deprecated `TargetHLODLayers`. Decouple pure C++ math (`FOpenWorldStreamingMath`) from engine actors for headless testability.  

---

## Context

The metropolitan alchemical city of Athanor requires seamless spatial level streaming across three major metropolitan content hubs nested within the canonical 6-region hierarchy (`design/gdd/open-world.md` §1.1):
1. **Royal Sanctuary & University** (nested in `University_District`, Data Layer `DL_Sanctuary`)
2. **Artisan Harbor & Guildworks** (nested in `Industrial_Park`, Data Layer `DL_Harbor`)
3. **Undercroft Slums & Alchemical Black Market** (nested in `Underground_Network`, Data Layer `DL_Undercroft`)

Streaming must dynamically preload terrain and facilities using velocity-adaptive distance clamping without frame hitches or asset pop-in, while supporting authored enclosed sublevel instances for subterranean vaults.

---

## Acceptance Criteria

1. **Canonical Region & Data Layer Resolution**: Spatial streaming identifies the player's parent canonical region (`University_District`, `Industrial_Park`, `Underground_Network`) and activates the corresponding nested hub Data Layer via `UDataLayerManager`.
2. **Predictive Streaming Math ($D_{\text{stream}}$)**: Calculates predictive streaming distance via:
   $$D_{\text{stream}} = \text{clamp}(D_{\text{base}} + \|\vec{v}_{\text{source}}\| \times T_{\text{preload}}, D_{\text{min}}, D_{\text{max}})$$
   - On-foot: $D_{\text{base}} = 300\,\text{m}$, $T_{\text{preload}} = 4.0\,\text{s}$, clamped to $[150\,\text{m}, 600\,\text{m}]$.
   - Vehicle: $D_{\text{base}} = 600\,\text{m}$, $T_{\text{preload}} = 8.0\,\text{s}$, clamped to $[300\,\text{m}, 1500\,\text{m}]$.
3. **Streaming Source Profile Switching**: On-foot movement emits a spherical streaming source shape; vehicle entry switches to a directional sector cone (`bIsSector = true`, $90^\circ$ angle) aligned with the velocity vector.
4. **Enclosed Interior Sublevel Isolation**: Subterranean catacombs and bank vaults are requested via `ULevelStreamingDynamic::LoadLevelInstance` with `bInitiallyVisible = false`. Cells are only set visible once readiness passes.
5. **Composite Destination Readiness Gate**: Destination arrival (teleport or high-speed transit) gates player input and camera transition until all 5 conditions clear:
   - Target WP cells report `EWorldPartitionRuntimeCellState::Activated`.
   - Linked `ULevelStreamingDynamic` instances report `IsLevelVisible() == true`.
   - Chaos physics collision query confirms floor/corridor geometry.
   - NavMesh projection confirms traversable bounds.
   - Persistent facility records are bound to active actor proxies.
6. **Monotonic Generation Fencing**: Rapid boundary crossings increment a monotonic `uint64 GenerationID`. Outdated asynchronous streaming callbacks are rejected.
7. **Source Cell Retention**: Source recovery cells remain resident across an `UnloadHysteresisBuffer = 50.0\,\text{m}` until destination ownership commits.

---

## QA Test Cases

### Test 1: `FOpenWorldFootStreamingDistanceTest` (Automated Unit Test)
- **Given**: On-foot tuning asset ($D_{\text{base}}=300\,\text{m}$, $T_{\text{preload}}=4.0\,\text{s}$, limits $[150, 600]\,\text{m}$).
- **When**: Evaluating velocities $v=0.0\,\text{m/s}$, $v=50.0\,\text{m/s}$, and $v=100.0\,\text{m/s}$.
- **Then**: Calculated distance equals exactly $300.0\,\text{m}$, $500.0\,\text{m}$, and clamped $600.0\,\text{m}$ respectively.

### Test 2: `FOpenWorldVehicleSectorStreamingTest` (Automated Unit Test)
- **Given**: Vehicle tuning asset ($D_{\text{base}}=600\,\text{m}$, $T_{\text{preload}}=8.0\,\text{s}$, limits $[300, 1500]\,\text{m}$).
- **When**: Evaluating velocity $v=100.0\,\text{m/s}$ forward vector $\langle 1, 0, 0 \rangle$.
- **Then**: Streaming distance is $1400.0\,\text{m}$, source shape reports `bIsSector = true`, and sector angle is $90^\circ$.

### Test 3: `FOpenWorldCompositeReadinessGateTest` (Automated Integration Test)
- **Given**: A transition transaction with 5 readiness flags initialized to false.
- **When**: WP cells activate, sublevel becomes visible, Chaos collision confirms, NavMesh projects, and subsystem binds sequentially.
- **Then**: `IsDestinationReady()` returns false when any single condition is unfulfilled and transitions to true only when all 5 conditions are fulfilled.

### Test 4: `FOpenWorldGenerationFencingTest` (Automated Unit Test)
- **Given**: An active streaming transaction at `GenerationID = 101`.
- **When**: Player reverses movement, triggering `GenerationID = 102`, followed by an asynchronous callback returning from `GenerationID = 101`.
- **Then**: Coordinator rejects the callback, discards completion commits, and retains source recovery cells.

---

## Test Evidence

- Automated unit and integration tests passing in headless `-nullrhi` mode (`Source/Labcraft/Private/Tests/OpenWorldStreamingTests.cpp`).
- Retained screenshot of district transition boundary in `production/qa/evidence/story-005-1-district-streaming.png` (once level scaffolding exists).

---

## Dependencies

- Depends on: ADR-0009 (Proposed), `design/gdd/open-world.md`
- Blocks: Story 005-2, Story 005-3, Story 005-4

---

## Implementation Files

- `Source/Labcraft/Public/OpenWorld/OpenWorldStreamingTypes.h` (Pure C++ structs, tuning enums, readiness bitmasks)
- `Source/Labcraft/Public/OpenWorld/OpenWorldStreamingMath.h` & `.cpp` (Pure C++ predictive streaming and sector math)
- `Source/Labcraft/Public/OpenWorld/OpenWorldTransactionCoordinator.h` & `.cpp` (Monotonic generation fencing and readiness state machine)
- `Source/Labcraft/Public/OpenWorld/WorldPartitionDistrictManager.h` & `.cpp` (Data Layer manager bridge and streaming source component manager)
- `Source/Labcraft/Private/Tests/OpenWorldStreamingTests.cpp` (Automation test suite)
