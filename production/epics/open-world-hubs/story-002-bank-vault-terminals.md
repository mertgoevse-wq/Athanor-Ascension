# Story 005-2: Municipal Bank Vault Physical Terminals & Subsystem Authority

> **Epic**: [open-world-hubs](EPIC.md)  
> **Type**: Integration  
> **Status**: Complete  
> **Estimate**: 2.0 days  
> **Requirement**: `TR-open-002`, `TR-inventory-004` (from `design/gdd/open-world.md` §1.2, `design/gdd/inventory-system.md` §3.4)  
> **ADR Governing Implementation**: [ADR-0009](../../docs/architecture/adr-0009-open-world-hubs-world-partition-streaming.md) (Accepted), [ADR-0003](../../docs/architecture/adr-0003-dual-resource-inventory-molar-accounting.md) (Accepted)  
> **ADR Decision Summary**: Physical in-world vault terminals (`ABankVaultTerminal`) are transient spatial interactables in streaming cells that delegate all item storage, stacking, purity tracking, and sealed glassware isolation to `UOpenWorldBankingSubsystem`.  
> **ADR Version**: 2026-11-19  
> **Manifest Version**: 2026-11-19  
> **Control Manifest Rules**: Feature Layer Rules, Core Layer Rules  
> **Engine**: Unreal Engine 5.4.4  
> **Risk**: LOW  
> **Engine Notes**: Non-ticking actor (`PrimaryActorTick.bCanEverTick = false`). Interfaces cleanly with `UOpenWorldBankingSubsystem` via `GetGameInstance()->GetSubsystem<UOpenWorldBankingSubsystem>()`.  

---

## Context

Municipal banks in the Academic City of Athanor provide safe, centralized item and reagent storage. In open-world streaming environments, players interact with physical vault terminals in streaming bank interiors. If the player leaves the bank and the streaming cell unloads, the in-world terminal actor is destroyed by the engine. The banking architecture must strictly guarantee that all deposited glassware, volatile precursors, and alchemical primes are securely retained in `UOpenWorldBankingSubsystem` across actor lifecycles, level streaming, and game saves.

---

## Acceptance Criteria

1. **Transient Physical Actor Implementation**: `ABankVaultTerminal` is implemented as an `AActor` with a static mesh component, collision interaction trigger volume, visual prompt badge, and terminal interaction audio.
2. **Zero Persistent State on Actor**: `ABankVaultTerminal` holds zero local inventory slots, stack counts, or item GUIDs.
3. **Subsystem Transaction Delegation**: Interacting with `ABankVaultTerminal` executes transactions directly against `UOpenWorldBankingSubsystem`:
   - `DepositItem(ItemId, Quantity, Purity, bIsSealedGlassware, OutGuid)`
   - `WithdrawItem(Guid, Quantity, OutSlot)`
   - `GetAllVaultSlots()`
   - `GetOccupiedSlotCount()` / `GetMaxVaultCapacity()`
4. **Sealed Glassware Isolation**: Vault storage strictly isolates sealed glassware items (`bIsSealedGlassware = true`) so that fragile borosilicate apparatus and volatile reagents do not leak or cross-contaminate.
5. **Streaming Cell Despawn Invariance**: Despawning the `ABankVaultTerminal` actor when its streaming cell unloads results in zero item loss. Spawning a new terminal actor proxy upon cell reload immediately reflects the intact subsystem vault slots.
6. **Capacity Enforcement**: Terminal interaction disables deposit options when `GetOccupiedSlotCount() >= GetMaxVaultCapacity()`.

---

## QA Test Cases

### Test 1: `FOpenWorldBankingDepositWithdrawTest` (Automated Unit Test)
- **Given**: An initialized `UOpenWorldBankingSubsystem` with empty vault.
- **When**: Depositing 10 units of `Reagent_Vitriol` at $98.5\%$ purity and sealed glassware flag true.
- **Then**: Subsystem allocates a slot, returns a valid `FGuid`, and `GetOccupiedSlotCount()` reports 1. Withdrawing 5 units leaves 5 units remaining in the slot with original purity preserved.

### Test 2: `FOpenWorldBankingCellUnloadPersistenceTest` (Automated Integration Test)
- **Given**: A spawned `ABankVaultTerminal` actor in an active streaming cell with 3 deposited items in `UOpenWorldBankingSubsystem`.
- **When**: Simulating cell unload by destroying `ABankVaultTerminal`, followed by simulating cell load by spawning a new `ABankVaultTerminal` instance.
- **Then**: The new terminal queries `UOpenWorldBankingSubsystem` and retrieves all 3 items with identical GUIDs, quantities, and purity values.

### Test 3: `FOpenWorldBankingCapacityLimitTest` (Automated Unit Test)
- **Given**: A vault filled to maximum capacity ($N = \text{MaxVaultCapacity}$).
- **When**: Attempting to deposit an additional distinct reagent.
- **Then**: `DepositItem` returns false, slot count remains capped, and no slot data is overwritten.

---

## Test Evidence

- Automated integration tests passing in headless `-nullrhi` mode (`Source/Labcraft/Private/Tests/OpenWorldBankingTests.cpp`).
- Retained screenshot of bank terminal interaction UI in `production/qa/evidence/story-005-2-bank-terminal.png` (once level scaffolding exists).

---

## Dependencies

- Depends on: ADR-0009 (Proposed), Story 005-1, `UOpenWorldBankingSubsystem`
- Blocks: None

---

## Implementation Files

- `Source/Labcraft/Public/Character/BankVaultTerminal.h` & `.cpp` (Physical interactable terminal actor)
- `Source/Labcraft/Private/Tests/OpenWorldBankingTests.cpp` (Automation test suite verifying persistence and capacity)
