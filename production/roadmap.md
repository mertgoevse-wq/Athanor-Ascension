# Athanor Ascension: Labcraft — Master Development Roadmap

**Date**: 2026-11-19  
**Status**: Pre-Production / Core Architecture Complete  
**Engine**: Unreal Engine 5.4 C++ (Target) / 5.8 (Reference)  
**Methodology**: CCGS (Claude Code Game Studios) Multi-Agent Architecture  

---

## 1. Executive Summary & Current Status

*Athanor Ascension: Labcraft* has completed the foundational core architecture, delivering an unprecedented blend of rigorous physical/thermodynamic chemical simulation and open-world RPG depth.

### Completed Milestones & Epics (Sprints 001 – 004):
- **Epic 1: Reaction Engine Foundation** (Arrhenius kinetics, Van 't Hoff equilibrium, enthalpy balance $\Delta H$, phase transitions).
- **Epic 2: Glassware Physics & DAG Assembly** (ASTM standardized ground-glass joint topologies, Torricelli hydrodynamic outflow, center-of-mass balance, thermal shock spallation).
- **Epic 3: Dual-Resource Inventory System** (Discrete equipment slot grids, continuous chemical mass/volume accounting, two-phase transactional reservation protocol, encumbrance penalties).
- **Epic 4: Analytical Instruments Suite** (FTIR, 500 MHz NMR, UV-Vis spectrophotometers, HPLC, GC-MS with procedural spectral trace generation and spectral journal).
- **Epic 5: Safety, Accidents & 84-Laboratory Catalog** (PPE barrier stacks, toxic aerosol Gaussian puff plumes, corrosive tissue damage kinetics, full 84 specialized facility infrastructure).
- **Epic 6: Skill Progression & GAS Mastery** (RPG discipline trees, non-linear XP curves, Gameplay Ability System attributes, high-stakes unbanked XP banking system).
- **Epic 7: World Chemistry & Environmental Reactions** (Atmospheric diffusion, reactive surface corrosion, dynamic puddle pooling).
- **Epic 8: Spagyric Anima Summoning & Universal ChemBox** (The Five Alchemical Primes, sealed Anima Matrix Flask synthesis, 8 construct archetypes, continuous Anima Resonance $R_A$ ODE decay, radial tactical command wheel, and ChemBox universal chemical solver).

---

## 2. Multi-Sprint Future Roadmap (Sprints 005 – 008)

```
[Sprint 001 - 004] Core Architecture & Systems (COMPLETE)
       │
       ▼
[Sprint 005] Open World Hubs, Municipal Banks & Barter Guilds
       │
       ▼
[Sprint 006] ChemBox Sandbox UI & Local/Cloud Multi-Tier AI Grounding
       │
       ▼
[Sprint 007] Niagara VFX, Shaders & Audiovisual Polish for Constructs
       │
       ▼
[Sprint 008] Alpha Playtest, Production → Polish Gate & Packaging
```

---

### Sprint 005: Open World Hubs, Municipal Banks & Barter Guilds
**Focus**: Open-World Macro Loop & World Partition Hub Integration  
**Planned Stories**:
1. **Story 005-1**: World Partition Level Streaming for Academic City of Athanor (Sanctuary Districts, Alchemical Harbor, Undercroft Slums).
2. **Story 005-2**: Municipal Bank Vault Physical Terminals (`UOpenWorldBankingSubsystem` integration with in-world 3D vaults and transaction UI).
3. **Story 005-3**: Dynamic NPC Merchant Guilds & Dialogue Trees (`UOpenWorldMerchantSubsystem` integration with psychometric radar attitudes, discounts, and safety refusals).
4. **Story 005-4**: Dynamic Quest Boards & Reagent Bounty System (Procedural procurement quests adapting to player radar spikes and deficits).

---

### Sprint 006: ChemBox Sandbox Mode & Multi-Tier AI Grounding
**Focus**: Universal Sandbox Reaction Engine & Player Creative Freedom  
**Planned Stories**:
1. **Story 006-1**: Interactive 3D Periodic Table & Compound Palette Widget in UMG Slate.
2. **Story 006-2**: Universal Reaction Chamber (Freeform reagent addition, temperature/pressure controls, real-time Arrhenius kinetics graphs).
3. **Story 006-3**: Local ChemLLM-7B Inferenz Node Integration (Streaming reaction prediction via Ollama HTTP bridge at $T=0.05$).
4. **Story 006-4**: Google AI Pro Cloud Grounding Bridge (Automated compound resolution across 100M+ real-world chemical substances using Gemini Pro models).

---

### Sprint 007: Visual Effects, Shaders & Audio Polish
**Focus**: Niagara Systems, Audio Mix, and Elemental Constructs Feel  
**Planned Stories**:
1. **Story 007-1**: Niagara Systems for the Five Primes:
   - *Vulkanischer Azurschwefel*: Blue pyrolysis torch flame ($2200\,\text{K}$).
   - *Rotes Quecksilber*: Metallic fluid bead shimmer and spectral refraction.
   - *Astrales Vitriolsalz*: Floating teal crystalline needle formation.
   - *Ätherischer Azoth*: Iridescent opalescent vortex and phase-shift trails.
   - *Terra Damnata*: Heavy obsidian slag particle gravitational fall.
2. **Story 007-2**: Dynamic Dissolution & Materialization VFX for Construct summoning and $R_A$ depletion.
3. **Story 007-3**: Audio Design Suite: Procedural bubbling, glass clinking, vacuum pump hums, resonance chord drones.

---

### Sprint 008: Alpha Playtest, Performance Optimization & Packaging
**Focus**: Production → Polish Gate, Packaging, and End-to-End Campaign Validation  
**Planned Stories**:
1. **Story 008-1**: Formal Gate Check (Pre-Production $\to$ Production / Polish transition).
2. **Story 008-2**: Performance Profiling & Draw Call Budgeting ($< 16.6\,\text{ms}$ at 60 FPS on target hardware).
3. **Story 008-3**: Dedicated Server Headless Simulation & Reagent Net Serialization Check.
4. **Story 008-4**: Unreal Engine 5.4 Windows 64 Shipping Build Packaging & Smoke Check.

---

## 3. Definition of Done & Quality Pillars
- **Zero AI-Slop**: Every C++ class possesses full doc comments, strict const-correctness, and automated unit/integration tests in `Source/Labcraft/Private/Tests/`.
- **Physical Fidelity**: Every chemical reaction, boiling point curve, and dissipation rate follows verified peer-reviewed scientific literature or explicit alchemical hermetic cosmology.
- **Modular Subsystems**: Separation of concerns enforced across GameInstanceSubsystems, ActorComponents, and UMG Slate widgets.
