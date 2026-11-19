# Story 004: Basic Lab Workbench Interaction (Blueprint)

> **Epic**: Starter Experience
> **Type**: Integration
> **Status**: Ready
> **ADR**: ADR-0002, ADR-0003
> **ADR Version**: 2026-11-18
> **Engine Risk**: LOW
> **Estimate**: S (1.5 days)
> **Owner**: ue-blueprint-specialist
> **Dependencies**: Story 001 (Level), Story 002 (Character/Controller)
> **Files**: Content/Blueprints/BP_LabWorkbench.uasset, Content/Blueprints/BP_Beaker.uasset, Content/UI/WBP_WorkbenchInteraction.uasset
> **Test**: Source/Labcraft/Private/Tests/Integration/Workbench_InteractionTest.cpp

## Requirement

TR-glassware-001 (Joint DAG), TR-glassware-002 (Torricelli Outflow), TR-inventory-001 (Equipment Slots vs Chemical Mass)

## Acceptance Criteria

1. Blueprint `BP_LabWorkbench` extends `AActor`, placed in starter level
2. Workbench has a `StaticMeshComponent` (table surface) and `BoxComponent` (interaction volume)
3. Player overlaps interaction volume → "Interact" prompt appears (HUD widget)
4. Pressing Interact (E key) → opens a simple interaction widget (UMG) showing "Place Glassware" button
5. Clicking button spawns a `BP_Beaker` (child of `AGlasswareItemActor`) on workbench surface using Center-of-Mass placement
6. Beaker physics: rests on surface, can be picked up (physics handle), Torricelli outflow works if tilted
7. Blueprint uses no C++ (pure BP), follows naming conventions (BP_ prefix)

## Implementation Notes

- `BP_LabWorkbench`: `OnComponentBeginOverlap` → show prompt widget; `OnComponentEndOverlap` → hide
- Interaction widget: `WBP_WorkbenchInteraction` with single button, bound to `E` key via Enhanced Input
- `BP_Beaker`: Child of `AGlasswareItemActor`, uses `StaticMeshComponent` (beaker mesh), `BoxComponent` (collision), enables physics simulation
- Spawn location: trace down from workbench surface + beaker half-height, apply CoM placement (TR-glassware-003)
- Physics handle: use `UPhysicsHandleComponent` on character for pickup/drag
- Torricelli: reuse `AGlasswareItemActor` tilt detection → outflow logic

## QA Test Cases

*N/A — no qa-lead specs at this tier; implement against the Acceptance Criteria above*

## Test Evidence

Integration test: Overlap → prompt → E → widget → click → beaker spawns → physics settles → tilt → outflow.

## QA Gaps

None — ADEQUATE per QL-STORY-READY