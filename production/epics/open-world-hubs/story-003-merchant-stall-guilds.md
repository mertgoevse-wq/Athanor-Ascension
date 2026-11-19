# Story 005-3: Physical Merchant Stalls, Guild Dialogue & Psychometric Attitude Matrix

> **Epic**: [open-world-hubs](EPIC.md)  
> **Type**: Integration  
> **Status**: Complete  
> **Estimate**: 2.0 days  
> **Requirement**: `TR-character-005`, `TR-story-002` (from `design/gdd/character-customization.md` §3.2, `design/gdd/storyline-quests.md` §1.2)  
> **ADR Governing Implementation**: [ADR-0009](../../docs/architecture/adr-0009-open-world-hubs-world-partition-streaming.md) (Accepted), [ADR-0007](../../docs/architecture/adr-0007-skill-progression-gas-mastery.md) (Accepted), [ADR-0006](../../docs/architecture/adr-0006-three-track-safety-accidents.md) (Accepted)  
> **ADR Decision Summary**: Physical merchant stalls (`AMerchantStallActor`) are transient spatial interactables in streaming cells that query `UOpenWorldMerchantSubsystem` for 8-axis psychometric attitude evaluation, faction dialogue, dynamic barter margins, and safety hazard purchase refusals.  
> **ADR Version**: 2026-11-19  
> **Manifest Version**: 2026-11-19  
> **Control Manifest Rules**: Feature Layer Rules  
> **Engine**: Unreal Engine 5.4.4  
> **Risk**: LOW  
> **Engine Notes**: Non-ticking actor (`PrimaryActorTick.bCanEverTick = false`). Integrates with `UOpenWorldMerchantSubsystem` and character psychometric radar data structures.  

---

## Context

The three metropolitan content hubs of Athanor host distinct merchant guilds:
- **Academic Guild (Royal Sanctuary)**: Supplies analytical glassware and pure reference reagents; rewards high Safety Discipline and Theoretical Rigor.
- **Glassblowers & Stevedores (Artisan Harbor)**: Sells heavy borosilicate tubing, industrial crucibles, and bulk raw minerals; values Pragmatism and Construction Skill.
- **Shadow Alchemists (Undercroft Slums)**: Clandestine barterers trading in unrefined primes, forbidden reagents, and volatile precursors; receptive only to high Chaos Affinity and Shadow Spagyric traits.

Physical stall actors placed in streaming cells must evaluate the player's 8-axis psychometric profile dynamically to alter dialogue tone, adjust trade margins, and enforce municipal safety bans.

---

## Acceptance Criteria

1. **Transient Physical Stall Actor**: `AMerchantStallActor` is implemented as an `AActor` with static mesh components (stall structure, awning), NPC visual mesh representation, interaction trigger volume, and faction identifier (`MerchantFaction`).
2. **Subsystem Authority Decoupling**: `AMerchantStallActor` holds zero local trade inventories, price sheets, or currency. All market data is queried from `UOpenWorldMerchantSubsystem`.
3. **8-Axis Psychometric Attitude Evaluation**: Interacting with the stall passes the player's `FPsychometricRadarData` to `UOpenWorldMerchantSubsystem::EvaluateMerchantInteraction`:
   - Returns dialogue text, attitude state (`Friendly`, `Neutral`, `Distrustful`, `Hostile`), and barter price modifier ($M_{\text{price}} \in [0.70, 1.50]$).
   - High Safety Discipline ($S \ge 75$) yields a $15\%$ discount in the Royal Sanctuary.
   - High Chaos Affinity ($C \ge 75$) unlocks rare black market listings in the Undercroft Slums while causing academic merchants to double prices or refuse service.
4. **Safety Hazard Refusal**: If the player carries uncontained active chemical hazards, unsealed toxic spills, or thermal runaway reactions (per ADR-0006), municipal merchants refuse interaction with custom warning dialogue until hazards are mitigated.
5. **Atomic Purchasing Transaction**: Executing a trade runs `PurchaseMarketListing(ListingID, PlayerGold, OutRemainingGold, OutPurchasedItemID)` on `UOpenWorldMerchantSubsystem`, ensuring gold deductions and item allocations occur atomically.
6. **Streaming Invariance**: Despawning the stall actor upon cell unload causes zero transaction desynchronization or catalog corruption.

---

## QA Test Cases

### Test 1: `FOpenWorldMerchantAttitudeTest` (Automated Unit Test)
- **Given**: A player profile with High Safety Discipline ($S = 85.0$) and Low Chaos ($C = 15.0$).
- **When**: Evaluating dialogue with Royal Sanctuary Academic merchant (`Faction_Academic`).
- **Then**: Returns `Friendly` attitude, price discount factor $0.85$, and unlocks standard analytical reagent catalogs.

### Test 2: `FOpenWorldMerchantBlackMarketAttitudeTest` (Automated Unit Test)
- **Given**: A player profile with High Chaos ($C = 90.0$) and High Shadow Spagyric.
- **When**: Evaluating dialogue with Undercroft Slums black market merchant (`Faction_Undercroft`).
- **Then**: Returns `Friendly` attitude, unlocks black market prime listings, whereas Royal Academy evaluation with the same radar returns `Hostile` with a $1.50$ penalty factor.

### Test 3: `FOpenWorldMerchantPurchaseTransactionTest` (Automated Integration Test)
- **Given**: Player with $1000$ gold interacting with a stall listing for `Item_BorosilicateCondenser` priced at $400$ gold.
- **When**: Calling `PurchaseMarketListing`.
- **Then**: Transaction succeeds, returns `OutRemainingGold = 600`, outputs valid item ID, and attempting to purchase with insufficient gold returns false without deducting currency.

---

## Test Evidence

- Automated unit and integration tests passing in headless `-nullrhi` mode (`Source/Labcraft/Private/Tests/OpenWorldMerchantTests.cpp`).
- Retained screenshot of merchant dialogue and trade wheel in `production/qa/evidence/story-005-3-merchant-stall.png` (once level scaffolding exists).

---

## Dependencies

- Depends on: ADR-0009 (Proposed), Story 005-1, `UOpenWorldMerchantSubsystem`, `FPsychometricRadarData`
- Blocks: Story 005-4

---

## Implementation Files

- `Source/Labcraft/Public/Character/MerchantStallActor.h` & `.cpp` (Physical interactable stall actor)
- `Source/Labcraft/Private/Tests/OpenWorldMerchantTests.cpp` (Automation test suite verifying attitude matrices and trade transactions)
