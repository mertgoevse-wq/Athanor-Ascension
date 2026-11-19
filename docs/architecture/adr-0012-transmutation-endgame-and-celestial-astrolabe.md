# ADR-0012: Transmutation Endgame, Celestial Astrolabe Alignment & Principal Investigator Accreditation Defense

## Status
Accepted

## Date
2026-11-19

## Last Verified
2026-11-19

## Decision Makers
- Technical Director (Endgame Architecture & Transmutation Simulation)
- Lead Programmer (C++ Subsystems, Kinetic Solver Binding & Astrolabe Mathematics)
- Creative Director (Hermetic Lore & Principal Investigator Defense Narrative)
- Systems Designer (Transmutation Stoichiometry, Celestial Multipliers & Jury Scoring)

## Summary
Establishes the architecture for the **Sprint 008 Master World & Transmutation Endgame** in Unreal Engine 5.4.4 (`++UE5+Release-5.4-CL-35576357`). Introduces the **Magnum Opus Transmutation Reactor** (`UTransmutationReactorSubsystem`, `ATransmutationReactorActor`), simulating Chrysopoeia (base-metal transmutation into alchemical gold) and Alkahest universal solvent synthesis governed by mass conservation and containment field stability. Implements the **Celestial Astrolabe** (`UCelestialAstrolabeComponent`), calculating orbital harmonic phases for 7 classical astronomical bodies to drive time-dependent catalytic modifiers ($\Psi_{\text{astral}}$). Establishes the **Principal Investigator (PI) Defense Framework** (`UPIDefenseSubsystem`), an evidence-driven academic and regulatory jury encounter evaluating the player's 14-discipline mastery, spectral evidence portfolios, and scientific honor. All systems are fully decoupled into pure C++ math structs (`FTransmutationRecipe`, `FAstrolabePlanetaryAspect`, `FPIDefenseScorecard`) ensuring 100% deterministic headless testing under `-nullrhi`.

## Engine Compatibility

| Field | Value |
|---|---|
| **Engine** | Unreal Engine 5.4.4 (target) / 5.8 (reference) |
| **Domain** | Gameplay Framework / Transmutation Chemistry / Astrolabe Mechanics / Narrative Jury |
| **Layer** | Feature / Endgame |
| **Knowledge Risk** | LOW |
| **References Consulted** | `design/PRD.md`, `design/gdd/storyline-quests.md`, `design/gdd/specialized-laboratories-catalog.md`, `docs/architecture/adr-0001-pure-cpp-kinetic-solver.md`, `docs/architecture/adr-0008-spagyric-anima-summoning-auxiliary-system.md` |
| **Post-Cutoff APIs Avoided** | Non-deterministic timeline floats, GameThread blocking orbital simulations, hardcoded jury dialogue trees |
| **Verification Required** | Mass-conservation stoichiometry in transmutation, vessel degradation under Alkahest, cyclic astrolabe phase angles, and deterministic scoring of the PI accreditation jury defense |

## ADR Dependencies

| Field | Value |
|---|---|
| **Depends On** | ADR-0001 (Pure C++ Kinetic Solver), ADR-0003 (Inventory Molar Accounting), ADR-0007 (Skill Progression & GAS), ADR-0008 (Spagyric Anima Summoning), ADR-0011 (Niagara VFX & MetaSound Acoustics) |
| **Enables** | Epic: `transmutation-endgame`, Sprint 008 (Stories 008-1, 008-2, 008-3) |
| **Blocks** | None (Accepted) |
| **Ordering Note** | Serves as the ultimate synthesis layer, integrating all 14 disciplines, laboratory facilities, and spagyric constructs into the game's finale |

## Context

### Problem Statement
*Athanor Ascension: Labcraft* features expansive foundational chemistry, open-world facilities, and spagyric companion systems across Sprints 001 through 007. To bring the player's journey from novice cellar chemist to renowned Principal Investigator to a satisfying and climactic conclusion, the game requires:
1. **The Ultimate Alchemical Feat (The Great Work / Magnum Opus)**: A functional Transmutation Reactor executing Chrysopoeia (lead $\to$ gold transmutation) and Alkahest solvent synthesis, adhering to physical stoichiometry and requiring containment management.
2. **Dynamic Planetary Harmonics**: A Celestial Astrolabe system reflecting Hermetic macrocosm-microcosm principles ("As above, so below"), modifying reaction kinetics and transmutation yields based on real-time orbital aspects.
3. **The Master Capstone Trial**: An academic, scientific, and regulatory accreditation defense where the player defends their published findings, analytical spectra, and lab conduct before an authoritative jury.

### Technical Constraints
1. **Conservation of Mass & Energy**: Transmutation cannot be an arbitrary item swap. It must obey molar stoichiometry, energy requirements (kilojoules of thermal/anima power), and precipitate byproduct accounting ($< 10^{-6}$ mass discrepancy).
2. **Containment Kinetics**: Alkahest as a universal solvent must continuously stress its containment apparatus; failure of containment must trigger recoverable, hazardous environmental spills.
3. **Orbital Phase Determinism**: The astrolabe must calculate continuous planetary angles without cumulative floating-point drift over hundreds of gameplay hours.
4. **Headless Verification**: The entire transmutation cycle, planetary aspect calculations, and jury defense scoring must execute deterministically in headless CI under `-nullrhi`.

## Decision

### 1. Magnum Opus Transmutation Reactor (`UTransmutationReactorSubsystem`)
Implement `UTransmutationReactorSubsystem` managing high-tier transmutation vessels (`ATransmutationReactorActor`):
- **Chrysopoeia Equation**:
  $$\Delta m_{\text{Au}} = \eta_{\text{base}} \cdot \left(\frac{M_{\text{Au}}}{M_{\text{Pb}}}\right) \cdot m_{\text{Pb}} \cdot \Psi_{\text{astral}} \cdot \Phi_{\text{alkahest}}$$
  Where $M_{\text{Au}} = 196.9665\,\text{g/mol}$, $M_{\text{Pb}} = 207.2\,\text{g/mol}$, and $\eta_{\text{base}} = 0.45$.
- **Alkahest Containment Kinetics**:
  Alkahest requires an active magnetic/anima stabilization field ($\chi_{\text{containment}} \in [0.0, 1.0]$). Vessel wall erosion is computed per tick:
  $$\frac{d(d_{\text{wall}})}{dt} = -k_{\text{dissolve}} \cdot (1.0 - \chi_{\text{containment}})$$
  When $d_{\text{wall}} \le 0.0$, containment breaches, triggering exothermic vaporization and environmental acid pools.
- **Reaction States**: `ETransmutationState` (`Idle`, `Preheating`, `AstralTuning`, `AlkahestInjection`, `Transmuting`, `Quenching`, `Success`, `ContainmentBreach`).

### 2. Celestial Astrolabe Architecture (`UCelestialAstrolabeComponent`)
The astrolabe component tracks the orbital mechanics of the 7 Classical Alchemical Bodies (Sun, Moon, Mercury, Venus, Mars, Jupiter, Saturn):
- **Orbital Phase Evaluation**:
  $$\theta_i(t) = \left(\theta_{0, i} + \omega_i \cdot t\right) \pmod{360.0^\circ}$$
- **Aspect Calculation**:
  Relative angle $\Delta \theta_{ij} = |\theta_i - \theta_j| \pmod{180.0^\circ}$. Detects:
  - *Conjunction* ($\Delta \theta \le 5.0^\circ$): Multiplier $\times 1.5$ (Solar/Lunar Eclipse yields $\times 2.5$).
  - *Trine* ($120.0^\circ \pm 5.0^\circ$): Harmonic stability $+40\%$.
  - *Opposition* ($180.0^\circ \pm 5.0^\circ$): Volatility $+50\%$, reaction speed $+75\%$.
- **Astral Multiplier $\Psi_{\text{astral}}$**:
  Aggregates positive harmonic alignments to scale transmutation yield and spagyric construct resonance.

### 3. Principal Investigator Accreditation Defense (`UPIDefenseSubsystem`)
The final trial evaluating player readiness for Principal Investigator rank:
- **Jury Roster**: 3 Panelists representing academia (Dean of Chemistry), regulatory oversight (Department of Environmental Safety), and industrial commerce (Merchant Guild Envoy).
- **Evaluation Dimensions**:
  - *Discipline Breadth*: Count of mastered disciplines ($\ge 10$ required, 14 optimal).
  - *Spectral Evidence Portfolio*: Verified analytical datasets submitted (FTIR, 1H/13C NMR, HRMS Orbitrap spectra).
  - *Safety & Integrity*: Historical record of laboratory incident remediation vs uncontained toxic spills.
  - *Transmutation Proof*: Physical submission of verified 24-karat transmuted gold ingot or stabilized alkahest vial.
- **Scoring**: $S_{\text{jury}} \in [0, 100]$. Threshold: $S \ge 70$ passes; $S \ge 90$ passes with High Distinction (unlocks Grandmaster PI Laboratory license).

## Consequences

### Positive
- Delivers a climactic, intellectually satisfying endgame bridging historical alchemy and rigorous modern chemistry.
- Dynamic planetary mechanics inject cyclical variety into long-term laboratory operations.
- Evidence-based jury trial validates all gameplay mechanics invested by the player across Sprints 001 to 007.
- Complete headless unit testability with zero dependencies on graphical rendering or non-deterministic audio.

### Negative
- Transmutation calculations require precise floating-point tolerances to prevent molar conservation drift.
- The astrolabe adds continuous background tick evaluation to the game instance.

## Alternatives Considered
- **Instantaneous Transmutation Crafting Button**: Rejected because it trivializes the core identity of *Athanor Ascension: Labcraft* as a true physical chemistry simulation.
- **Purely Cinematic Endgame**: Rejected because player agency, scientific defense of evidence, and live reactor operation are essential to satisfying the Principal Investigator fantasy.

## GDD Requirements Addressed

| Requirement | Description | Source | Primary Implementation |
|---|---|---|---|
| `TR-transmute-001` | Magnum Opus Transmutation Reactor & Chrysopoeia | `design/PRD.md` §2.14 | `UTransmutationReactorSubsystem`, `FTransmutationRecipe` |
| `TR-transmute-002` | Alkahest Universal Solvent Kinetics | `design/PRD.md` §2.14 | `UTransmutationReactorSubsystem`, `FAlkahestVesselState` |
| `TR-transmute-003` | Celestial Astrolabe Orbital Mechanics | `design/PRD.md` §2.14 | `UCelestialAstrolabeComponent`, `FAstrolabePlanetaryAspect` |
| `TR-transmute-004` | Principal Investigator Accreditation Defense | `design/PRD.md` §1.4 | `UPIDefenseSubsystem`, `FPIDefenseScorecard` |
