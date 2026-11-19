# Story 004: Auxiliary Army Scaling & Tactical Command Wheel

> **Epic**: Spagyric Summoning & Auxiliary Systems
> **Status**: Complete
> **Layer**: Core
> **Type**: Integration
> **Estimate**: 2.0 days
> **Manifest Version**: 2026-11-19
> **Last Updated**: 2026-11-19

## Context

**GDD**: `design/gdd/spagyric-summoning-auxiliary-systems.md`
**Requirement**: §4.1 (Maximale Konstrukt-Armeegröße), §5 (Taktisches Befehlsrad)

**ADR Governing Implementation**: ADR-0008: Spagyric Anima Summoning, Five Alchemical Primes & Auxiliary Construct Architecture
**ADR Decision Summary**: Implement army capacity calculation ($N_{active} \in [1, 6]$), tactical command wheel orders (`Follow`, `Aggressive`, `Defensive`, `AssistChemistry`, `Dissolve`), and Gameplay Ability System (GAS) ability linkages.
**ADR Version**: 2026-11-19

**Engine**: Unreal 5.4 | **Risk**: LOW
**Engine Notes**: Implemented in `USpagyricSummoningSubsystem`, interfacing with `UAbilitySystemComponent` via Gameplay Tags (`Ability.Spagyric.Summon.*`).

**Control Manifest Rules (this layer)**:
- Required: Strict clamping $N_{active} \le 6$; command wheel dispatches orders to all or targeted constructs simultaneously.
- Forbidden: Exceeding maximum army capacity under any condition.
- Guardrail: Command propagation latency < 1 frame.

---

## Acceptance Criteria

*From GDD `design/gdd/spagyric-summoning-auxiliary-systems.md` §4.1, §5:*

- [ ] **AC-1 (Army Capacity Gating)**: Calculates allowed active constructs: $N_{active} = 1 + \left\lfloor \frac{L_{Spagyrik}}{20} \right\rfloor + B_{Perk}$, clamped to maximum 6 entities. Summoning past the limit is refused with notification.
- [ ] **AC-2 (Command Wheel Dispatch)**: Transmits 5 distinct orders (`FollowAndGuard`, `OffensivePerimeter`, `AssistChemicalReaction`, `TransportApparatus`, `DissolveAndCondense`) to active constructs.
- [ ] **AC-3 (Assist Chemistry Mode)**: When set to `AssistChemistry`, Cryo-Nixies automatically quench overheating flasks, and Pyrosol Salamanders maintain target mantle temperatures ($\pm 2\,\text{K}$).
- [ ] **AC-4 (GAS Integration & Grandmaster Perks)**: Possessing the Grandmaster Perk tag `Perk.Spagyric.QuintessenceMastery` grants +1 army capacity and unlocks the Quintessence Titan summon.

---

## Test Evidence

Automated integration tests located in `Source/Labcraft/Private/Tests/SpagyricArmyCommandTest.cpp`.
