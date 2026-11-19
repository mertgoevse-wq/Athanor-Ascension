# Epic: Spagyric Summoning & Auxiliary Systems

> **Layer**: Core
> **GDD**: design/gdd/spagyric-summoning-auxiliary-systems.md
> **Architecture Module**: Labcraft
> **Status**: Ready
> **Stories**: 4 stories (0/4 Complete)

## Overview

The Spagyric Summoning epic delivers alchemical companion crafting, auxiliary construct summoning, and field laboratory assistance. Rooted in authentic spagyric distillation and hermetic natural philosophy, players synthesize sealed Anima Matrix Flasks using the Five Alchemical Primes (Vulkanischer Azurschwefel, Rotes Quecksilber, Astrales Vitriolsalz der Weisen, Ätherischer Azoth, and Terra Damnata) to summon 8 specialized construct archetypes. It models thermodynamic Anima Resonance ($R_A$) dissipation, command wheel tactical coordination, and level-gated army capacity scaling ($N_{active} \le 6$ at Level 99).

## Governing ADRs

| ADR | Decision Summary | Engine Risk |
|-----|------------------|-------------|
| ADR-0008 | Spagyric Anima Summoning, Five Alchemical Primes & Auxiliary Construct Architecture | LOW |

## Scope

- Five Alchemical Primes stoichiometry, purity, and matrix flask synthesis protocols.
- Eight Anima Construct archetypes (`VitreousCarrier`, `CryoNixie`, `PyrosolSalamander`, `ClockworkGolem`, `AlkahestSwarm`, `SpectralSkryer`, `FulminatingChimera`, `QuintessenceTitan`).
- Anima Resonance ($R_A$) continuous dissipation physics, maintenance titration, and exhaustion dissolution.
- Auxiliary army size scaling ($N_{active} = 1 + \lfloor L_{Spagyrik}/20 \rfloor + B_{Perk}$) capped at 6 entities.
- Radial tactical command wheel (Attack, Defend, Assist Chemistry, Transport, Dissolve).
- Gameplay Ability System (`GAS`) ability and attribute integration for summoning perks.

## Stories

| # | Story | Type | Status | ADR |
|---|-------|------|--------|-----|
| 001 | [Five Primes & Anima Matrix Flask Synthesis](story-001-five-primes-matrix-synthesis.md) | Logic | Ready | ADR-0008 |
| 002 | [Eight Construct Archetypes & Spatial Summoning](story-002-eight-construct-archetypes-spawning.md) | Integration | Ready | ADR-0008 |
| 003 | [Anima Resonance ($R_A$) Dissipation & Upkeep Physics](story-003-anima-resonance-drainage-upkeep.md) | Logic | Ready | ADR-0008 |
| 004 | [Auxiliary Army Scaling & Tactical Command Wheel](story-004-auxiliary-army-command-wheel-gas.md) | Integration | Ready | ADR-0008 |

## Definition of Done

- All 4 stories implemented, reviewed, and closed with `/story-done`
- Complete acceptance criteria of `design/gdd/spagyric-summoning-auxiliary-systems.md` verified
- Automated unit and integration tests passing in `Source/Labcraft/Private/Tests/`
- Zero regressions against Reaction Engine, Skill Progression, or Glassware Physics
