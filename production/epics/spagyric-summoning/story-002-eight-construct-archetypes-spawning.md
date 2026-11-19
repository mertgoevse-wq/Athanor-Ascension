# Story 002: Eight Construct Archetypes & Spatial Summoning

> **Epic**: Spagyric Summoning & Auxiliary Systems
> **Status**: Complete
> **Layer**: Core
> **Type**: Integration
> **Estimate**: 2.0 days
> **Manifest Version**: 2026-11-19
> **Last Updated**: 2026-11-19

## Context

**GDD**: `design/gdd/spagyric-summoning-auxiliary-systems.md`
**Requirement**: §3 (Die 8 Konstrukt-Klassen & Spezialisierungen)

**ADR Governing Implementation**: ADR-0008: Spagyric Anima Summoning, Five Alchemical Primes & Auxiliary Construct Architecture
**ADR Decision Summary**: Implement the base `AAnimaConstructCharacter` hierarchy, 8 specialized archetype configurations, spatial flask shattering/uncorking summon protocol, and visual elemental material instances.
**ADR Version**: 2026-11-19

**Engine**: Unreal 5.4 | **Risk**: LOW
**Engine Notes**: Derived from `ACharacter` with custom movement components and dynamic material instances for elemental glows (azure flame, red mercury shimmer, astral vitriol crystal).

**Control Manifest Rules (this layer)**:
- Required: Spawning validates local navmesh collision; unsummoning restores flask or dissipates cleanly; unique gameplay roles for all 8 archetypes.
- Forbidden: Spawning inside solid geometry; ghost references in subsystem tracking.
- Guardrail: Spawn and activation tick < 0.2 ms.

---

## Acceptance Criteria

*From GDD `design/gdd/spagyric-summoning-auxiliary-systems.md` §3:*

- [ ] **AC-1 (8 Distinct Archetype Definitions)**: Implements all 8 construct archetypes (`VitreousGlasswareCarrier`, `CryoNixieCondenser`, `PyrosolSalamander`, `GalvanicClockworkGolem`, `AlkahestEtchSwarm`, `AstralSpectralSkryer`, `FulminatingChimera`, `QuintessenceTitan`) with distinct movement speeds, carrying capacities, and combat/assist stats.
- [ ] **AC-2 (Spatial Flask Activation)**: Uncorking or throwing an Anima Matrix Flask validates player line-of-sight and ground navigation mesh before materializing the entity.
- [ ] **AC-3 (Glassware Carrier Immunity)**: `VitreousGlasswareCarrier` provides 100% vibration stabilization and 0% drop risk when moving loaded glassware apparatus.
- [ ] **AC-4 (Cryo-Nixie Endothermic Thermal Sink)**: `CryoNixieCondenser` actively absorbs heat from adjacent reaction vessels, preventing thermal runaway explosions.

---

## Test Evidence

Automated integration tests located in `Source/Labcraft/Private/Tests/SpagyricConstructSpawningTest.cpp`.
