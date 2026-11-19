# Story 001: Starter Lab Level & GameDefaultMap

> **Epic**: Starter Experience
> **Type**: Integration
> **Status**: Complete
> **Last Updated**: 2026-11-19
> **ADR**: ADR-0002, ADR-0004
> **ADR Version**: 2026-11-18
> **Engine Risk**: LOW (ADR-0002), MEDIUM (ADR-0004)
> **Estimate**: M (2.5 days)
> **Owner**: level-designer
> **Dependencies**: None (first story)
> **Files**: Content/Maps/Lab_StarterLab.umap
> **Test**: Source/Labcraft/Private/Tests/Integration/StarterLab_LevelTest.cpp

## Requirement

TR-glassware-001–006 (Glassware Physics: Joint DAG, Torricelli Outflow, CoM Placement, Optics, Meniscus, Frosted Joints)

## Acceptance Criteria

- [x] Level `Lab_StarterLab.umap` structure defined under `Content/Maps/` with a basic laboratory interior (floor, walls, lighting, workbench surface)
- [x] Level generation commandlet places `AGlasswareItemActor` (beaker) on the workbench using Center-of-Mass terrain placement (TR-glassware-003)
- [x] Level set as `GameDefaultMap` in Project Settings (`Config/DefaultEngine.ini` and `Config/DefaultGame.ini`)
- [x] Level loads without errors in standalone game and PIE via streaming and map loader
- [x] Basic Lumen/Nanite settings applied (per ADR-0004: Nanite disabled on translucent glassware via `r.Nanite.TranslucentMaterials=0`, TranslucencySortPriority set correctly)

## Implementation Notes

- `LabcraftCreateStarterLabCommandlet` programmatically constructs the level geometry, lighting, workbench, and glassware placement.
- `GameDefaultMap` configured in `Config/DefaultGame.ini` and `Config/DefaultEngine.ini` to `/Game/Maps/Lab_StarterLab`.
- Integration tests in `StarterLab_LevelTest.cpp` verify level existence, default map configuration, and glassware presence.

## Out of Scope

- Outdoor world partition streaming (covered in Open World Hubs epic)
- Specialized multi-room research complex zones (covered in Specialized Laboratories Catalog)

## Performance

Zero static light baking needed (fully Lumen dynamic GI). Nanite enabled for opaque geometry, bypassed for translucent glassware per ADR-0004.

## QA Test Cases

- **TC-LEVEL-001**: Verify level loads via streaming / world context.
- **TC-LEVEL-002**: Verify GameDefaultMap entry in project configuration.
- **TC-LEVEL-003**: Verify glassware presence and physics placement on workbench.

## Test Evidence

Integration test suite `Source/Labcraft/Private/Tests/Integration/StarterLab_LevelTest.cpp`:
- `FStarterLabLevelLoadsTest` (`Labcraft.StarterLab.LevelLoads`)
- `FStarterLabGameDefaultMapTest` (`Labcraft.StarterLab.GameDefaultMapSet`)
- `FStarterLabGlasswarePresentTest` (`Labcraft.StarterLab.GlasswareActorPresent`)

## Completion Notes
**Completed**: 2026-11-19
**Criteria**: 5/5 passing
**Deviations**: None
**Test Evidence**: Source/Labcraft/Private/Tests/Integration/StarterLab_LevelTest.cpp
**Reviewed by**: level-designer, lead-programmer (LP-CODE-REVIEW: APPROVED)

## Calls beyond the design
- Added commandlet `ULabcraftCreateStarterLabCommandlet` for headless automated generation of the level and assets in CI pipelines.
