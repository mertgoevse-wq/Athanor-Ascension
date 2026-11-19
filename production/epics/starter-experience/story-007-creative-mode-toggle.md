# Story 007: Creative Mode Toggle in Pause Menu

> **Epic**: Starter Experience
> **Type**: UI
> **Status**: Complete
> **ADR**: ADR-0003, ADR-0006
> **ADR Version**: 2026-11-18 (ADR-0003), 2026-11-19 (ADR-0006)
> **Engine Risk**: LOW
> **Estimate**: XS (0.5 days)
> **Owner**: ui-programmer
> **Dependencies**: Story 002 (GameMode), Story 003 (Input)
> **Files**: Content/UI/WBP_PauseMenu.uasset, Source/Labcraft/Public/GameMode/LabcraftGameMode.h/.cpp (bCreativeMode)
> **Test**: Source/Labcraft/Private/Tests/Integration/CreativeMode_UITest.cpp

## Requirement

TR-creative-001 (God Mode), TR-creative-002 (Infinite Resources), TR-creative-006 (Safety Controls)

## Acceptance Criteria

1. Pause menu widget (`WBP_PauseMenu`) created with "Resume", "Creative Mode", "Quit" buttons
2. "Creative Mode" button toggles `bCreativeMode` on `ALabcraftGameMode` (replicates to client)
3. When Creative Mode ON:
   - Infinite chemicals/equipment (ULabcraftInventoryComponent returns unlimited)
   - No safety regulations (ADR-0006: contamination/injury/facility tracks disabled)
   - All labs/skills unlocked (per project.yaml creative_mode settings)
   - Reaction physics remains realistic (ADR-0001, ADR-0005 unchanged)
4. Toggle persists across level transitions
5. UI uses CommonUI (ADR-0004 control manifest approved library)
6. Accessibility: button has text label, keyboard/gamepad navigation works

## Implementation Notes

- `ALabcraftGameMode`: Add `UPROPERTY(Replicated) bool bCreativeMode = false;` + `OnRep_CreativeMode` delegate
- Pause menu: CommonUI `UCommonActivatableWidget`, added to `UILayer_Pause` stack
- Input: Enhanced Input action `IA_Pause` → toggles pause menu visibility
- Creative mode logic in `ULabcraftInventoryComponent`: if `bCreativeMode`, `GetAvailableMoles()` returns `DBL_MAX`, `HasEquipment()` returns `true`
- Safety tracks: `UReactionEngineSubsystem` checks `GetWorld()->GetAuthGameMode<ALabcraftGameMode>()->bCreativeMode` to skip contamination/injury/facility
- Skills: `ULabcraftSkillProgressionComponent` checks `bCreativeMode` for instant unlocks
- Replication: `bCreativeMode` replicates from server → client; client pause menu reads local GameMode

## QA Test Cases

*N/A — no qa-lead specs at this tier; implement against the Acceptance Criteria above*

## Test Evidence

Integration test: Pause menu opens, Creative Mode toggles, inventory unlimited, safety disabled, skills unlocked, persists across level transition. Retained screenshot in `production/qa/evidence/starter-experience-creative.md`.

## QA Gaps

None — ADEQUATE per QL-STORY-READY