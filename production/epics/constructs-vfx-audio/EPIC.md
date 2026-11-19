# Epic: Spagyric Constructs Presentation — Niagara VFX, Spectral Shading & MetaSound Audio

> **Epic ID**: `constructs-vfx-audio`  
> **Status**: Complete  
> **Sprint Allocation**: Sprint 007  
> **Layer**: Presentation  
> **Architecture Module**: `Labcraft`  
> **Dependencies**: `spagyric-summoning`, `reaction-engine`, `glassware-physics`  

---

## 1. Executive Summary

This epic delivers the complete presentation layer for the **Spagyric Anima Summoning Suite** and **Chemical Laboratory Acoustics** in Unreal Engine 5.4.4 (`++UE5+Release-5.4-CL-35576357`). It introduces GPU-simulated **Niagara particle emitters** for each of the Five Alchemical Primes (Azurschwefel flame vortexes, Rotes Quecksilber ferrofluids, Vitriolsalz crystallization, Azoth auroras, Terra Damnata slag plumes), **dynamic opalescent spectral shaders** with temporal dither dissolution for construct lifecycle events, and a **procedural MetaSound laboratory audio suite** generating real-time physical resonance and boiling soundscapes without static sample bloat.

---

## 2. Governing ADRs

| ADR | Title | Layer | Status | Impact on Epic |
|---|---|---|---|---|
| [ADR-0011](../../docs/architecture/adr-0011-niagara-vfx-spectral-shaders-and-metasound-audio.md) | Niagara GPU Emitter Architecture, Opalescent Spectral Shading & Procedural MetaSound Audio Suite | Presentation | **Accepted** | Primary architecture governing Niagara particle budgets, dynamic material instances, and MetaSound DSP graphs |
| [ADR-0008](../../docs/architecture/adr-0008-spagyric-anima-summoning-auxiliary-system.md) | Spagyric Anima Summoning & Auxiliary Construct Architecture | Core | Accepted | Provides construct archetypes, Anima Resonance ($R_A$) mechanics, and state machine hooks |
| [ADR-0004](../../docs/architecture/adr-0004-borosilicate-optical-meniscus-shading.md) | Borosilicate Optical Meniscus Shading | Presentation | Accepted | Supplies thin-film optical interference math and refractive shader parameters |
| [ADR-0001](../../docs/architecture/adr-0001-pure-cpp-kinetic-solver.md) | Pure C++ Kinetic Solver | Foundation | Accepted | Feeds real-time reaction enthalpy, temperature, and bubbling rates into MetaSound graphs |

---

## 3. GDD Requirements Mapping

| Requirement ID | Description | Source GDD | Story | Governing ADR |
|---|---|---|---|---|
| `TR-spagyric-007` | Five Primes Niagara Particle Emitters | `design/gdd/spagyric-summoning-auxiliary-systems.md` | Story 007-1 | ADR-0011 |
| `TR-spagyric-008` | Opalescent Spectral Construct Dissolution Shading | `design/gdd/spagyric-summoning-auxiliary-systems.md` | Story 007-2 | ADR-0011 |
| `TR-spagyric-009` | Procedural MetaSound Laboratory & Construct Audio | `design/gdd/spagyric-summoning-auxiliary-systems.md` | Story 007-3 | ADR-0011 |

---

## 4. Stories

| ID | Title | Layer | Type | Estimate | Status | Governing ADR |
|---|---|---|---|---|---|---|
| **007-1** | [Five Alchemical Primes Niagara GPU Particle Emitters](story-001-five-primes-niagara-emitters.md) | Presentation | Visual/Feel | 2.5 days | Complete | ADR-0011 (Accepted) |
| **007-2** | [Opalescent Spectral Shading & Dithered Construct Dissolution Pipeline](story-002-construct-spectral-dissolution-shading.md) | Presentation | Visual/Feel | 2.5 days | Complete | ADR-0011 (Accepted) |
| **007-3** | [Procedural MetaSound Laboratory Acoustics & Construct Synthesizer](story-003-metasound-procedural-audio-suite.md) | Presentation | Logic | 3.0 days | Complete | ADR-0011 (Accepted) |

---

## 5. Architectural Hierarchy & Authority Separation

1. **Niagara Particle Pipeline** (Story 007-1):
   - `UNiagaraConstructVFXComponent` attaches to construct actors and listens to gameplay tags (`State.Summoning`, `State.Active`, `State.Attack`, `State.Dissolving`).
   - Particles operate on the GPU using Vector Fields and Distance Field collisions.
   - Global active particle count is strictly clamped to $\le 50,000$ particles across all active summons.

2. **Material & Shader Pipeline** (Story 007-2):
   - `M_SpagyricConstruct_Master` implements thin-film iridescent sheen and a 3D triplanar noise dissolution mask.
   - Material instances are managed through a pre-allocated pool (`FConstructMaterialPool`) to prevent runtime allocations.
   - Dissolution executes smoothly over 1.5 seconds when $R_A \le 0.0$ before actor destruction.

3. **MetaSound Audio Pipeline** (Story 007-3):
   - `ULabAcousticsMetaSoundSubsystem` (GameInstanceSubsystem) coordinates procedural glassware resonance, reaction fizzing, and construct soundscapes.
   - Pure C++ descriptor structs (`FConstructVFXDescriptor`, `FMetaSoundLabAcoustics`) allow 100% headless testing.

---

## 6. Definition of Done (DoD)

- [ ] All 3 stories complete their acceptance criteria and automated test suites.
- [ ] Retained visual evidence documented in `production/qa/evidence/`.
- [ ] Headless automation test coverage in `Source/Labcraft/Private/Tests/`.
- [ ] Smoke check pass (`/smoke-check sprint`).
- [ ] Dual-lead QA sign-off (APPROVED).
