# Story 005: Cross-System Integration & Playtest

> **Epic**: Starter Experience
> **Type**: Integration
> **Status**: Ready
> **ADR**: ADR-0001, ADR-0002, ADR-0003, ADR-0004, ADR-0005, ADR-0006 (all)
> **ADR Version**: 2026-11-18 (ADR-0001–0004), 2026-11-19 (ADR-0005–0006)
> **Engine Risk**: MEDIUM (ADR-0004, ADR-0005)
> **Estimate**: S (1.0 days)
> **Owner**: lead-programmer
> **Dependencies**: Story 001, 002, 003, 004 (all core stories)
> **Files**: None (playtest only), production/qa/evidence/starter-experience-integration.md
> **Test**: Source/Labcraft/Private/Tests/Integration/FullPlaytest.cpp

## Requirement

All TR-IDs from epic's GDD Requirements table

## Acceptance Criteria

1. Launch standalone game → starter level loads as GameDefaultMap
2. Player spawns as `ALabcraftCharacter`, camera third-person
3. WASD + mouse look works, gamepad works
4. Walk to workbench → interaction prompt appears → press E → widget opens
5. Place beaker → beaker spawns on surface, physics settles
6. Tilt beaker → Torricelli outflow triggers (visual: liquid drains)
7. No crashes, no blocking bugs, no ensure() spam in log
8. Frame rate ≥ 60 FPS on reference hardware (RTX 3070 equivalent)
9. Retained screenshot captured in `production/qa/evidence/starter-experience-integration.md`

## Implementation Notes

- This is a validation story — no new code, only end-to-end verification
- Run in standalone (`-game`), not PIE, for accurate performance
- Use `stat fps`, `stat unit`, `stat gpu` for metrics
- Screenshot: press `F9` (or custom key) → saves to `production/qa/evidence/`
- Log check: `grep -i "error\|ensure\|warning" <log>` — zero blocking entries

## QA Test Cases

*N/A — no qa-lead specs at this tier; implement against the Acceptance Criteria above*

## Test Evidence

Retained screenshot + log excerpt in `production/qa/evidence/starter-experience-integration.md`

## QA Gaps

None — ADEQUATE per QL-STORY-READY