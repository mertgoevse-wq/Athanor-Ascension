# Story 007-3: Procedural MetaSound Laboratory Acoustics & Construct Synthesizer

> **Epic**: [constructs-vfx-audio](EPIC.md)  
> **Type**: Logic  
> **Status**: Complete  
> **Estimate**: 3.0 days  
> **Requirement**: `TR-spagyric-009` (from `design/gdd/spagyric-summoning-auxiliary-systems.md` §8.5)  
> **ADR Governing Implementation**: [ADR-0011](../../docs/architecture/adr-0011-niagara-vfx-spectral-shaders-and-metasound-audio.md) (Accepted)  
> **ADR Decision Summary**: Procedural MetaSound audio synthesis graphs driven directly by glassware physical geometry, liquid volume, and chemical reaction thermodynamics. Features real-time modal resonance for glassware, generative boiling/bubbling, construct mechanical/ethereal actuation, and distance-based voice virtualization capped at 32 voices (< 2.0 ms CPU audio thread budget). Controlled via `ULabAcousticsMetaSoundSubsystem` and pure C++ `FMetaSoundLabAcoustics`.  
> **ADR Version**: 2026-11-19  
> **Manifest Version**: 2026-11-19  
> **Control Manifest Rules**: Presentation Layer Rules  
> **Engine**: Unreal Engine 5.4.4  
> **Risk**: LOW  
> **Engine Notes**: MetaSound Source assets (`UMetaSoundSource`) executing on the audio render thread. Concurrency settings managed via `UAudioConcurrency`. Decoupled pure C++ audio descriptor structs for headless verification.  

---

## Context

Static pre-recorded audio loops cannot capture the infinite permutations of laboratory chemistry and construct companions. When a player taps a borosilicate flask, heats an exothermic reaction, or orders a Galvanic Clockwork Golem to haul reagents, the sound should be synthesized procedurally from physical state: flask mass, fluid fill percentage, reaction bubbling rate ($\text{bubbles/sec}$ proportional to gas evolution rate $\dot{n}_{gas}$), and construct velocity. This story establishes the procedural MetaSound architecture and the C++ subsystem binding chemical state to audio parameters.

---

## Acceptance Criteria

1. **Modal Glassware Resonance**: MetaSound graph calculates fundamental resonant frequency $f_0$ from flask volume and fill ratio ($0 \to 100\%$), pitch-shifting acoustic resonance dynamically as liquid is poured or evaporated.
2. **Dynamic Reaction Soundscape**: Boiling, fizzing, and effervescence density are mapped continuously to thermodynamic gas evolution rates $\dot{n}_{gas}$ and reaction temperature ($T$).
3. **Construct Operational Soundscapes**: Distinct procedural audio profiles for clockwork constructs (servo whine, ratchet clicks) and spectral constructs (harmonic pad detuning, ethereal shimmer).
4. **Voice Budgeting & Virtualization**: Global active MetaSound voices are clamped to **32 concurrent voices**; distant or inaudible sources are virtualized with zero DSP cost (< 2.0 ms CPU audio thread budget).
5. **Headless Test Decoupling**: All acoustic mapping formulas, frequency derivations, and voice allocation logic are encapsulated in `FMetaSoundLabAcoustics` and verified via automated unit tests.

---

## QA Test Cases

### Test 1: `FGlasswareResonanceFrequencyTest` (Automated Unit Test)
- **Given**: Standard 500 mL Erlenmeyer flask with dry resonant frequency $f_{dry} = 1200\,\text{Hz}$.
- **When**: Fluid fill volume increases from 0 mL to 250 mL to 500 mL.
- **Then**: Derived resonant frequency drops deterministically: $f_{250} \approx 850\,\text{Hz}$, $f_{500} \approx 620\,\text{Hz}$ ($\pm 10\,\text{Hz}$).

### Test 2: `FMetaSoundVoiceConcurrencyClampTest` (Automated Integration Test)
- **Given**: `ULabAcousticsMetaSoundSubsystem` managing active laboratory and construct audio components.
- **When**: Spawning 48 simultaneous audio events across multiple flasks and constructs.
- **Then**: Active physical voices never exceed 32; lowest priority / farthest events are gracefully virtualized without audio popping.

---

## Test Evidence

- Unit and integration tests passing in `Source/Labcraft/Private/Tests/ConstructsMetaSoundTests.cpp`.
- Retained audio parameter verification log in `production/qa/evidence/story-007-3-audio-evidence.md`.
