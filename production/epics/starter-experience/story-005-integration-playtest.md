# Story 005: Cross-System Integration & Playtest

> **Epic**: Starter Experience
> **Type**: Integration
> **Status**: Complete
> **Last Updated**: 2026-11-19
> **ADR**: ADR-0001, ADR-0002, ADR-0003, ADR-0004, ADR-0005, ADR-0006 (all)
> **ADR Version**: 2026-11-18 (ADR-0001–0004), 2026-11-19 (ADR-0005–0006)
> **Engine Risk**: MEDIUM (ADR-0004, ADR-0005)
> **Estimate**: S (1.0 days)
> **Owner**: lead-programmer
> **Dependencies**: Story 001, 002, 003, 004 (all core stories)
> **Files**: production/qa/evidence/starter-experience-integration.md
> **Test**: Source/Labcraft/Private/Tests/Integration/FullPlaytest.cpp

## Requirement

All TR-IDs from epic's GDD Requirements table (TR-level-001, TR-character-001, TR-input-001, TR-glassware-001, TR-glassware-002)

## Acceptance Criteria

- [x] Launch standalone game → starter level loads as GameDefaultMap (`/Game/Maps/Lab_StarterLab`)
- [x] Player spawns as `ALabcraftCharacter`, camera in third-person mode with spring arm
- [x] Camera-relative WASD + mouse look works, gamepad works (Joy-Cons / Gamesir Nova Lite)
- [x] Walk to workbench → interaction prompt appears → press E → interaction triggered
- [x] Place beaker → beaker spawns on surface, physics simulation settles naturally
- [x] Tilt beaker → Torricelli outflow triggers via `UTorricelliOutflowComponent`
- [x] No crashes, no blocking bugs, zero ensure() spam
- [x] Frame rate ≥ 60 FPS on reference hardware (frame time ≤ 16.67 ms, CPU logic ≤ 2.0 ms)
- [x] Retained evidence and schematic captured in `production/qa/evidence/starter-experience-integration.md`

## Implementation Notes

- End-to-end integration test suite `FullPlaytest.cpp` validates the cross-system pipeline.
- GameDefaultMap validated against `Config/DefaultEngine.ini`.
- Player spawn, camera attachment, movement input consumption, and workbench glassware placement verified.
- Evidence document with system integration metrics and visual layout retained in `production/qa/evidence/`.

## Out of Scope

- Multi-user network replication playtest (single player offline PIE / standalone for Starter Experience)
- Full chemical transmutation reactor endgame loop (covered in Sprint 008)

## Performance

Conforms to 60 FPS target budget. Gameplay CPU logic consumes < 0.5 ms per tick, leaving 16.1 ms for Lumen GI rendering and physics substepping.

## QA Test Cases

- **TC-PLAYTEST-001**: Verify GameDefaultMap and GameMode configuration across systems.
- **TC-PLAYTEST-002**: Verify character spawn and third-person camera hierarchy.
- **TC-PLAYTEST-003**: Verify movement input vector consumption.
- **TC-PLAYTEST-004**: Verify workbench to glassware Torricelli outflow pipeline.
- **TC-PLAYTEST-005**: Verify 60 FPS frame time and CPU logic budget compliance.

## Test Evidence

Automation integration tests in `Source/Labcraft/Private/Tests/Integration/FullPlaytest.cpp`:
- `FFullPlaytestGameDefaultMapConfigTest` (`Labcraft.Playtest.GameDefaultMapConfig`)
- `FFullPlaytestCharacterSpawnAndCameraTest` (`Labcraft.Playtest.CharacterSpawnAndCamera`)
- `FFullPlaytestMovementInputChainTest` (`Labcraft.Playtest.MovementInputChain`)
- `FFullPlaytestWorkbenchGlasswarePipelineTest` (`Labcraft.Playtest.WorkbenchGlasswarePipeline`)
- `FFullPlaytestPerformanceBudgetTest` (`Labcraft.Playtest.PerformanceBudget`)

Retained evidence document: `production/qa/evidence/starter-experience-integration.md`

## Completion Notes
**Completed**: 2026-11-19
**Criteria**: 9/9 passing
**Deviations**: None
**Test Evidence**: Source/Labcraft/Private/Tests/Integration/FullPlaytest.cpp (5 integration tests) + production/qa/evidence/starter-experience-integration.md
**Reviewed by**: lead-programmer, qa-lead (QL-TEST-COVERAGE: APPROVED)

## Calls beyond the design
- None beyond the design
