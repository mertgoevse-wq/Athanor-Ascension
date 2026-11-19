# Story 001: Arrhenius Chemical Substrate Digestion & Neutralization

> **Epic**: World Chemistry & Environmental Reactions
> **Type**: Logic
> **Status**: Complete
> **Estimate**: 1.5 days
> **ADR**: ADR-0006

## Context

Spilled corrosive reagents (nitric, hydrochloric, hydrofluoric acids) must interact directly with environmental substrates (floors, countertops, containment walls) rather than disappearing upon collision. Substrate thinning follows Arrhenius kinetics, triggering visual degradation regimes and eventual structural perforation.

## Acceptance Criteria

1. `AChemicalSubstrateActor` tracks `InitialThickness_mm` and `CurrentThickness_mm` with zero negative thickness clamping.
2. `ApplySpill` registers chemical deposits and executes numerical corrosion steps via $\frac{dh}{dt} = -k_{corr} \cdot [Acid]^n \cdot \exp(-E_a/RT)$.
3. Transitions through 5 distinct degradation regimes: `Pristine`, `PassiveEtching`, `ActiveDissolution`, `StructuralSpalling`, and `CompletePerforation`.
4. Stoichiometric neutralization washes (`NeutralizeSpill`) calculate molar equivalence ($n_{base} \ge n_{acid}$), immediately neutralizing acid and halting further digestion.
5. Fires `OnSubstrateRegimeChanged` and `OnSubstratePerforated` delegates upon state transitions.

## Test Evidence

Automated unit test suite in `Source/Labcraft/Private/Tests/ChemicalSubstrateCorrosionTest.cpp`:
- `FChemicalSubstrateBaselineCorrosionTest`
- `FChemicalSubstrateNeutralizationTest`
- `FChemicalSubstratePerforationTest`
