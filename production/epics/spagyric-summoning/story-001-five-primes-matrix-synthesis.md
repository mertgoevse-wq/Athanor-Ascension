# Story 001: Five Primes & Anima Matrix Flask Synthesis

> **Epic**: Spagyric Summoning & Auxiliary Systems
> **Status**: Complete
> **Layer**: Core
> **Type**: Logic
> **Estimate**: 2.0 days
> **Manifest Version**: 2026-11-19
> **Last Updated**: 2026-11-19

## Context

**GDD**: `design/gdd/spagyric-summoning-auxiliary-systems.md`
**Requirement**: §1 (Hermetische Kosmologie: Die 5 Spagyrischen Urprinzipien), §2 (Synthese & Reagenzien-Matrix)

**ADR Governing Implementation**: ADR-0008: Spagyric Anima Summoning, Five Alchemical Primes & Auxiliary Construct Architecture
**ADR Decision Summary**: Define the five alchemical primes, sealed matrix flask item structure, synthesis stoichiometry validation, and Anima Resonance calculation based on reagent purity.
**ADR Version**: 2026-11-19

**Engine**: Unreal 5.4 | **Risk**: LOW
**Engine Notes**: ISO C++20 data structures in `Source/Labcraft/Public/Spagyric/`; seamless integration with `UInventoryComponent` and `FReagentContainer`.

**Control Manifest Rules (this layer)**:
- Required: Strict stoichiometric validation; reagent purity directly modulates matrix stability; sealed glassware prevents evaporation.
- Forbidden: Never permit construct matrix creation without valid prime reagents; no negative resonance values.
- Guardrail: Matrix validation computation budget < 0.05 ms.

---

## Acceptance Criteria

*From GDD `design/gdd/spagyric-summoning-auxiliary-systems.md` §1, §2:*

- [ ] **AC-1 (Five Primes Representation)**: Implements all 5 philosophical primes (`VulkanischerAzurschwefel`, `RotesQuecksilber`, `AstralesVitriolsalz`, `AetherischerAzoth`, `TerraDamnata`) with enthalpy, volatility, and matrix affinity constants.
- [ ] **AC-2 (Matrix Stoichiometry Solver)**: Accurately validates required prime ratios for all 8 construct matrices. Imbalanced stoichiometry rejects synthesis with specific deficit flags.
- [ ] **AC-3 (Resonance Capacity Formulation)**: Matrix flask Anima capacity scales quadratically with reagent purity: $R_{max} = B_{class} \cdot \left(\frac{P_{avg}}{100}\right)^2 \cdot (1.0 + 0.01 \cdot L_{Spagyrik})$.
- [ ] **AC-4 (Matrix Flask Serialization)**: Sealed `FAnimaMatrixFlask` records (Prime concentrations, purity, current resonance, construct class) serialize deterministically without data loss.

---

## Test Evidence

Automated unit tests located in `Source/Labcraft/Private/Tests/SpagyricMatrixSynthesisTest.cpp`.
