# Story 001: Starter Lab Level & GameDefaultMap

> **Epic**: Starter Experience
> **Type**: Integration
> **Status**: In Progress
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

- [ ] New level `Lab_StarterLab.umap` created under `Content/Maps/` with a basic laboratory interior (floor, walls, lighting, workbench surface)
- [ ] Level contains at least one `AGlasswareItemActor` (e.g., beaker) placed on the workbench using Center-of-Mass terrain placement (TR-glassware-003)
- [ ] Level set as `GameDefaultMap` in Project Settings → Maps & Modes
- [ ] Level loads without errors in standalone game and PIE
- [ ] Basic Lumen/Nanite settings applied (per ADR-0004: Nanite disabled on translucent glassware, TranslucencySortPriority set correctly)

## Implementation Notes

- Use `LabcraftEditor` module's asset generation pipeline for glassware placement validation
- Workbench surface must be a `StaticMeshComponent` with collision for physics placement
- Lighting: Stationary/Dynamic lights only (no baked Lightmass) for Lumen GI
- Verify `r.Nanite 0` for translucent materials in Project Settings

## QA Test Cases

*N/A — no qa-lead specs at this tier; implement against the Acceptance Criteria above*

## Test Evidence

Integration test: Level loads in PIE/standalone, GameDefaultMap verified, glassware actor present and physics-settled.

## QA Gaps

None — ADEQUATE per QL-STORY-READY

## Files

- `Config/DefaultGame.ini` — modified (GameDefaultMap set to /Game/Maps/Lab_StarterLab)
- `Config/DefaultEngine.ini` — modified (r.Nanite.TranslucentMaterials=0 for ADR-0004)
- `Source/LabcraftEditor/Public/Commandlets/LabcraftCreateStarterLabCommandlet.h` — created
- `Source/LabcraftEditor/Private/Commandlets/LabcraftCreateStarterLabCommandlet.cpp` — created
- `Source/Labcraft/Private/Tests/Integration/StarterLab_LevelTest.cpp` — created (4 test functions)
