# Epic: Open World Hubs, Municipal Banks & Barter Guilds

> **Epic ID**: `open-world-hubs`  
> **Status**: In Progress  
> **Sprint Allocation**: Sprint 005  
> **Layer**: Feature  
> **Architecture Module**: `Labcraft`  
> **Dependencies**: `inventory-system`, `spagyric-summoning`, `skill-progression`  

---

## 1. Executive Summary

This epic transitions *Athanor Ascension: Labcraft* from isolated laboratory workstations into a living, seamless open world inspired by classic open-world RPG architectures (*World of Warcraft*, *RuneScape*, and *GTA*).

Players navigate the metropolitan alchemical city of **Athanor**, where three major metropolitan content hubs are nested within the canonical 6-region world hierarchy (`design/gdd/open-world.md` §1.1):
1. **The Royal Sanctuary & University** (Nested Hub within `University_District`): Grand academic domes, pristine analytical equipment, strict Safety Discipline enforcement.
2. **The Artisan Harbor & Guildworks** (Nested Hub within `Industrial_Park`): Salt-crusted docks, heavy glassblowing furnaces, high physical cargo throughput, municipal barter stalls.
3. **The Undercroft Slums & Alchemical Black Market** (Nested Hub within `Underground_Network`): Acid-corroded catacombs, clandestine dealings, unlicensed prime synthesis, contraband trading.

---

## 2. Governing ADRs

| ADR | Title | Layer | Status | Impact on Epic |
|---|---|---|---|---|
| [ADR-0009](../../docs/architecture/adr-0009-open-world-hubs-world-partition-streaming.md) | Open World Hubs, World Partition Spatial Streaming & District Macro-Loop Architecture | Feature | **Accepted** | Primary architecture governing district streaming, readiness gates, interior sublevels, and transient actor authority decoupling |
| [ADR-0003](../../docs/architecture/adr-0003-dual-resource-inventory-molar-accounting.md) | Dual-Resource Inventory & Molar Accounting | Core | Accepted | Dictates bank slot storage, stacking rules, and sealed glassware isolation |
| [ADR-0006](../../docs/architecture/adr-0006-three-track-safety-accidents.md) | Three-Track Safety & Accidents Simulation | Feature | Accepted | Enforces municipal merchant safety refusals when carrying volatile/toxic hazard payloads |
| [ADR-0007](../../docs/architecture/adr-0007-skill-progression-gas-mastery.md) | Skill Progression & GAS Mastery | Feature | Accepted | Governs barter discount attributes, psychometric attitude modifiers, and quest gating |

---

## 3. GDD Requirements Mapping

| Requirement ID | Description | Source GDD | Story | Governing ADR |
|---|---|---|---|---|
| `TR-open-001` | Seamless District Transitions | `design/gdd/open-world.md` | Story 005-1 | ADR-0009 |
| `TR-open-002` | Facility Persistence Across Cell Unloads | `design/gdd/open-world.md` | Story 005-2 | ADR-0009, ADR-0003 |
| `TR-open-004` | World Partition Spatial Cells & Level Streaming | `design/gdd/open-world.md` | Story 005-1 | ADR-0009 |
| `TR-open-007` | Predictive Streaming Distance Formula ($D_{\text{stream}}$) | `design/gdd/open-world.md` | Story 005-1 | ADR-0009 |
| `TR-inventory-004` | Secure Bank Storage & Glassware Isolation | `design/gdd/inventory-system.md` | Story 005-2 | ADR-0009, ADR-0003 |
| `TR-character-005` | Psychometric Radar Merchant Attitude Modulation | `design/gdd/character-customization.md` | Story 005-3 | ADR-0009, ADR-0007 |
| `TR-story-002` | Triad Mentor/Rival/Regulator Merchant Dialogue | `design/gdd/storyline-quests.md` | Story 005-3 | ADR-0009, ADR-0007 |
| `TR-story-004` | Canonical Quest Record Integrity | `design/gdd/storyline-quests.md` | Story 005-4 | ADR-0009 |
| `TR-story-005` | Deterministic Quest State Flow | `design/gdd/storyline-quests.md` | Story 005-4 | ADR-0009 |
| `TR-story-006` | Availability, Activation & 5-Quest Active Limit | `design/gdd/storyline-quests.md` | Story 005-4 | ADR-0009 |

---

## 4. Stories

| ID | Title | Layer | Type | Estimate | Status | Governing ADR |
|---|---|---|---|---|---|---|
| **005-1** | [World Partition Districts & Environmental Atmosphere](story-001-world-partition-districts.md) | Feature | Integration | 2.0 days | **Complete** | ADR-0009 (Accepted) |
| **005-2** | [Municipal Bank Vault Physical Terminals](story-002-bank-vault-terminals.md) | Feature | Integration | 2.0 days | **Complete** | ADR-0009 (Accepted) |
| **005-3** | [Interactive Merchant Stalls & Psychometric Dialogue](story-003-merchant-stall-guilds.md) | Feature | Integration | 2.0 days | **Complete** | ADR-0009 (Accepted) |
| **005-4** | [Dynamic Quest Boards & Reagent Bounty System](story-004-dynamic-bounty-boards.md) | Feature | Logic | 2.0 days | **Complete** | ADR-0009 (Accepted) |

---

## 5. Architectural Hierarchy & Authority Separation

1. **Spatial Container Mapping**:
   - `University_District` $\supset$ `Hub.RoyalSanctuary` (DataLayer: `DL_Sanctuary`)
   - `Industrial_Park` $\supset$ `Hub.ArtisanHarbor` (DataLayer: `DL_Harbor`)
   - `Underground_Network` $\supset$ `Hub.UndercroftSlums` (DataLayer: `DL_Undercroft`)

2. **Authority Decoupling**:
   - In-world physical actors (`ABankVaultTerminal`, `AMerchantStallActor`, `ABountyBoardActor`) live strictly in streaming cells and own only spatial presentation (mesh, collision volume, audio, interaction prompt).
   - Durable authority resides permanently in `UGameInstanceSubsystem` instances (`UOpenWorldBankingSubsystem`, `UOpenWorldMerchantSubsystem`, `ULabcraftQuestSubsystem`).
   - On streaming cell despawn or level unload, zero persistent state is lost.

3. **Composite Destination Readiness Gate**:
   - Teleportation, fast-travel, and district threshold transitions require all 5 conditions: WP cells activated, dynamic sublevel visible, Chaos physics collision active, NavMesh projection valid, and subsystem proxies rebound.

---

## 6. Definition of Done (DoD)

- [x] All 4 stories complete their acceptance criteria and automated test suites.
- [x] Governing ADR-0009 accepted by user.
- [ ] Automated unit and integration tests passing in headless mode (`-nullrhi`).
- [ ] Retained visual screenshots in `production/qa/evidence/` once level scaffolding is available.
- [x] Zero regression across existing Reaction Engine, Safety, and Inventory subsystems.
