# Product Requirements Document (PRD): Athanor Ascension: Labcraft

**Project**: Athanor Ascension: Labcraft  
**Status**: Living Document (Active Elicitation)  
**Target Engine**: Unreal Engine 5.4.4 C++  
**Architecture**: Claude Code Game Studios Multi-Agent Architecture  
**Last Updated**: 2026-11-19  

---

## 1. Vision & Core Pillars

*Athanor Ascension: Labcraft* is an authentic scientific simulation RPG and alchemical sandbox set in an expansive, seamless open world. Players transition from an improvised cellar chemist into a world-renowned Principal Investigator, mastering physical chemistry, spagyric companion summoning, and cutting-edge laboratory instrumentation.

### Core Experience Pillars
1. **Uncompromised Scientific Authenticity**: Every reaction obeys true chemical kinetics (Arrhenius/Eyring/Marcus equations), mass conservation ($< 10^{-6}$ error), and thermodynamics across **500,000+ real compounds** from PubChem, ChEMBL, DrugBank, and NIST (including 133 curated PiHKAL phenethylamines and TiHKAL tryptamines).
2. **Spagyric Companion Constructs with Dual Autonomy**: Alchemists distill the Five Elemental Primes and synthesize authentic chemical substrates and modular glassware apparatus to assemble companions. Companions operate in **dual modes**: autonomous ambient assistance (spill cleanup, exotherm cooling, toxic scrubbing) AND direct execution strictly on command via the tactical command wheel.
3. **84+ Distinct Physical Laboratories**: Across 14 disciplines, players discover, unlock, and operate 84 fully equipped facilities ranging from clandestine forest bunkers to Tier 4 cryogenic quantum beamlines.
4. **Massive Glassware Ecosystem (1,000+ Apparatus Units)**: Deep procedural and modular glassware assembly supporting ASTM ground-glass joints, Schlenk vacuum manifolds, Soxhlet extractors, Vigreux columns, Dean-Stark water traps, and alchemical cucurbits.
5. **Learn by Doing with Recoverable Failure**: Accidents (spills, acid burns, glassware fracture, thermal runaways) cause dynamic environmental hazards and reputation changes, but never permanent game-over screens.

---

## 2. World & Facility Infrastructure

- **Open World Districts**: 6 major geographical biomes (Alpine, Coastal, Industrial, Urban Metropolis, Karst Caves, Badlands) partitioned into 14 municipal districts via UE 5.4 World Partition.
- **Municipal Services**: Secure alchemical banks with physical pneumatic vault terminals, psychometric merchant guilds, and regional bounty boards.
- **84+ Fully Simulated Laboratories (14 Disciplines x 6 Specialized Facilities)**:
  1. *Clandestine Chemistry*: Forest bunker, mobile cargo van, warehouse reflux unit, subterranean pilot, shipping container, bomb shelter.
  2. *Analytical Chemistry*: Teaching lab, FTIR/UV-Vis spectrophotometry, high-field NMR cryoprobe, UHPLC/GC-MS, HRMS Orbitrap, cleanroom trace metals.
  3. *Environmental & Soil Chemistry*: Soil core digestion, water catchment aquatic, atmospheric aerosol, ecotoxicology mesocosm, pesticide PFAS MS, field mobile van.
  4. *Materials Science & Metallurgy*: Pyrometallurgical arc furnace, powder sintering, PVD sputter coater, Czochralski crystal puller, mechanical tensile testing, HR-TEM/SEM.
  5. *Forensic Chemistry*: Crime scene field trace, toxicology screening, ballistics GSR SEM, latent fingerprint fluorescence, arson accelerant GC, counterfeit spectral analysis.
  6. *Radiochemistry & Isotope Separation*: Alpha spectrometry, shielded beta/gamma glovebox, cyclotron PET radiopharma, actinide hotcell, centrifuge cascade, vitrification plant.
  7. *High-Energy & Particle Physics*: Linac beamline prep, superconducting RF cavity, UHV surface science, synchrotron microdiffraction, tokamak plasma diagnostics, dilution refrigerator.
  8. *Pharmacology & Neurochemistry*: Radioligand binding, patch clamp electrophysiology, automated hERG screening, microdialysis HPLC, combinatorial library, cryo-EM drug design.
  9. *Genetics & Molecular Cloning*: Recombinant PCR electrophoresis, CRISPR-Cas9 workstation, high-throughput NGS, cell culture transfection, automated colony picker, BSL-3 viral vector suite.
  10. *Chemical Biology & Bio-Fermentation*: Bacterial benchtop bioreactor, continuous turbidostat, downstream FPLC protein purification, 500L pilot bioreactor, anaerobic chemostat, secondary metabolite recovery.
  11. *Petrochemical & Polymer Engineering*: Fractional distillation column, catalytic microreactor, GPC/SEC molar mass, high-pressure autoclave, rheology DMA/DSC, BET surface area analyzer.
  12. *Explosives & Energetic Materials*: Chilled nitration bunker, ballistic mortar velocity, impact fallhammer, vacuum manometric stability, shaped-charge X-ray, nanothermite sol-gel.
  13. *Astrochemistry & Planetary Science*: Interstellar cryogenic ice simulator, carbonaceous chondrite prep, planetary atmosphere cell, shock tube reentry, vacuum UV cryomatrix, ultra-clean sample return vault.
  14. *Ancient Alchemy & Hermetic Spagyrics*: Athanor calcination hearth, spagyric circulatory aludel, vacuum alembic distillation, alkahest solvent retort, celestial astral chamber, Magnum Opus transmutation sanctum.

---

## 3. Technology & Simulation Stack

- **Physics & Kinetics Engine**: Stiff ODE solvers (CVODE/LSODA) executing at 100 Hz substepping.
- **Glassware Assembly Engine**: Graph-based apparatus network simulating fluid dynamics, heat transfer, and pressure gradients across 1,000+ interchangeable components.
- **4-Tier Chemical Inference Cascade**:
  - *Tier 1*: Deterministic SQLite chemical database lookup (< 1 ms) over 500,000+ species.
  - *Tier 2*: Local ChemLLM-7B via Ollama HTTP streaming daemon.
  - *Tier 3*: Google AI Pro (Gemini REST API) structured cloud grounding.
  - *Tier 4*: Mayr-Patz heuristic physical reactivity solver ($\log_{10} k = s_N(N+E)$).
- **Presentation Layer**: Niagara GPU particle emitters for the 5 Primes, opalescent spectral thin-film shaders, and real-time modal MetaSound glassware resonance.

---

## 4. Construct Companion Autonomy & Multi-Stage Fabrication

### Dual Operational Autonomy
- **Autonomous Assist Mode**:
  - Background perception scans the active laboratory for hazards.
  - *Spill Neutralization*: Applies neutralizing agents (bicarbonate, citric acid, sand) to floor corrosives.
  - *Exotherm Suppression*: Rapidly brings cryogenic coolant or ice baths to stabilizing runaway exothermic reactions.
  - *Vapor Scrubbing*: Deploys internal carbon/acid scrubbers to neutralize airborne toxic contaminants.
  - *Apparatus Stabilization*: Clamps trembling distillation glassware under vacuum.
- **Command Direct Mode**:
  - Strictly stands down from independent actions and holds position until ordered via the tactical radial command wheel (`Follow & Guard`, `Offensive Perimeter`, `Assist Reaction`, `Transport Apparatus`, `Dissolve & Condense`).

### Multi-Stage Scientific & Apparatus Synthesis
Constructs are fabricated through rigorous multi-stage physical and chemical processes:
1. **Stage 1: Chemical Substrate Synthesis**:
   - Synthesize conductive organic polymers (PEDOT:PSS, polyaniline), piezoelectric quartz resonators, and metal-organic frameworks (MOFs) in specialized chemical synthesis labs.
2. **Stage 2: Structural Apparatus Assembly**:
   - Combine precision borosilicate glassware chassis (ASTM 24/40 taper joints), PTFE solenoid valves, and 316 stainless-steel skeletal mountings on assembly workstations.
3. **Stage 3: Spagyric Anima Infusion**:
   - Distill Elemental Primes (Azurschwefel, Rotes Quecksilber, Vitriolsalz, Azoth, Terra Damnata) to prepare sealed Anima Matrix Flasks via `USpagyricSummoningSubsystem`.
4. **Stage 4: Workbench Calibration & Activation**:
   - Mount the matrix into the chassis at an advanced workbench (`ALabWorkstationActor`), perform spectrophotometric alignment, and calibrate resonance ($R_A$) to complete activation.

---

## 5. Living Player Experience Preferences (Interview Log)

| Topic | Focus | Player Decision / Preference | Incorporated Status |
|---|---|---|---|
| **Companion Autonomy** | How autonomous should companion helpers be in the laboratory? | **Dual Mode**: Both fully autonomous (ambient spill cleaning, temperature/fire control, hazard suppression) AND direct execution strictly on command via the tactical radial wheel. | **Incorporated in C++ & PRD** |
| **Construct Creation** | How should companion constructs be manufactured? | **Multi-Stage Authentic Scientific Synthesis**: Created via multi-step chemical syntheses (polymers, crystals) and physical assembly from real laboratory apparatus (glassware, valves, chassis), making it as scientifically authentic as possible. | **Incorporated in C++ & PRD** |
| **Database & Lab Scale** | What scale should the laboratory and compound catalog have? | **84+ Distinct Lab Types** across 14 disciplines; **1,000+ Glassware Units**; **500,000+ Chemical Compounds** including all 75 PiHKAL phenethylamines and 58 TiHKAL tryptamines explicitly enumerated. | **Incorporated in project.yaml & PRD** |
| **Visual & Audio Feel** | Blue flame vortexes vs. subtle alchemical glow; realistic harsh machine noise vs. harmonic synth music? | *Interview In Progress (Next Question)* | Pending Player Input |
| **Exploration vs. Laboratory** | Time balance between gathering reagents in the wild vs. experimenting in high-tech labs? | *Upcoming Topic* | Pending Player Input |
