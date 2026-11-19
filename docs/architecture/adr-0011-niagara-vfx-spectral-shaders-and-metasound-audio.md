# ADR-0011: Niagara GPU Emitter Architecture, Opalescent Spectral Shading & Procedural MetaSound Audio Suite for Elemental Primes & Spagyric Constructs

## Status
Accepted

## Date
2026-11-19

## Last Verified
2026-11-19

## Decision Makers
- Technical Director (VFX & Niagara GPU Particle Systems)
- Lead Programmer (Material Systems, Shaders & MetaSound Audio)
- Audio Director (MetaSound Generative Soundscapes & Spatialization)
- Systems Designer (Spagyric Construct Presentation & Feedback)

## Summary
Establishes the presentation architecture for the **Five Alchemical Primes**, **Spagyric Construct Materialization/Dissolution**, and **Procedural MetaSound Audio** in Unreal Engine 5.4.4 (`++UE5+Release-5.4-CL-35576357`). Implements a high-performance Niagara GPU emitter suite (`UNiagaraSystem`, `UNiagaraComponent`) rendering Azurschwefel flame vortexes, Rotes Quecksilber ferrofluidic droplets, Astrales Vitriolsalz precipitation, Ätherischer Azoth quantum-phase auroras, and Terra Damnata gravitational slag within a strict 50,000 particle budget (< 1.2 ms GPU time). Establishes dynamic Material Parameter Collection (MPC) shaders for construct opalescent refraction and dithered dissolution upon Anima Resonance ($R_A$) expiration. Integrates a procedural MetaSound synthesis graph driven by glassware geometry and reaction kinetics for realistic resonance and bubbling. Decouples all audio/VFX parameters into pure C++ structs (`FConstructVFXDescriptor`, `FMetaSoundLabAcoustics`) to support 100% deterministic headless testing under `-nullrhi`.

## Engine Compatibility

| Field | Value |
|---|---|
| **Engine** | Unreal Engine 5.4.4 (target) / 5.8 (reference) |
| **Domain** | Rendering / VFX / Audio / Shaders |
| **Layer** | Presentation |
| **Knowledge Risk** | LOW |
| **References Consulted** | `design/gdd/spagyric-summoning-auxiliary-systems.md`, `docs/architecture/adr-0004-borosilicate-optical-meniscus-shading.md`, `docs/architecture/adr-0008-spagyric-anima-summoning-auxiliary-system.md`, `Engine/Plugins/FX/Niagara/Source/Niagara/Public/NiagaraSystem.h`, `Engine/Plugins/Runtime/Metasound/Source/MetasoundEngine/Public/MetasoundSource.h` |
| **Post-Cutoff APIs Avoided** | Deprecated Cascade particle systems, synchronous SoundCue CPU synthesis on GameThread, unpooled dynamic material instances |
| **Verification Required** | Niagara GPU emitter active particle capping (< 50,000), MetaSound voice concurrency limit (<= 32 voices, < 2.0 ms CPU audio thread cost), dynamic material instance pooling, and headless mock delegation |

## ADR Dependencies

| Field | Value |
|---|---|
| **Depends On** | ADR-0004 (Borosilicate Optical Meniscus Shading), ADR-0008 (Spagyric Anima Summoning & Auxiliary Construct Architecture), ADR-0010 (ChemBox Sandbox Mode & Multi-Tier AI Grounding) |
| **Enables** | Epic: `constructs-vfx-audio`, Sprint 007 (Stories 007-1, 007-2, 007-3) |
| **Blocks** | None (Accepted) |
| **Ordering Note** | Consumes distilled energetic states from `ReactionEngine` and visualizes construct states established in `SpagyricSummoning` |

## Context

### Problem Statement
In *Athanor Ascension: Labcraft*, alchemical reactions, summoning rituals, and companion constructs have rigorous mechanical representations under the Spagyric Anima Summoning system (ADR-0008). However, without a dedicated high-fidelity presentation layer, players lack visceral optical and auditory feedback for:
1. The distinctive visual manifestations of the Five Alchemical Primes (e.g. $2200\,\text{K}$ blue-flame combustion, ferrofluidic mercury, crystalline precipitation).
2. Construct life-cycle events: instantaneous summoning materialization, state feedback, and disintegration/dissolution when Anima Resonance ($R_A$) reaches zero.
3. Laboratory acoustic environments: physical glassware vibration, boiling, condenser bubbling, and construct operational soundscapes.

### Technical Constraints
1. **GPU Particle Budget**: High particle counts in cluttered laboratory spaces must never exceed 1.2 ms GPU frame time.
2. **Audio Thread Budget**: Dynamic procedural audio synthesis must not introduce buffer underruns or exceed 2.0 ms CPU time on the audio render thread.
3. **Shader Complexity**: Opalescent refraction and dissolution masks must avoid expensive runtime material recompilations and heavy overdraw.
4. **Headless Testability**: The build pipeline must test presentation logic, particle descriptor configurations, and audio parameter mappings headlessly without requiring a physical GPU or audio device (`-nullrhi`, `-nosound`).

## Decision

### 1. Niagara GPU Particle Emitter Suite for the Five Primes
Implement `UNiagaraConstructVFXComponent` and data-driven emitter configurations for each Prime:
- **Vulkanischer Azurschwefel**: GPU sprite and ribbon emitter simulating turbulent blue-flame vortexes ($2200\,\text{K}$) using a 3D Curl Noise Vector Field. Max particles: 12,000.
- **Rotes Quecksilber**: GPU mesh particles simulating ferrofluidic droplets with dynamic surface tension forces and metallic specular response. Max particles: 8,000.
- **Astrales Vitriolsalz der Weisen**: Hexagonal prismatic crystalline precipitation with geometric growth simulation along construct surface normals. Max particles: 6,000.
- **Ätherischer Azoth**: Quantum-phase aurora ribbon emitter with wavelength dispersion and subtle light emission. Max particles: 10,000.
- **Terra Damnata**: Heavy gravitational slag plumes with localized ground collision and volumetric dust attenuation. Max particles: 8,000.
- **Total Particle Limit**: Clamped at 50,000 particles globally across all active constructs via `NiagaraSystemPool`.

### 2. Spectral Opalescent & Dissolution Shading Pipeline
Construct materials utilize a unified Master Material (`M_SpagyricConstruct_Master`) with Dynamic Material Instances (MID):
- **Thin-Film Optical Interference**: Calculates phase wavelength shifts to create authentic opalescent iridescent sheen based on construct health and resonance.
- **Temporal Dither Dissolution**: Implements a 3D triplanar noise dissolution mask driven by the scalar parameter `DissolutionProgress` ($0.0 \to 1.0$). When $R_A \to 0$, the construct dissolves over 1.5 seconds with glowing emissive burn edges before actor destruction.
- **Instance Pooling**: Material instances are allocated from a pre-warmed pool (`FConstructMaterialPool`) to prevent Garbage Collection hitches during repeated summoning.

### 3. Procedural MetaSound Synthesis Architecture
Replace legacy SoundCues with procedural MetaSound graphs (`UMetaSoundSource`):
- **Glassware Resonance Node**: Real-time modal physical synthesis calculating acoustic resonant frequencies:
  $$f_n = \frac{v_{sound}}{2\pi} \cdot \sqrt{\frac{k_{glass}}{m_{flask}}}$$
  Modulated by liquid fill volume and viscosity.
- **Thermodynamic Reaction Soundscape**: Generative audio graphs mapping reaction temperature ($T$), reaction enthalpy ($\Delta H$), and bubbling rate directly to oscillator frequencies and noise generators.
- **Construct Vocalisation & Actuation**: Hybrid FM-synthesis graphs providing servo-mechanical whirrs for clockwork constructs and ethereal harmonic pads for spectral constructs.
- **Concurrency & Virtualization**: Global voice concurrency limit capped at 32 voices with distance-based volume rolloff and priority virtualization.

### 4. Pure C++ Data Decoupling for Headless CI Verification
All presentation logic is controlled through decoupled pure C++ structs:
- `FConstructVFXDescriptor`: Contains particle counts, primary/secondary colors, spawn rates, and noise scales.
- `FConstructDissolutionState`: Tracks normalized dissolution progress ($0.0$ to $1.0$), emissive edge width, and audio fade multipliers.
- `FMetaSoundLabAcoustics`: Encapsulates resonance frequency, Q-factor, bubbling density, and room reverb impulse response settings.
- Enables 100% deterministic unit and integration tests under headless `-nullrhi` execution.

## Consequences

### Positive
- Stunning, AAA-grade visual and auditory presentation for alchemical companion summons and reaction chambers.
- Predictable GPU and audio thread performance budgets guarded by strict capping mechanisms.
- Flawless materialization and dissolution effects with zero actor popping.
- Full automation testability in headless CI environments.

### Negative
- Requires careful LOD authoring for Niagara emitters to maintain performance on lower-tier hardware.
- Memory overhead for pre-warmed material instance and sound concurrency pools (~12 MB RAM).

## Alternatives Considered
- **Legacy Cascade Particles & SoundCues**: Rejected because Cascade lacks GPU simulation features and SoundCues do not support procedural real-time synthesis based on chemical kinetics.
- **Pre-rendered Flipbook Dissolution**: Rejected because it cannot react dynamically to arbitrary construct skeletal meshes and hit locations.

## GDD Requirements Addressed

| Requirement | Description | Source | Primary Implementation |
|---|---|---|---|
| `TR-spagyric-007` | Five Primes Niagara Particle Emitters | `design/gdd/spagyric-summoning-auxiliary-systems.md` | `UNiagaraConstructVFXComponent`, `FConstructVFXDescriptor` |
| `TR-spagyric-008` | Opalescent Spectral Construct Dissolution Shading | `design/gdd/spagyric-summoning-auxiliary-systems.md` | `M_SpagyricConstruct_Master`, `FConstructDissolutionState` |
| `TR-spagyric-009` | Procedural MetaSound Laboratory & Construct Audio | `design/gdd/spagyric-summoning-auxiliary-systems.md` | `ULabAcousticsMetaSoundSubsystem`, `FMetaSoundLabAcoustics` |
