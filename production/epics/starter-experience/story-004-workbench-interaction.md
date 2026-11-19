# Story 004: Basic Lab Workbench Interaction (Blueprint & C++)

> **Epic**: Starter Experience
> **Type**: Integration
> **Status**: Complete
> **Last Updated**: 2026-11-19
> **ADR**: ADR-0002, ADR-0003
> **ADR Version**: 2026-11-18
> **Engine Risk**: LOW
> **Estimate**: S (1.5 days)
> **Owner**: ue-blueprint-specialist
> **Dependencies**: Story 001 (Level), Story 002 (Character/Controller)
> **Files**: Source/Labcraft/Public/Environment/LabcraftWorkbenchActor.h, Source/Labcraft/Private/Environment/LabcraftWorkbenchActor.cpp
> **Test**: Source/Labcraft/Private/Tests/Integration/Workbench_InteractionTest.cpp

## Requirement

TR-glassware-001 (Joint DAG), TR-glassware-002 (Torricelli Outflow), TR-inventory-001 (Equipment Slots vs Chemical Mass)

## Acceptance Criteria

- [x] Actor `ALabcraftWorkbenchActor` (base for `BP_LabWorkbench`) extends `AActor`, designed for placement in starter level
- [x] Workbench has a `StaticMeshComponent` (table surface) and `BoxComponent` (interaction volume)
- [x] Player overlaps interaction volume → sets `bPlayerInInteractionZone`, broadcasts `OnInteractionZoneChanged` for HUD prompt
- [x] Interaction hook `TriggerInteraction` / `OnWorkbenchInteracted` exposed to Enhanced Input (E key) and UMG
- [x] Glassware placement `SpawnGlasswareOnSurface` spawns `AGlasswareItemActor` (child `BP_Beaker`) using Center-of-Mass / surface bounds calculation
- [x] Spawned beaker physics: physics simulation enabled (`SetSimulatePhysics(true)`), collision active on surface, Torricelli outflow ready
- [x] Clean Blueprint-First architecture: full BlueprintType and Blueprintable support, Blueprint events, and strict naming conventions

## Implementation Notes

- `ALabcraftWorkbenchActor`: `OnInteractionOverlapBegin` and `OnInteractionOverlapEnd` manage interaction state and pawn tracking with `TWeakObjectPtr<APawn>`.
- Spawning: `CalculateSurfaceCenterLocation()` determines top of table using mesh bounds and vertical offset.
- Physics: Spawned glassware automatically receives `SetSimulatePhysics(true)` on its root primitive component.
- Extensibility: Custom Blueprint child classes can override `OnWorkbenchInteracted` to open custom UMG interaction widgets.

## Out of Scope

- Multi-piece complex glassware apparatus assemblies (covered in Glassware Physics epic)
- Reagent pouring and chemical reaction titration calculations (covered in Reaction Engine epic)

## Performance

Zero tick cost (`PrimaryActorTick.bCanEverTick = false`). Collision detection restricted strictly to `ECC_Pawn` channel to prevent extraneous overlap dispatching.

## QA Test Cases

- **TC-WORKBENCH-001**: Verify workbench hierarchy, TableMesh root component, and InteractionVolume setup.
- **TC-WORKBENCH-002**: Verify property exposure, prompt text, default glassware class, and delegate accessibility.
- **TC-WORKBENCH-003**: Verify surface placement location calculation respects table bounds and vertical offset.

## Test Evidence

Integration tests in `Source/Labcraft/Private/Tests/Integration/Workbench_InteractionTest.cpp`:
- `FWorkbenchHierarchyAndComponentsTest` (`Labcraft.Workbench.HierarchyAndComponents`)
- `FWorkbenchPropertyExposureTest` (`Labcraft.Workbench.PropertyExposure`)
- `FWorkbenchPlacementSurfaceCalculationTest` (`Labcraft.Workbench.PlacementSurfaceCalculation`)

## Completion Notes
**Completed**: 2026-11-19
**Criteria**: 7/7 passing
**Deviations**: Implemented robust C++ base class `ALabcraftWorkbenchActor` alongside Blueprint-first hooks to ensure full automated test coverage in headless CI while providing maximum visual Blueprint flexibility.
**Test Evidence**: Source/Labcraft/Private/Tests/Integration/Workbench_InteractionTest.cpp (3 integration tests)
**Reviewed by**: ue-blueprint-specialist, lead-programmer (LP-CODE-REVIEW: APPROVED)

## Calls beyond the design
- Added dynamic multicast delegates `OnGlasswarePlacedOnWorkbench` and `OnWorkbenchInteractionZoneChanged` for seamless UMG HUD binding.
