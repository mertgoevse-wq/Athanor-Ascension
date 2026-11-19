# ADR-0007: 14-Discipline Skill Progression, Reaction Quality Valuation & GAS Mastery Architecture

## Status
Accepted

## Date
2026-11-19

## Last Verified
2026-11-19

## Decision Makers
- Systems Designer (Progression & Economy)
- Technical Director (Gameplay Ability System & Architecture)
- Lead Programmer (C++ Subsystems & Determinism)

## Summary
Solves the challenge of translating authentic chemical synthesis, analytical instrumentation, and laboratory experimentation into structured, rewarding RPG progression without relying on arbitrary leveling grind or breaking physical simulation. Decides to implement a dedicated `USkillProgressionSubsystem` and Gameplay Ability System (GAS) bridge managing 14 discipline skill trees across 5 mastery tiers (Novice, Adept, Expert, Master, Grandmaster), an objective multi-parameter Reaction Quality valuation engine ($Q = 0.40Y + 0.30P + 0.15S + 0.10N + 0.05E$), exponential XP curve scaling, passive attribute modifiers (yield, speed, slot capacity), active experimental abilities, and an unbanked/banked XP state machine that directly integrates with the clinic triage evacuation penalty (10% unbanked XP deduction) established in ADR-0006.

## Engine Compatibility

| Field | Value |
|-------|-------|
| **Engine** | Unreal Engine 5.4.4 (target) / 5.8 (reference) |
| **Domain** | Gameplay / Progression / GAS |
| **Layer** | Core |
| **Knowledge Risk** | LOW |
| **References Consulted** | `docs/engine-reference/unreal/VERSION.md`, `design/gdd/skill-progression.md`, `Source/LabcraftReactionEngine/Public/Kinetics/ReactionEngineSubsystem.h`, `Source/Labcraft/Public/Safety/EmergencyTriageSubsystem.h` |
| **Post-Cutoff APIs Used** | None (pure C++ data structures, Gameplay Ability System `UAbilitySystemComponent`, `UAttributeSet`, `FGameplayTag`) |
| **Verification Required** | Deterministic $Q$ calculation within $\pm 10^{-5}$, exact monotonic XP tier threshold curves, prerequisite validation across 14 trees, and unbanked XP loss without touching banked mastery |

## ADR Dependencies

| Field | Value |
|-------|-------|
| **Depends On** | ADR-0001 (Pure C++ Numerical Kinetic Solver), ADR-0003 (Dual-Resource Inventory), ADR-0005 (Thermodynamics & Phase Equilibrium), ADR-0006 (Safety & Accidents Suite) |
| **Enables** | Epic: `skill-progression`, Sprint 003 |
| **Blocks** | Epic `skill-progression` implementation stories |
| **Ordering Note** | Consumes reaction purity, yield, and stability from `ReactionEngine` and feeds attribute modifiers back into laboratory throughput |

## Context

### Problem Statement
In traditional RPGs, crafting progression relies on repetitive clicking or recipe grinding. In *Athanor Ascension: Labcraft*, synthesis is governed by differential thermodynamic and kinetic equations. Players need a progression architecture that objectively measures experimental mastery (yield, purity, thermodynamic stability, novelty, experimental rigor) and translates that quality ($Q$) into domain expertise across 14 scientific disciplines without distorting underlying physical simulation. Furthermore, character progression must interface with the Gameplay Ability System (GAS) to modify player capabilities (pipetting precision, equipment repair, reaction optimization, safety reflexes) and enforce risk-reward through the unbanked XP mechanic.

### Constraints
- **Simulation Invariance**: Gaining skill points must never modify the laws of thermodynamics or reaction rate constants ($k(T)$). Instead, skills modify player execution parameters (titration jitter, pipetting volume error, equipment setup speed, reagent loss during transfer, warning threshold indicators).
- **Strict Discipline Separation**: The 14 disciplines must maintain independent progress tracks, with cross-discipline synergies modeled via explicit perk prerequisites rather than blended monolithic levels.
- **Save/Load Determinism**: All accrued XP (banked and unbanked), unlocked perk tags, and active cooldowns must serialize deterministically without floating-point accumulation drift.
- **GAS Integration**: Character attributes (Max HP, Dexterity, Chemical Tolerance, Inventory Capacity) must use `UAttributeSet` and gameplay effects rather than ad-hoc actor variables.

### Requirements
- **TR-skill-001 - TR-skill-004**: Novice tier baseline, monotonic tier advancement, skill effect application via GAS, and ability cooldown enforcement.
- **TR-skill-005 - TR-skill-008**: 14 discipline trees $\times$ 5 tiers, Reaction Quality $Q$ formula ($0.40Y + 0.30P + 0.15S + 0.10N + 0.05E$), tier-based perk unlocks, and unbanked XP banking at laboratory terminals with respec mechanics.

## Decision

We decide to architect `LabcraftSkillProgression` in `Source/Labcraft/` structured around three primary components:

1. **`USkillProgressionSubsystem` (GameInstance Subsystem)**:
   - Authoritative registry for 14 discipline skill trees (`EDisciplineSkillTree`).
   - Evaluates incoming experiment and reaction outcomes against the Reaction Quality formula ($Q$).
   - Calculates raw and scaled XP:
     $$X_{raw} = B \cdot \left(\frac{Q}{100}\right) \cdot D \cdot M$$
   - Manages unbanked vs banked XP states, tier transitions (Novice $\to$ Adept $\to$ Expert $\to$ Master $\to$ Grandmaster), and terminal banking interactions.

2. **`USkillProgressionComponent` (Actor Component)**:
   - Attached to the player character (`ALabcraftCharacter`).
   - Interfaces directly with `UAbilitySystemComponent` (`GAS`) to grant passive gameplay effects (`UGameplayEffect`) and active gameplay abilities (`UGameplayAbility`).
   - Applies attribute buffs: +10% to +50% XP bonuses, +1 to +5 inventory slots, and +10% to +40% effective synthetic yields via reduced physical transfer spillage.

3. **`ULabcraftAttributeSet` (GAS Attribute Set)**:
   - Declares core progression attributes: `CharacterLevel`, `Dexterity`, `ReactionPurityBonus`, `EquipmentDurabilityMod`, `UnbankedXP`, `BankedXP`.

```
+-------------------------------------------------------------------------------+
|                       Reaction Engine & Analytical Suite                      |
|                     (Yield Y, Purity P, Stability S, Novelty N)               |
+-------------------------------------------------------------------------------+
                                       |
                                       v
+-------------------------------------------------------------------------------+
|                        USkillProgressionSubsystem                             |
|  1. Compute Quality Q = 0.40Y + 0.30P + 0.15S + 0.10N + 0.05E                 |
|  2. Calculate XP = BaseXP * (Q/100) * Difficulty * Multiplier                 |
|  3. Award to Unbanked XP Buffer for Target Discipline                         |
+-------------------------------------------------------------------------------+
           |                                                       |
           v                                                       v
+-----------------------------+                         +-----------------------+
|  Laboratory Terminal / Desk |                         | Emergency Triage Bay  |
|  - Bank Unbanked XP (100%)  |                         | (ADR-0006 Clinic)     |
|  - Advance Mastery Tiers    |                         | - Deducts 10%         |
|  - Reallocate Perks (Respec)|                         |   Unbanked XP         |
+-----------------------------+                         +-----------------------+
           |
           v
+-------------------------------------------------------------------------------+
|                         USkillProgressionComponent                            |
|             (Integrates with Gameplay Ability System / UAttributeSet)          |
|  - Applies Passive Attribute Buffs (Transfer Efficiency, Pipetting Precision) |
|  - Grants Active Experimental Abilities & Tier Unlocks                        |
+-------------------------------------------------------------------------------+
```

### Key Data Types

```cpp
UENUM(BlueprintType)
enum class EDisciplineSkillTree : uint8
{
    OrganicChemistry,
    InorganicSynthesis,
    PhysicalThermodynamics,
    AnalyticalSpectrometry,
    Biochemistry,
    Radiochemistry,
    Astrochemistry,
    HighPressurePyrotechnics,
    Microfluidics,
    MaterialsScience,
    ChemicalEngineering,
    ComputationalCheminformatics,
    ArcheologicalAlchemy,
    SpagyricAlchemical
};

UENUM(BlueprintType)
enum class EDisciplineMasteryTier : uint8
{
    Novice = 1,
    Adept = 2,
    Expert = 3,
    Master = 4,
    Grandmaster = 5
};

USTRUCT(BlueprintType)
struct FReactionQualityParameters
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite) double YieldPercentage = 0.0;     // 0.0 to 100.0
    UPROPERTY(EditAnywhere, BlueprintReadWrite) double PurityPercentage = 0.0;    // 0.0 to 100.0
    UPROPERTY(EditAnywhere, BlueprintReadWrite) double StabilityPercentage = 0.0; // 0.0 to 100.0
    UPROPERTY(EditAnywhere, BlueprintReadWrite) double NoveltyPercentage = 0.0;   // 0.0 to 100.0
    UPROPERTY(EditAnywhere, BlueprintReadWrite) double RigorPercentage = 0.0;     // 0.0 to 100.0
};

USTRUCT(BlueprintType)
struct FDisciplineProgressRecord
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite) EDisciplineSkillTree Discipline;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) EDisciplineMasteryTier CurrentTier = EDisciplineMasteryTier::Novice;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) double BankedXP = 0.0;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) double UnbankedXP = 0.0;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 AllocatedPerkPoints = 0;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FGameplayTag> UnlockedPerkTags;
};
```

## Consequences

### Positive
- **Authentic RPG loop without arbitrary grinding**: High-purity, well-planned syntheses yield dramatically higher XP ($Q \approx 95 \implies \text{Full XP}$) than sloppy, contaminated reactions ($Q \approx 20 \implies 80\%\ \text{penalty}$).
- **Meaningful risk through unbanked XP**: Players working in the lab carry unbanked XP; catastrophic runaway or toxic incapacitation leading to clinic triage costs $10\%$ of unbanked XP, reinforcing laboratory safety discipline without frustrating death screens.
- **Seamless GAS compatibility**: Attributes and abilities use Unreal's industry-standard Gameplay Ability System, enabling client-side prediction, replication, and flexible modular perk effects.

### Negative
- **Perk Authoring Overhead**: 14 disciplines $\times$ 5 tiers requires authoring structured gameplay effects and tags for each specialization branch.
- **UI Complexity**: Requires dedicated laboratory notebook / skill tree visualization widgets in UMG to display branch prerequisites and unbanked XP meters.

## Alternatives Considered
- **Generic Global Character Level**: Rejected. Chemistry is fundamentally domain-specialized; a world-class radiochemist is not automatically an expert in bio-macromolecular crystallization.
- **Pure Skill-by-Doing (Skyrim Style)**: Rejected. Rewarding simple repetitive actions incentivizes macro botting (e.g. pouring water between beakers 10,000 times). Rewarding Reaction Quality ($Q$) ensures players only advance by conducting rigorous, chemically sound procedures.
