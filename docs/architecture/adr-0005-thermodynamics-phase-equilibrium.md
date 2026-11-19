# ADR-0005: Thermodynamics, Phase Equilibrium & Unscripted Reactivity Architecture

## Status
Accepted

## Date
2026-11-18

## Last Verified
2026-11-18

## Decision Makers
Technical Director, Lead Chemist, Unreal Specialist, Systems Architect

## Summary
Solves the challenge of simulating first-principles non-ideal thermodynamics, 3-node thermal boundaries, phase equilibria, and unscripted chemical reactivity across 250,000+ compounds while guaranteeing 60 FPS game-thread determinism. Decides to implement pure C++ modular thermodynamic solvers (Van 't Hoff, Pitzer, UNIFAC-Dortmund VLE), a 3-node thermal boundary network, memory-mapped flat binary compound storage with 64-bit InChIKey hashing, an unscripted Mayr-Patz/pKa reactivity engine, an asynchronous out-of-process AI inference bridge, and GPU compute dispatch for non-stiff ambient reactions.

## Engine Compatibility

| Field | Value |
|-------|-------|
| **Engine** | Unreal Engine 5.4.4 (target) / 5.8 (reference) |
| **Domain** | Simulation / Thermodynamics |
| **Layer** | Foundation |
| **Knowledge Risk** | LOW |
| **References Consulted** | `docs/engine-reference/unreal/VERSION.md`, `docs/engine-reference/unreal/current-best-practices.md`, `docs/engine-reference/unreal/modules/physics.md`, `Source/LabcraftReactionEngine/Public/Kinetics/KineticIntegrator.h` |
| **Post-Cutoff APIs Used** | None (pure ISO C++20 algorithms, standard asynchronous worker threads, HLSL compute shaders) |
| **Verification Required** | Van 't Hoff equilibrium constant shifts across temperature (273 K - 500 K), 3-node thermal boundary conduction stability under 50 °C/s shock, UNIFAC azeotrope convergence, binary compound catalog search < 0.05 ms, zero allocations on steady-state integration ticks |

## ADR Dependencies

| Field | Value |
|-------|-------|
| **Depends On** | ADR-0001 (Pure C++ Numerical Kinetic Solver) |
| **Enables** | ADR-0002 (ASTM Glassware Joint DAG), ADR-0003 (Dual-Resource Inventory), ADR-0004 (Borosilicate Optics) |
| **Blocks** | Epic Reaction Engine (Stories covering thermodynamics, chemical catalog, and sandbox reactivity) |
| **Ordering Note** | Executes in tight synchronization with `FKineticIntegrator` inside the `LabcraftReactionEngine` runtime module at the fixed 100 Hz substepping tick |

## Context

### Problem Statement
Simulating photorealistic, authentic laboratory chemistry requires moving far beyond static, scripted crafting recipes (e.g., combining Item A with Item B to trigger a canned animation). Players must be free to mix arbitrary combinations from over 250,000 authentic chemical compounds and observe emergent, physically-governed chemical phenomena:
1. Endothermic and exothermic temperature shifts,
2. Non-ideal electrolyte activities,
3. Multi-component vapor-liquid equilibria (azeotrope formation and altitude-dependent boiling points),
4. Convective and conductive thermal stress across vessel boundaries,
5. Spontaneous proton exchange, precipitation, and electrophilic-nucleophilic coupling,
6. Headspace pressurization, vapor evolution, and vessel implosion/explosion.

Executing these first-principles calculations in real time across tens or hundreds of active containers without inducing frame-rate hitching or memory thrashing presents a severe architectural challenge.

### Constraints
- **Zero Garbage Collection Overhead**: All inner-loop thermodynamic solvers and database lookups must operate on flat memory structures without referencing `UObject`, `TObjectPtr`, or invoking `FMemory::Malloc`.
- **Fixed Substep Determinism**: Thermal network stepping and phase equilibria must integrate with the 100 Hz fixed substepping loop ($\Delta t = 0.01\,\text{s}$) defined in ADR-0001.
- **Memory Footprint**: The 250,000+ chemical compound catalog must remain within strict memory ceilings (< 128 MB RAM total) and initialize in < 1.0 s without stalling the initial level load.
- **Non-Blocking AI Integration**: AI-driven synthetic route prediction (ChemLLM-7B) must never execute on the game thread.
- **Engine Compatibility**: Target engine is Unreal Engine 5.4.4 with forward compatibility for UE 5.8. All code must compile cleanly under ISO C++20.

### Requirements
- **TR-reaction-004**: Realize standard enthalpy/free energy calculations, Van 't Hoff temperature dependency, Debye-Hückel and Pitzer non-ideal electrolyte activities, and UNIFAC-Dortmund VLE.
- **TR-reaction-005**: Realize 3-node thermal boundary network ($T_{fluid} \leftrightarrow T_{glass} \leftrightarrow T_{env}$), localized thermal shock detection ($|dT/dt| > 50\,^\circ\text{C/s}$), and critical external vacuum buckling pressure calculation.
- **TR-reaction-006**: Calculate deterministic Reaction Quality ($Q = 0.40Y + 0.30P + 0.15S + 0.10N + 0.05E$) and scale skill experience rewards ($X_{raw}$).
- **TR-reaction-007**: Implement 4-tier AI prediction fallback hierarchy (Benson/Joback $\rightarrow$ Tanimoto Analogue $\rightarrow$ ChemLLM $\rightarrow$ Conservative Default) with physical sanity guardrails.
- **TR-reaction-008**: Provide deterministic GPU compute shader acceleration for massive non-stiff ambient reactions (open-world spills) with seamless CPU SIMD fallback.
- **TR-reaction-009**: Architect an immutable 250,000+ chemical substance database with canonical InChIKey hash indexing and compact binary records.
- **TR-reaction-010**: Implement unscripted sandbox reactivity: Brønsted $pK_a$ proton exchange, Mayr-Patz coupling ($\log_{10} k = s_N(N+E)$), $K_{sp}$ precipitation, and Henry's law headspace degassing.

## Decision

We decide to architect the thermodynamic, thermal transport, and sandbox reactivity systems as modular, pure C++ engines encapsulated inside the `LabcraftReactionEngine` module, co-located with `FKineticIntegrator`:

### 1. Pure C++ Thermodynamic & Activity Architecture (`FThermodynamicEngine`)
- **Van 't Hoff Temperature Shifting**: Standard reaction enthalpies $\Delta H^\circ_{rxn}$ and Gibbs free energies $\Delta G^\circ_{rxn}$ are calculated at 298.15 K. Equilibrium constants shift across temperature via:
  $$\ln\left(\frac{K_{eq}(T)}{K_{eq}(T_0)}\right) = -\frac{\Delta H^\circ_{rxn}}{R} \left(\frac{1}{T} - \frac{1}{T_0}\right)$$
- **Non-Ideal Electrolyte Activities**: Mean ionic activity coefficients $\gamma_\pm$ are determined based on ionic strength $I = \frac{1}{2} \sum m_i z_i^2$:
  - For $I < 0.1\text{ M}$: Debye-Hückel limiting law: $\log_{10} \gamma_\pm = -A |z_+ z_-| \sqrt{I}$.
  - For $I \ge 0.1\text{ M}$: Extended Debye-Hückel / Pitzer ion-interaction model incorporating second virial coefficients ($B_{MX}$) to capture non-ideal salting-out effects.
- **Vapor-Liquid Equilibrium (UNIFAC-Dortmund VLE)**: Multi-component vapor-liquid phase partitioning calculates activity coefficients $\gamma_i = \gamma_i^C \cdot \gamma_i^R$ (combinatorial and residual group-contribution terms). Bubble point temperatures and equilibrium vapor mole fractions $y_i P = x_i \gamma_i P_i^{sat}(T)$ are resolved iteratively, capturing realistic azeotropic mixtures (e.g., ethanol-water 95.6% distillation barrier) without hardcoded lookup tables.

### 2. 3-Node Thermal Boundary Network (`FThermalBoundaryNetwork`)
Every vessel maintains three coupled thermal nodes:
- **Node 1 ($T_{fluid}$)**: Bulk liquid core, driven by chemical reaction enthalpy $\sum r_i (-\Delta H_i)$ and internal convective wall transfer $U A (T_{fluid} - T_{glass})$.
- **Node 2 ($T_{glass,in} / T_{glass,out}$)**: Cylindrical or spherical vessel wall boundary tracking radial temperature gradients and thermal expansion stress.
- **Node 3 ($T_{env}$)**: Surrounding environment (hotplate oil bath, heating mantle, cryo-bath, or ambient lab air).
- **Coupled Heat Balance Equations**:
  $$\rho V C_p \frac{dT_{fluid}}{dt} = \sum_{i} r_i (-\Delta H_i) - U A (T_{fluid} - T_{glass})$$
  $$m_{glass} C_{p,glass} \frac{dT_{glass}}{dt} = U A (T_{fluid} - T_{glass}) - h_{ext} A_{ext} (T_{glass} - T_{env})$$
- **Thermal Shock & Implosion Rupture**:
  - If $|dT_{glass}/dt| > 50\,^\circ\text{C/s}$, a thermal shock failure is triggered, fracturing the glassware and broadcasting `OnThermalShockFracture`.
  - Under vacuum distillation, critical external buckling pressure is evaluated continuously:
    $$P_{critical} = \frac{2 E}{1 - \nu^2} \left(\frac{d_{wall}}{2 R_{vessel}}\right)^3$$
    When $P_{ambient} - P_{internal} > P_{critical}$, catastrophic implosion occurs, shattering the apparatus.

### 3. Unscripted Sandbox Reactivity Engine (`FSandboxReactivityEngine`)
Arbitrary chemical mixtures undergo dynamic first-principles chemical reasoning:
1. **Instantaneous Proton Transfer ($pK_a$ Matrix)**: Evaluates all Brønsted acid-base pairs in $< 0.05\,\text{ms}$. If $\Delta pK_a = pK_a(\text{base}\cdot\text{H}^+) - pK_a(\text{acid}) > 0$, forward neutralization proceeds spontaneously, releasing neutralization heat ($\Delta H_{neut} \approx -57.3\,\text{kJ/mol}$) and shifting solution pH.
2. **Mayr-Patz Electrophile-Nucleophile Coupling**: Uncatalogued bimolecular organic reactions evaluate coupling rates via:
   $$\log_{10} k = s_N (N + E)$$
   where $s_N$ and $N$ characterize the nucleophile and $E$ the electrophile. Activation energies are calculated dynamically to evaluate temperature dependency:
   $$k(T) = 10^{s_N(N + E)} \exp\left(-\frac{E_a}{R}\left(\frac{1}{T} - \frac{1}{293.15}\right)\right)$$
3. **Lattice Precipitation ($K_{sp}$ Resolution)**: Instantaneous ion activity product $Q_{sp} = \prod a_i^{\nu_i}$ is compared against temperature-dependent $K_{sp}(T)$. When $Q_{sp} > K_{sp}$, crystalline precipitate nucleates and precipitates out of solution as an insoluble solid phase.
4. **Headspace Degassing (Henry's Law)**: Evolved volatile products disengage from solution:
   $$\frac{dn_{gas}}{dt} = k_{mass\_transfer} \cdot A_{surface} \cdot (c_{liquid} - H_i(T) \cdot P_i)$$
   Generating visual effervescence (Niagara bubbling) and sealed vessel pressurization $P_{headspace} = P_{initial} + \frac{n_{gas} R T}{V_{headspace}}$.

### 4. Immutable 250,000+ Chemical Substance Database (`FChemicalDatabase`)
- **Binary Flat Record Layout (`FPackedChemicalRecord`)**: Each compound is stored as an immutable 192-byte flat struct:
  - Canonical InChIKey 64-bit hash (Primary key for $O(1)$ lookup).
  - Packed CAS registry integer, Hill formula string index, IUPAC name string index.
  - 7-parameter Shomate heat capacity coefficients ($A, B, C, D, E, F, G$).
  - Standard thermodynamic constants: $\Delta H^\circ_f$, $\Delta G^\circ_f$, $S^\circ$, $T_b$, $T_m$, $\Delta H_{vap}$, $T_c$, $P_c$.
  - Descriptors: $pK_a$ array (up to 4 dissociation constants), Mayr parameters ($E, N, s_N$), density polynomial, viscosity coefficients, dielectric constant, GHS hazard bitmask.
- **Memory-Mapped Storage**: The 250k compound catalog (~48 MB uncompressed) is packaged as a contiguous binary asset (`ChemicalDatabase.bin`) memory-mapped at engine startup (`FPlatformFileManager::Get().GetPlatformFile().OpenRead`). String literals reside in a shared string table. Lookup time is $< 0.02\,\text{ms}$ with zero runtime heap allocation.

### 5. Asynchronous Decoupled AI Spectral Bridge (`FChemLLMBridge`)
When a synthetic pathway or molecule lacks empirical parameters in the database, the engine resolves constants through a 4-tier fallback hierarchy:
- **Tier 1 (Local Group Contribution)**: Benson group increments and Joback method estimate $\Delta H^\circ_f$, $C_p$, and rate constants locally in $< 0.5\,\text{ms}$.
- **Tier 2 (Structural Analogue Transfer)**: Morgan fingerprint / Tanimoto similarity search ($\ge 0.85$ match) extracts nearest reaction parameters from the local catalog.
- **Tier 3 (AI Bridge Inference)**: Asynchronous non-blocking worker thread dispatches an IPC HTTP request to local ChemLLM-7B (running via Ollama or local LLM server). Results return via thread-safe queue.
- **Tier 4 (Conservative Default)**: Safe baseline parameters ($A = 10^{13}\,\text{s}^{-1}$, $E_a = 80\,\text{kJ/mol}$) with uncertainty warning flags.
- **Physical Hallucination Filter**: Intercepts and rejects AI predictions violating physical bounds (e.g., negative activation energies $E_a < 0$, NMR shifts outside $-5\text{ to }25\,\text{ppm}$, stoichiometric mass creation).

### 6. GPU Compute Dispatch for Non-Stiff Ambient Chemistry
- **Scope**: Used strictly for massive, non-stiff ambient reactions (open-world chemical spills, groundwater dispersion pools, and thousands of background ambient containers). Stiff multi-step vessel reactions remain on the CPU under CVODE BDF / LSODA.
- **HLSL Compute Shader (`LabcraftAmbientKinetics.usf`)**: Dispatched via Unreal Engine Render Graph (RDG) using structured buffers (`TStructuredBuffer<FAmbientReactionVoxel>`).
- **Determinism**: Fixed 10 ms integration ticks, integer molar representations for intermediate sums, and seeded PRNG ensure 100% frame-exact repeatability across client and server.
- **CPU Fallback**: If GPU allocation fails or VRAM reaches threshold, the engine halves dispatch batch size or transfers seamlessly to CPU multithreaded SIMD workers without crashing.

### 7. Deterministic Reaction Quality ($Q$) & Skill Experience Calculation
Upon reaction workup, quality $Q \in [0, 100]$ is computed:
$$Q = 0.40 Y + 0.30 P + 0.15 S + 0.10 N + 0.05 E$$
- $Y$: Isolated chemical yield percentage ($0 - 100\%$).
- $P$: Chemical purity of target compound ($0 - 100\%$).
- $S$: Procedural safety score (penalized by temperature runaway spikes, toxic vapor leaks, and PPE violations).
- $N$: Synthetic novelty factor (first-time execution bonus).
- $E$: Handling precision (accuracy of volumetric delivery, temperature regulation, and joint assembly).
- **Skill Experience Award**:
  $$X_{raw} = \lfloor A \cdot (Q / 100) \cdot D \cdot F_n \cdot V \rfloor$$
  where $A$ is the tier constant, $D$ reaction difficulty ($1.0 - 5.0$), $F_n$ discipline frequency, and $V$ economic value.

### Architecture Diagram

```text
┌────────────────────────────────────────────────────────────────────────┐
│ Unreal Engine Game Thread (UWorldSubsystem / 100 Hz Substep Loop)      │
│  UReactionEngineSubsystem::Tick(DeltaTime)                             │
│    ├── While (Accumulator >= 0.01s):                                   │
└───────────────────────────────────┬────────────────────────────────────┘
                                    │
                                    ▼
┌────────────────────────────────────────────────────────────────────────┐
│ Pure C++ Core (LabcraftReactionEngine — No UObjects, Zero Malloc)       │
│                                                                        │
│  ┌──────────────────────────────────────────────────────────────────┐  │
│  │ FThermalBoundaryNetwork::StepThermal(dt = 0.01s)                 │  │
│  │   Node 1 (Fluid) <-> Node 2 (Glass Wall) <-> Node 3 (Ambient)    │  │
│  │   Check |dT_glass/dt| > 50 °C/s -> OnThermalShockFracture        │  │
│  │   Check P_ext - P_int > P_crit   -> OnVacuumImplosion            │  │
│  └──────────────────────────────────┬───────────────────────────────┘  │
│                                     │ Updates Temperature T(t)         │
│                                     ▼                                  │
│  ┌──────────────────────────────────────────────────────────────────┐  │
│  │ FThermodynamicEngine::UpdateEquilibria(T, Mixture)               │  │
│  │   - Van 't Hoff: ln(K(T)/K0) = -dH/R * (1/T - 1/T0)              │  │
│  │   - Pitzer Electrolyte Activity: gamma_pm(I)                     │  │
│  │   - UNIFAC-Dortmund VLE: Bubble Point & Azeotropic Partitioning  │  │
│  └──────────────────────────────────┬───────────────────────────────┘  │
│                                     │ Drives Species Flux              │
│                                     ▼                                  │
│  ┌──────────────────────────────────────────────────────────────────┐  │
│  │ FSandboxReactivityEngine::EvaluateInstantaneous(Mixture)          │  │
│  │   - Brønsted pKa Matrix: Proton Transfer & Neutralization Heat   │  │
│  │   - Mayr-Patz Coupling: log10(k) = sN(N + E)                     │  │
│  │   - Solubility Product Ksp: Crystalline Precipitation Nucleation │  │
│  │   - Henry's Law Degassing: dn_gas/dt = k * A * (c - H * P)       │  │
│  └──────────────────────────────────┬───────────────────────────────┘  │
│                                     │ Reads Physical Records           │
│                                     ▼                                  │
│  ┌──────────────────────────────────────────────────────────────────┐  │
│  │ FChemicalDatabase (Memory-Mapped 250,000+ Compounds)             │  │
│  │   - InChIKey 64-bit Hash Lookup (< 0.02 ms)                      │  │
│  │   - Shomate Heat Capacity & Formation Thermodynamic Constants    │  │
│  └──────────────────────────────────────────────────────────────────┘  │
└───────────────────────────────────┬────────────────────────────────────┘
                                    │
       ┌────────────────────────────┴───────────────────────────┐
       ▼                                                        ▼
┌──────────────────────────────────────┐  ┌──────────────────────────────┐
│ FChemLLMBridge (Async Worker Thread) │  │ GPU RDG Compute Pipeline     │
│  - Tier 1: Benson / Joback Group     │  │  - LabcraftAmbientKinetics   │
│  - Tier 2: Tanimoto Analogue Search  │  │  - Non-stiff Spills & VLE    │
│  - Tier 3: ChemLLM-7B via Ollama IPC │  │  - Deterministic 10ms Ticks  │
│  - Hallucination Physical Filter     │  │  - CPU SIMD Fallback on OOM  │
└──────────────────────────────────────┘  └──────────────────────────────┘
```

### Key Interfaces

```cpp
#pragma once

#include "CoreMinimal.h"
#include "Kinetics/KineticSolverTypes.h"

// 64-bit InChIKey hash identifier
using FChemicalID = uint64;

struct LABCRAFTREACTIONENGINE_API FPackedChemicalRecord
{
    FChemicalID InChIKeyHash;
    int32 CASNumber;
    float MolecularWeight;
    float DeltaHf298;        // kJ/mol
    float DeltaGf298;        // kJ/mol
    float S298;              // J/(mol*K)
    float ShomateA, ShomateB, ShomateC, ShomateD, ShomateE, ShomateF, ShomateG;
    float NormalBoilingPointK;
    float NormalMeltingPointK;
    float CriticalTempK;
    float CriticalPressureBar;
    float MayrE;
    float MayrN;
    float MayrSN;
    float PkaValues[4];
    uint32 GHSHazardMask;
};

class LABCRAFTREACTIONENGINE_API FChemicalDatabase
{
public:
    static FChemicalDatabase& Get();

    bool Initialize(const FString& BinaryDatabasePath);
    const FPackedChemicalRecord* FindCompound(FChemicalID Hash) const;
    const FPackedChemicalRecord* FindCompoundByCAS(int32 CASNumber) const;
    TArray<FChemicalID> SearchStructuralAnalogues(const FString& TargetSMILES, float MinSimilarity = 0.85f) const;

private:
    TMap<FChemicalID, uint32> RecordIndexMap;
    const FPackedChemicalRecord* MappedRecords = nullptr;
    int64 TotalRecordCount = 0;
};

class LABCRAFTREACTIONENGINE_API FThermalBoundaryNetwork
{
public:
    void StepThermalNetwork(
        double DeltaTime,
        double ReactionEnthalpyWatts,
        double VesselWallConductivity,
        double VesselThicknessMeters,
        double ContactAreaM2,
        double AmbientTempK,
        double InternalPressureBar,
        double ExternalPressureBar,
        double& InOutFluidTempK,
        double& InOutGlassTempK,
        bool& OutThermalShock,
        bool& OutVacuumImplosion);

    static double ComputeCriticalBucklingPressure(
        double YoungsModulusPa,
        double PoissonsRatio,
        double WallThicknessM,
        double VesselRadiusM);
};

class LABCRAFTREACTIONENGINE_API FThermodynamicEngine
{
public:
    static double CalculateEquilibriumConstant(
        double DeltaH0,
        double DeltaG0,
        double TemperatureK);

    static double CalculateDebyeHuckelActivity(
        double IonicStrength,
        int32 IonChargeZ);

    static void CalculateUNIFACBubblePoint(
        const TArray<FChemicalID>& ComponentIDs,
        const TArray<double>& LiquidMoleFractions,
        double SystemPressureBar,
        double& OutBubblePointK,
        TArray<double>& OutVaporMoleFractions);
};

class LABCRAFTREACTIONENGINE_API FSandboxReactivityEngine
{
public:
    static void ResolveInstantaneousAcidBase(
        FChemicalMixture& Mixture,
        double& OutHeatGeneratedJoules);

    static double CalculateMayrCouplingRate(
        double ElectrophilicityE,
        double NucleophilicityN,
        double NucleophileSlopeSN,
        double TemperatureK);

    static void ResolveLatticePrecipitation(
        FChemicalMixture& Mixture,
        TArray<FPrecipitatedSolid>& OutPrecipitates);

    static void ResolveHenryDegassing(
        FChemicalMixture& Mixture,
        double HeadspaceVolumeLiters,
        double DeltaTime,
        double& InOutHeadspacePressureBar,
        TArray<FEvolvedGas>& OutGases);
};

struct FReactionQualityBreakdown
{
    double YieldPercent;
    double PurityPercent;
    double SafetyScore;
    double NoveltyScore;
    double HandlingPrecision;
    double CompositeQualityQ;
    int64 RawExperienceAwarded;
};

class LABCRAFTREACTIONENGINE_API FReactionQualityEvaluator
{
public:
    static FReactionQualityBreakdown EvaluateReactionOutcome(
        double YieldPercent,
        double PurityPercent,
        double SafetyScore,
        double NoveltyScore,
        double HandlingScore,
        double DifficultyD,
        double DisciplineFrequencyFn,
        double EconomicValueV);
};
```

### Implementation Guidelines
- **Zero Allocations During Ticks**: Programmers must never allocate dynamic heap memory (`new`, `FMemory::Malloc`, dynamic resizing of arrays) within `FThermalBoundaryNetwork::StepThermalNetwork` or `FSandboxReactivityEngine`.
- **Decoupled AI Inference**: Direct HTTP or socket calls to ChemLLM-7B must never be executed on the game thread. All external AI calls must route through `FChemLLMBridge` worker threads.
- **Physical Hallucination Interception**: All AI-predicted values must pass through empirical boundary validators before acceptance into the kinetic solver.
- **Strict InChIKey Indexing**: Compound lookups must use canonical 64-bit InChIKey hashes. String-based SMILES matching is strictly prohibited inside the 100 Hz simulation loop.
- **Double Precision Internal Calculations**: All molar quantities, enthalpies, equilibrium constants, and temperatures must remain in 64-bit `double` precision.
- **Deterministic Checksums**: Network synchronization must use 60-frame rolling checksums over the discrete molar mixture arrays to guarantee deterministic playback.

## Alternatives Considered

### Alternative 1: Static Scripted Recipe Trees (Traditional Crafting System)
- **Description**: Model reactions as static recipes where predefined inputs produce predefined outputs after a fixed timer (e.g., $A + B \rightarrow C$ in 10 seconds).
- **Pros**: Trivial to implement, zero CPU thermodynamic overhead, predictable game balance.
- **Cons**: Destroys player experimental agency; impossible to represent partial yields, side-reactions, thermal runaway, azeotropic distillation, or genuine chemistry education.
- **Rejection Reason**: Completely contradicts the core Labcraft design pillar of authentic, unscripted first-principles chemistry simulation.

### Alternative 2: Synchronous Game-Thread LLM Integration
- **Description**: Invoke ChemLLM-7B directly on the Unreal game thread when an uncatalogued mixture is combined, pausing execution until the model outputs reaction stoichiometry.
- **Pros**: Immediate generative reactivity without fallback hierarchies.
- **Cons**: LLM inference times range from 500 ms to 5,000 ms, causing catastrophic frame freezing and complete loss of real-time responsiveness.
- **Rejection Reason**: Violates the 60 FPS (16.6 ms) frame budget mandate.

### Alternative 3: Relational SQL Database (SQLite Queries on Game Thread)
- **Description**: Store the 250,000+ compounds in an embedded SQLite database queried via SQL text strings during runtime.
- **Pros**: Standard relational tooling, rich query flexibility.
- **Cons**: SQL query parsing, string allocations, and disk I/O introduce 1 - 5 ms latencies per lookup; heavy memory fragmentation and GC thrashing.
- **Rejection Reason**: Incompatible with the 100 Hz fixed substepping loop requirement of $< 0.05\,\text{ms}$ per lookup.

### Alternative 4: Monolithic Single-Temperature Reactor Assumption
- **Description**: Assume the entire apparatus and liquid exist at an identical, uniform temperature ($T_{fluid} = T_{vessel} = T_{ambient}$).
- **Pros**: Eliminates thermal boundary differential equations.
- **Cons**: Eliminates heating mantle delay, thermal shock fracturing, cooling jacket efficiency drops, reflux condensation barriers, and boiling point gradients.
- **Rejection Reason**: Destroys the physical realism of laboratory glassware handling and safety gameplay.

## Consequences

### Positive
- **Authentic Physical Chemistry**: Enables true unscripted chemical experimentation, non-ideal azeotropes, and thermal shock dynamics.
- **High Performance**: Memory-mapped flat binary data structures achieve sub-microsecond compound lookups and deterministic 100 Hz integration.
- **Rock-Solid Stability**: 4-tier fallback hierarchy ensures the game never crashes or freezes when encountering unprecedented chemical combinations.
- **Scalable World Simulation**: GPU compute pipeline allows simulating thousands of open-world environmental spills and ambient containers simultaneously.

### Negative
- **Implementation Complexity**: Requires rigorous mathematical formulation of non-ideal thermodynamics and robust numerical solvers.
- **Data Curation Overhead**: Compiling and validating 250,000+ compound records requires automated ingestion scripts and data sanity pipelines.

## Risks

| Risk | Mitigation |
|------|------------|
| **Stiff Thermal-Fluid Divergence** | Numerical stiffness in coupled thermal-fluid equations during violent exotherms is clamped with maximum temperature step delta limits ($|dT_{max}| \le 20\,\text{K}$ per 0.01 s substep). |
| **AI Bridge Hallucination** | Hard-coded empirical physical filters intercept and discard unphysical AI predictions ($E_a < 0$, mass creation, impossible oxidation states), reverting safely to Tier 1/2 heuristics. |
| **GPU Memory Pressure on Low-End Hardware** | Compute shader batch size dynamically throttles down, or completely shifts ambient reaction voxels to CPU SIMD worker threads if VRAM allocation exceeds budget. |
| **Database Binary Corruption** | The binary compound catalog includes a SHA-256 header checksum verified upon engine initialization; fallback to read-only backup PAK file on mismatch. |

## GDD Requirements Addressed

| GDD System | Requirement | How This ADR Addresses It |
|------------|-------------|--------------------------|
| `reaction-engine.md` | §3.2 Thermodynamic & Activity Models (`TR-reaction-004`) | Implements Van 't Hoff equilibrium shifting, Debye-Hückel / Pitzer non-ideal electrolyte activities, and UNIFAC-Dortmund VLE. |
| `reaction-engine.md` | §3.3 3-Node Thermal Model (`TR-reaction-005`) | Defines 3-node thermal boundary network ($T_{fluid} \leftrightarrow T_{glass} \leftrightarrow T_{env}$), thermal shock threshold ($> 50\,^\circ\text{C/s}$), and critical vacuum buckling pressure. |
| `reaction-engine.md` | §3.4 Reaction Quality & Skill Rewards (`TR-reaction-006`) | Implements deterministic $Q$ quality scoring ($Q = 0.40Y + 0.30P + 0.15S + 0.10N + 0.05E$) and $X_{raw}$ skill XP formula. |
| `reaction-engine.md` | §3.5 AI Bridge & Prediction Fallback Hierarchy (`TR-reaction-007`) | Implements 4-tier fallback hierarchy (Group Contribution $\rightarrow$ Analogue $\rightarrow$ ChemLLM $\rightarrow$ Conservative Default) with physical sanity filters. |
| `reaction-engine.md` | §3.6 GPU Compute Acceleration & Determinism (`TR-reaction-008`) | Realizes HLSL compute shader dispatch for massive ambient systems with 10 ms ticks, 60-frame checksums, and CPU SIMD fallback. |
| `reaction-engine.md` | §3.7 250,000+ Chemical Substance Database (`TR-reaction-009`) | Architects packed binary 192-byte record layout, memory-mapped storage, and 64-bit InChIKey hash lookup. |
| `reaction-engine.md` | §3.8 Unscripted Sandbox Reactivity Engine (`TR-reaction-010`) | Defines Brønsted $pK_a$ proton exchange, Mayr-Patz coupling ($\log_{10} k = s_N(N+E)$), $K_{sp}$ lattice precipitation, and Henry's law degassing. |

## Performance Implications
- **CPU**: ~0.4 ms per 100 Hz tick for thermodynamic and thermal boundary stepping across 50 active reaction networks. Memory-mapped compound lookups take $< 0.02\,\text{ms}$.
- **Memory**: Static memory footprint of ~48 MB for the entire 250,000+ compound database memory-mapped from disk. Scratch buffers consume $< 2\,\text{MB}$.
- **Load Time**: < 100 ms to memory-map the binary database on level startup; zero per-level initialization stalls.
- **Network**: Zero replication overhead for internal intermediate states; only converged thermodynamic telemetry and discrete events replicate across server-client boundaries.

## Migration Plan
1. Refactor `Source/LabcraftReactionEngine/Public/Database/ChemicalDatabase.h` to use `FPackedChemicalRecord` and memory-mapped binary storage.
2. Integrate `FThermodynamicEngine` and `FThermalBoundaryNetwork` into the `UReactionEngineSubsystem` 100 Hz substepping loop alongside `FKineticIntegrator`.
3. Implement `FSandboxReactivityEngine` for dynamic $pK_a$, Mayr-Patz, $K_{sp}$, and Henry's law evaluation.
4. Establish `FChemLLMBridge` worker thread infrastructure with local Ollama IPC endpoint.
5. Add unit and automation tests in `Tests/Unit/ReactionEngine/` validating Van 't Hoff shifting, azeotropic VLE, thermal shock detection, and compound database lookups.

## Validation Criteria
- **Mass and Energy Conservation**: Thermal and mass transport across 10,000 integration steps conserves total energy within $10^{-5}$ relative tolerance.
- **Thermodynamic Shifting Accuracy**: Equilibrium constants match experimental literature values across 273 K - 450 K within 1.0% error.
- **Thermal Shock Triggering**: Exposing glassware at 200 °C to a 10 °C water bath reliably triggers `OnThermalShockFracture` within 0.1 s.
- **Database Lookup Benchmark**: Random sampling of 10,000 compounds from the 250k catalog completes in $< 50\,\text{ms}$ total (< $0.005\,\text{ms}$ per lookup).
- **AI Bridge Asynchrony**: Simulating an unknown reaction with ChemLLM inference produces zero frame drops on the game thread.

## Related
- **Depends On**: `docs/architecture/adr-0001-pure-cpp-kinetic-solver.md`
- **Related ADRs**: `docs/architecture/adr-0002-astm-glassware-joint-dag.md`, `docs/architecture/adr-0003-dual-resource-inventory-molar-accounting.md`, `docs/architecture/adr-0004-borosilicate-optical-meniscus-shading.md`
- **Design Specifications**: `design/gdd/reaction-engine.md`, `design/gdd/world-chemistry.md`
