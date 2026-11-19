# Story 003: Gameplay Ability System (GAS) Perks, Attributes & Tier Abilities

> **Epic**: Skill Progression
> **Status**: Complete
> **Layer**: Core
> **Type**: Logic
> **Estimate**: 2.0 days
> **Manifest Version**: 2026-11-19
> **Last Updated**: 2026-11-19

## Context

**GDD**: `design/gdd/skill-progression.md`
**Requirement**: `TR-skill-003` (§1.3 Skill Effect Application), `TR-skill-004` (§1.4 Cooldown Enforcement), `TR-skill-007` (§1.7 Tier-based Unlocks)

**ADR Governing Implementation**: ADR-0007: 14-Discipline Skill Progression, Reaction Quality Valuation & GAS Mastery Architecture
**ADR Decision Summary**: Implement character attribute sets (`ULabcraftAttributeSet`), passive tier perk bonuses (+10% to +50% XP, +1 to +5 inventory slots, +10% to +40% effective yield via transfer loss reduction), and active experimental gameplay abilities governed by cooldown tags.
**ADR Version**: 2026-11-19

**Engine**: Unreal 5.4 | **Risk**: LOW
**Engine Notes**: Utilizes Unreal Engine Gameplay Ability System (`AbilitySystemComponent`, `UAttributeSet`, `FGameplayTag`).

**Control Manifest Rules (this layer)**:
- Required: Attributes must be driven by `UAttributeSet`; ability activation must check cooldown tags; tier bonuses must stack additively or multiplicatively per spec without compounding runaways.
- Forbidden: Ad-hoc raw float modification of character attributes outside GAS effects; activation of abilities while on active cooldown.
- Guardrail: Perk recalculation budget < 0.1 ms upon tier unlock.

---

## Acceptance Criteria

*From GDD `design/gdd/skill-progression.md` §1.3, §1.4, §1.7:*

- [ ] **AC-1 (Tier Attribute Bonuses)**: Unlocking mastery tiers applies designated passive attribute modifiers via Gameplay Effects:
  - Tier 1 (Novice): +10% discipline XP gain, +1 inventory slot.
  - Tier 2 (Adept): +20% discipline XP gain, +2 inventory slots, +10% effective yield retention.
  - Tier 3 (Expert): +30% discipline XP gain, +3 inventory slots, +20% effective yield retention.
  - Tier 4 (Master): +40% discipline XP gain, +4 inventory slots, +30% effective yield retention.
  - Tier 5 (Grandmaster): +50% discipline XP gain, +5 inventory slots, +40% effective yield retention.
- [ ] **AC-2 (GAS Attribute Set Definition)**: `ULabcraftAttributeSet` defines clamp-protected attributes (`DisciplineXPModifier`, `InventorySlotBonus`, `YieldRetentionBonus`, `PipettingPrecisionModifier`, `SafetyReactionWindowModifier`).
- [ ] **AC-3 (Active Experimental Abilities)**: Tier 2+ grants active abilities (e.g. `Ability.Labcraft.EquipmentRepair`, `Ability.Labcraft.ReactionOptimization`, `Ability.Labcraft.EmergencyNeutralize`).
- [ ] **AC-4 (Cooldown Tag Enforcement)**: Activating an ability applies its cooldown Gameplay Tag (e.g. `Cooldown.Ability.ReactionOptimization`, duration: $60.0\,\text{s}$). Attempting activation while the cooldown tag is present returns `false` and cancels execution.
- [ ] **AC-5 (Cross-Tier Bonus Stacking)**: Unlocking higher tiers replaces or upgrades lower tier bonuses cleanly according to perk definition without creating redundant duplicate effect instances.

---

## Implementation Notes

*Derived from ADR-0007 Implementation Guidelines:*

- Author `Source/Labcraft/Public/Progression/LabcraftAttributeSet.h` and `Source/Labcraft/Private/Progression/LabcraftAttributeSet.cpp`.
- Author `Source/Labcraft/Public/Progression/SkillProgressionComponent.h` and `Source/Labcraft/Private/Progression/SkillProgressionComponent.cpp`.
- Provide helper methods `ApplyTierPerks(EDisciplineSkillTree Discipline, EDisciplineMasteryTier Tier)` and `CanActivateAbility(const FGameplayTag& AbilityTag)`.

---

## Out of Scope

*Handled by neighbouring stories — do not implement here:*

- Prerequisite tier checks (handled in Story 001).
- Quality $Q$ calculation formula (handled in Story 002).
- Unbanked XP banking terminal interactions and triage penalties (handled in Story 004).

---

## Files

- `Source/Labcraft/Public/Progression/LabcraftAttributeSet.h`
- `Source/Labcraft/Private/Progression/LabcraftAttributeSet.cpp`
- `Source/Labcraft/Public/Progression/SkillProgressionComponent.h`
- `Source/Labcraft/Private/Progression/SkillProgressionComponent.cpp`
- `Source/Labcraft/Private/Tests/SkillProgressionGASTest.cpp`

---

## QA Test Cases

*Written by qa-lead at story creation:*

- `TC-SKILL-003-A`: Verify Tier 1 grants +10% XP and +1 inventory slot.
- `TC-SKILL-003-B`: Verify Tier 5 grants +50% XP, +5 slots, and +40% yield retention.
- `TC-SKILL-003-C`: Verify active ability execution applies cooldown tag and sets active cooldown timer.
- `TC-SKILL-003-D`: Verify ability execution blocked while cooldown tag is present.
- `TC-SKILL-003-E`: Verify clean removal and re-application of tier perks upon discipline respec.

---

## Test Evidence

Automated unit tests located in `Source/Labcraft/Private/Tests/SkillProgressionGASTest.cpp`.
