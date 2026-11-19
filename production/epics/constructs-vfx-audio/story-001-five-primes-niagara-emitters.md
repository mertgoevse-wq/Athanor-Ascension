# Story 007-1: Five Alchemical Primes Niagara GPU Particle Emitters

> **Epic**: [constructs-vfx-audio](EPIC.md)  
> **Type**: Visual/Feel  
> **Status**: Complete  
> **Estimate**: 2.5 days  
> **Requirement**: `TR-spagyric-007` (from `design/gdd/spagyric-summoning-auxiliary-systems.md` §3.1)  
> **ADR Governing Implementation**: [ADR-0011](../../docs/architecture/adr-0011-niagara-vfx-spectral-shaders-and-metasound-audio.md) (Accepted)  
> **ADR Decision Summary**: Niagara GPU particle emitters for the Five Alchemical Primes (Azurschwefel, Rotes Quecksilber, Astrales Vitriolsalz, Ätherischer Azoth, Terra Damnata). Clamped to $\le 50,000$ particles globally across all active summons (< 1.2 ms GPU frame time). Controlled via `UNiagaraConstructVFXComponent` and decoupled `FConstructVFXDescriptor`.  
> **ADR Version**: 2026-11-19  
> **Manifest Version**: 2026-11-19  
> **Control Manifest Rules**: Presentation Layer Rules  
> **Engine**: Unreal Engine 5.4.4  
> **Risk**: LOW  
> **Engine Notes**: GPU simulation stage with Vector Fields. Scalability settings wired to `sg.EffectsQuality`. Decoupled pure C++ parameter structs for headless testability.  

---

## Context

Each of the Five Alchemical Primes possess distinct visual properties that must be readable at a glance during laboratory synthesis and companion deployment. Azurschwefel generates $2200\,\text{K}$ blue-flame vortexes; Rotes Quecksilber produces fluid ferrofluidic droplets; Vitriolsalz creates hexagonal crystalline precipitation; Azoth exhibits quantum-phase auroras; and Terra Damnata manifests heavy gravitational slag plumes. This story implements the Niagara GPU systems and the C++ orchestration component managing spawn rates, particle budgets, and elemental blending.

---

## Acceptance Criteria

1. **Five Distinct Prime Emitters**: Each of the 5 Primes has a configured Niagara emitter system matching its optical specification (Azurschwefel blue vortex, Quecksilber ferrofluid, Vitriolsalz crystalline facets, Azoth aurora, Terra Damnata gravitational slag).
2. **Global Particle Clamping**: Total active particles across all summoned constructs are capped at **50,000 particles**; emission rates scale down gracefully when multiple constructs are active.
3. **GPU Frame Budget**: Particle simulation and rendering cost does not exceed **1.2 ms** on target 1080p hardware (measured via Unreal Insights / `stat Niagara`).
4. **Distance-Based LOD Culling**: Emitters beyond $25.0\,\text{m}$ reduce particle spawn rate by 50%; beyond $50.0\,\text{m}$ GPU particle simulation switches to low-frequency billboard impostors.
5. **Pure C++ Test Decoupling**: All emitter configuration variables (particle count, color vectors, curl noise scales, lifetime bounds) are exposed via `FConstructVFXDescriptor` and validated in headless automation tests.

---

## QA Test Cases

### Test 1: `FNiagaraVFXDescriptorValidationTest` (Automated Unit Test)
- **Given**: Default `FConstructVFXDescriptor` configured for all 5 primes.
- **When**: Validating particle limits, color clamps, and lifetime boundaries.
- **Then**: All descriptors pass validation; Azurschwefel particle max is 12,000, Quecksilber is 8,000, Vitriolsalz is 6,000, Azoth is 10,000, and Terra Damnata is 8,000. Total budget equals 44,000 (< 50,000 limit).

### Test 2: `FNiagaraParticleBudgetScalingTest` (Automated Integration Test)
- **Given**: `UNiagaraConstructVFXComponent` running in a simulation environment with 6 active constructs ($N_{active} = 6$).
- **When**: Scaling active emitter counts.
- **Then**: Total particles emitted is strictly clamped to $\le 50,000$ via the global particle budget manager.

---

## Test Evidence

- Retained visual evidence required: `production/qa/evidence/story-007-1-primes-vfx-evidence.md`
- Screenshots of all 5 Primes emitters under active simulation.
