# Epic: World Chemistry & Environmental Reactions

> **Layer**: Core / Environment
> **GDD**: design/gdd/world-chemistry.md
> **Architecture Module**: Labcraft
> **Status**: In Progress
> **Stories**: 2 stories (2/2 Implemented)

## Overview

The World Chemistry epic simulates macro-scale environmental reactions resulting from chemical spills, reactive aerosol dispersion, and atmospheric transport. It models continuous substrate degradation across multi-material surfaces (concrete, epoxy, stainless steel, glass) via Arrhenius kinetics ($\frac{dh}{dt} = -k_{corr} \cdot [Acid]^n \cdot \exp(-E_a/RT)$) and volumetric 3D Gaussian puff dispersion of toxic vapors ($NO_2, Cl_2, NH_3$) modulated by HVAC ventilation and indoor drafts.

## Governing ADRs

| ADR | Decision Summary | Engine Risk |
|-----|------------------|-------------|
| ADR-0005 | Thermodynamics & Phase Equilibrium | LOW |
| ADR-0006 | Three-Track Safety & Facility Accidents | LOW |

## Scope

- Interactive environmental substrate actor (`AChemicalSubstrateActor`) supporting chemical deposit pooling, Arrhenius acid dissolution, and neutralization base washes.
- 5-stage visual and structural degradation regimes: `Pristine`, `PassiveEtching`, `ActiveDissolution`, `StructuralSpalling`, and `CompletePerforation`.
- World subsystem atmospheric toxic plume manager (`UEnvironmentalPlumeManager`) implementing analytical 3D Gaussian puff transport:
  $$C(x, y, z, t) = \frac{Q}{(2\pi)^{3/2} \sigma^3} \exp\left(-\frac{r^2}{2\sigma^2}\right)$$
- HVAC air exchange simulation with exponential dilution ($\exp(-\lambda_{hvac} t)$) and OSHA PEL toxic threshold notifications.

## Stories

| # | Story | Type | Status | ADR |
|---|-------|------|--------|-----|
| 001 | [Arrhenius Chemical Substrate Digestion & Neutralization](story-001-arrhenius-substrate-corrosion.md) | Logic | Complete | ADR-0006 |
| 002 | [Volumetric 3D Gaussian Puff Atmospheric Plume Dispersion](story-002-gaussian-puff-atmospheric-plumes.md) | Integration | Complete | ADR-0006 |

## Definition of Done

- Every story implemented, reviewed, and tested with automated unit and integration tests.
- All acceptance criteria verified with 100% pass rate in `Source/Labcraft/Private/Tests/`.
- Zero technical debt (0 TODO/FIXME).
