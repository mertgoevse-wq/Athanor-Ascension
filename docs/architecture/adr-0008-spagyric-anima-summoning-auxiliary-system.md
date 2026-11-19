# ADR-0008: Spagyric Anima Summoning, Five Alchemical Primes & Auxiliary Construct Architecture

## Status
Accepted

## Date
2026-11-19

## Last Verified
2026-11-19

## Decision Makers
- Systems Designer (Spagyric Crafting & Progression)
- Lead Programmer (C++ Subsystems & Simulation Integration)
- Technical Director (Gameplay Ability System & AI Construct Archetypes)

## Summary
Solves the integration of alchemical companion summoning, auxiliary construct armies, and tactical laboratory assistance into *Athanor Ascension: Labcraft* without violating physical thermodynamics. Decides to implement `USpagyricSummoningSubsystem`, the Five Philosophical Primes (Vulkanischer Azurschwefel, Rotes Quecksilber, Astrales Vitriolsalz der Weisen, Ätherischer Azoth, and Terra Damnata), eight specialized construct archetypes (`EAnimaConstructClass`), sealed Anima Matrix Flask synthesis vessels (`AAnimaMatrixFlaskActor`), and active construct entities (`AAnimaConstructCharacter`). Enforces deterministic Anima Resonance ($R_A$) consumption, maximum simultaneous army capacity ($N_{active} \le 6$ at Level 99), and Gameplay Ability System (GAS) ability/perk interfaces.

## Engine Compatibility

| Field | Value |
|-------|-------|
| **Engine** | Unreal Engine 5.4.4 (target) / 5.8 (reference) |
| **Domain** | Gameplay / Spagyric Summoning / AI Companions / GAS |
| **Layer** | Core |
| **Knowledge Risk** | LOW |
| **References Consulted** | `design/gdd/spagyric-summoning-auxiliary-systems.md`, `docs/architecture/adr-0007-skill-progression-gas-mastery.md`, `Source/LabcraftReactionEngine/Public/Kinetics/ReactionEngineSubsystem.h` |
| **Post-Cutoff APIs Used** | None (pure C++ data structures, `UAbilitySystemComponent`, `UAttributeSet`, `FGameplayTag`, `AAIController`) |
| **Verification Required** | Deterministic $R_A$ drainage calculation within $\pm 10^{-4}\,\text{s}^{-1}$, construct army capacity clamping $N_{active} \in [1, 6]$, and matrix synthesis stoichiometry validation |

## ADR Dependencies

| Field | Value |
|-------|-------|
| **Depends On** | ADR-0001 (Pure C++ Numerical Kinetic Solver), ADR-0003 (Dual-Resource Inventory), ADR-0005 (Thermodynamics & Phase Equilibrium), ADR-0007 (Skill Progression & GAS Mastery) |
| **Enables** | Epic: `spagyric-summoning`, Sprint 004 |
| **Blocks** | Epic `spagyric-summoning` implementation stories |
| **Ordering Note** | Consumes distilled chemical precursors from `ReactionEngine` and interfaces with player GAS attributes from `SkillProgression` |

## Context

### Problem Statement
The player requires field companions and laboratory automata that can carry heavy glassware, suppress thermal runaway reactions, scavenge volatile reagents, scout hostile terrain, and engage in defensive combat. Rather than conventional fantasy mana summoning, this system must stem from rigorous spagyric distillation: extracting the subtle energetic matrices (Anima) of five foundational primes and infusing them into sealed glass/metallic matrix flasks.

### Architectural Decisions
1. **The Five Alchemical Primes**:
   - `Vulkanischer Azurschwefel` (Azurschwefel): High kinetic energy, $2200\,\text{K}$ blue-flame combustion, offensive thermal projection.
   - `Rotes Quecksilber`: Fluid neuro-catalysis, optical perception, reaction rate acceleration.
   - `Astrales Vitriolsalz der Weisen`: Structural cohesion, crystalline physical defense, acid spalling resistance.
   - `Ätherischer Azoth` (Prima Materia): Phase-shifting, levitation, universal solvent properties.
   - `Terra Damnata` (Nigredo-Residuum): Heavy gravitational slag, kinetic armor, toxic vapor absorption.
2. **8 Specialized Construct Archetypes**:
   - `VitreousGlasswareCarrier`: Automated transfer of fragile borosilicate apparatus (0% drop risk).
   - `CryoNixieCondenser`: Endothermic vapor quenching, cryogenic chilling, flash-freezing spills.
   - `PyrosolSalamander`: Blue-flame pyrolysis heating, crucible ignition, thermal defense.
   - `GalvanicClockworkGolem`: Heavy physical payload transport (up to $120\,\text{kg}$), kinetic barrier.
   - `AlkahestEtchSwarm`: Substrate etching, obstacle dissolution, localized corrosion debuff.
   - `AstralSpectralSkryer`: Remote optical reconnaissance, thermal spectrum scouting, reagent detection.
   - `FulminatingChimera`: High-energy shockwave, volatile perimeter defense, sonic dispersal.
   - `QuintessenceTitan`: Grandmaster tier construct combining all 5 primes into a walking alchemical siege fortress.
3. **Anima Upkeep ($R_A$) & Army Capacity**:
   - Upkeep drainage: $\frac{d R_A}{dt} = - \sum_{i=1}^{N} \mu_i \cdot \left(1.0 - \frac{L_{Spagyrik}}{200.0}\right)$.
   - Army scaling: $N_{active} = 1 + \left\lfloor \frac{L_{Spagyrik}}{20} \right\rfloor + B_{Perk}$, clamped to $[1, 6]$.
4. **Decoupled Architecture**:
   - `USpagyricSummoningSubsystem` manages active construct instances, $R_A$ drainage ticks, and command routing.
   - `AAnimaMatrixFlaskActor` represents the physical vessel in inventory or world.
   - `AAnimaConstructCharacter` represents the spawned AI-controlled entity.

## Consequences

### Positive
- Direct systemic continuity between laboratory distillation and open-world companion utility.
- Strict mechanical balance governed by reagent purity and $R_A$ dissipation.
- High player agency through tactical construct combinations (e.g., Salamander + Cryo-Nixie for fractional distillation temperature control).

### Negative
- Additional AI pathfinding and navigation mesh overhead for active construct companions in complex open-world terrain.
