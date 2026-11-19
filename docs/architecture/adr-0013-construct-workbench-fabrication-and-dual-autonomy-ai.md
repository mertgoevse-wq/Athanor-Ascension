# ADR-0013: Construct Multi-Stage Workbench Fabrication, Dual-Autonomy AI Perception & Production Packaging

## Status
Accepted

## Date
2026-11-19

## Last Verified
2026-11-19

## Decision Makers
- Technical Director (AI Autonomy & Packaging Pipelines)
- Lead Programmer (C++ Subsystems & Workbench Assembly DAG)
- AI Programmer (Perception Scanning, Environmental Triage & Command Precedence)
- DevOps Engineer (UE 5.4 Standalone Packaging, PSO Caching & Automation Runner)

## Summary
Establishes the technical architecture for **Sprint 009: Construct Workbench Fabrication, Dual-Autonomy AI & Production Packaging** in Unreal Engine 5.4.4 (`++UE5+Release-5.4-CL-35576357`). Fulfills core requirements elicited in PRD §4:
1. **Multi-Stage Construct Workbench Assembly Suite** (`ALabWorkstationActor`, `UConstructFabricationSubsystem`): Implements an authentic 4-stage assembly Directed Acyclic Graph (DAG) requiring chemical substrate synthesis (conductive polymers, piezo crystals, MOFs), ASTM ground-glass structural chassis fitting, Anima Matrix infusion, and spectrophotometric resonance calibration with rollback validation.
2. **Dual-Autonomy AI Perception & Triage Engine** (`UConstructBehaviorComponent`): Provides companion constructs with a 15-meter environmental hazard perception scanner. Implements deterministic triage prioritizing corrosive spills, runaway exotherms, toxic vapor clouds, and broken glass, while enforcing strict tactical override by the player's radial command wheel (`Follow`, `Hold`, `Assist`, `Transport`, `Dissolve`).
3. **Production Packaging & Automation Verification Pipeline**: Establishes a headless Unreal Engine packaging automation workflow (`BuildCookRun` with `-nullrhi`), PSO shader cache warm-up, and automated regression execution of all 199+ test suites.

## Engine Compatibility

| Field | Value |
|---|---|
| **Engine** | Unreal Engine 5.4.4 (target) / 5.8 (reference) |
| **Domain** | Gameplay Framework / AI Perception / Workstation Interaction / Packaging Automation |
| **Layer** | Feature & Pipeline |
| **Knowledge Risk** | LOW |
| **References Consulted** | `design/PRD.md` §4, `design/gdd/spagyric-summoning-auxiliary-systems.md`, `design/gdd/safety-accidents.md`, `docs/architecture/adr-0008-spagyric-anima-summoning-auxiliary-system.md`, `docs/architecture/adr-0011-niagara-vfx-spectral-dissolution-metasound.md` |
| **Post-Cutoff APIs Avoided** | Hardcoded AI tick loops, non-deterministic physics constraints, editor-only asset cooking pathways in runtime code |
| **Verification Required** | 4-stage fabrication DAG state transitions, hazard priority sorting, player command wheel preemptive overrides, and headless packaging execution |

## ADR Dependencies

| Field | Value |
|---|---|
| **Depends On** | ADR-0001 (Pure C++ Kinetic Solver), ADR-0002 (ASTM Glassware Assembly), ADR-0003 (Inventory Molar Accounting), ADR-0008 (Spagyric Anima Summoning), ADR-0011 (Niagara VFX & MetaSound Acoustics) |
| **Enables** | Epic: `construct-fabrication-autonomy`, Sprint 009 (Stories 009-1, 009-2, 009-3) |
| **Blocks** | None (Accepted) |
| **Ordering Note** | Connects laboratory apparatus assembly, AI companion behavior, and engine packaging into a unified production pipeline |

## Context

### Problem Statement
In PRD §4 and recent design elicitation, players requested that companion constructs be both deeply authentic in their creation—built out of real laboratory glassware, chemical substrates, and spagyric matrices—and capable of operating with dual autonomy: autonomously identifying and remediating lab hazards (chemical spills, runaway exotherms, toxic gases, shattered glass) while yielding immediately to explicit tactical player commands via the radial wheel. Additionally, to prepare the game for external QA and production distribution, the project requires an automated headless client packaging pipeline with PSO cache pre-warming.

### Technical Constraints
1. **Assembly DAG Integrity**: Construct fabrication involves 4 distinct disciplines (polymers/materials, glassblowing/chassis, spagyrics, and optical calibration). Component mismatch or chemical instability during assembly must be detected, with safe rollback mechanisms that avoid resource duplication or state corruption.
2. **AI Perception Efficiency & Triage Order**: A companion scanning a 15m radius for multiple simultaneous hazards (e.g., acid spill on floor, overheating reflux condenser, chlorine plume) must deterministically prioritize threats using an exact severity metric ($P_{\text{threat}} = \text{Severity} \times (1.0 / \text{Distance})$) without bogging down the GameThread.
3. **Tactical Precedence**: When a player gives a radial wheel command (`Hold Position`, `Follow`, `Quench Reaction`), the construct must immediately abort autonomous ambient triage and execute the player's order without delay or thrashing.
4. **Headless Packaging & Test Gating**: The packaging build script must execute under `-nullrhi` in continuous integration, compile standalone binaries, package pak/utoc chunks, and pass the full suite of automation tests.

## Decision

### 1. Multi-Stage Construct Workbench Assembly Suite (`ALabWorkstationActor`, `UConstructFabricationSubsystem`)
Implement a 4-stage fabrication state machine represented by pure C++ struct `FConstructAssemblyPipeline`:
- **Stage 1: Chemical Substrate Synthesis**: Requires conductive polymer matrix (PEDOT:PSS or polyaniline), piezoelectric quartz resonator, and MOF framework.
- **Stage 2: Structural Apparatus Chassis Assembly**: Requires ASTM standard ground-glass jointed chassis (24/40 taper), PTFE solenoid valves, and 316 stainless-steel frame.
- **Stage 3: Spagyric Anima Infusion**: Integrates sealed Anima Matrix Flask containing one or more Elemental Primes distilled via `USpagyricSummoningSubsystem`.
- **Stage 4: Spectrophotometric Alignment & Calibration**: Calibrates optical resonance ($R_A \ge 0.85$) and tests pneumatic seal integrity before final activation.

```cpp
UENUM(BlueprintType)
enum class EConstructFabricationStage : uint8
{
    Unstarted,
    SubstrateSynthesis,
    ChassisAssembly,
    AnimaInfusion,
    OpticalCalibration,
    Completed,
    FailedAborted
};

struct FConstructAssemblyRequirement
{
    FName ComponentId;
    float RequiredQuality;
    bool bConsumedInAssembly;
};
```

### 2. Dual-Autonomy AI Perception & Triage Engine (`UConstructBehaviorComponent`)
Implement `UConstructBehaviorComponent` managing autonomous companion behavior:
- **Perception Radius**: 15.0 meters spherical scan around construct location.
- **Hazard Classes**:
  - `EHazardCategory::CorrosiveSpill` (floor acid/base pools) $\to$ Deploy neutralizing agent (Bicarbonate/Citric Acid).
  - `EHazardCategory::ThermalRunaway` (exothermic reaction vessel $> 120^\circ\text{C}$) $\to$ Apply ice bath or coolant jacket.
  - `EHazardCategory::ToxicPlume` (airborne gas/vapor plume) $\to$ Activate internal scrubbing canister.
  - `EHazardCategory::BrokenGlass` (shattered apparatus sharps) $\to$ Sweep and secure debris into waste container.
- **Precedence Arbiter**:
  - `EConstructControlMode::AutonomousAssist`: Evaluates environmental threats and executes highest priority triage.
  - `EConstructControlMode::TacticalCommand`: Player command wheel order strictly overrides autonomous triage until released or completed.

### 3. Production Packaging & Headless Verification Pipeline
Establish a standalone packaging configuration and automation test runner:
- Scripted execution of Unreal Engine `RunUAT.bat BuildCookRun` targeting `Win64` with `-nullrhi`, `-cook`, `-stage`, and `-pak`.
- Automated execution of all project tests via `UnrealEditor-Cmd.exe Labcraft.uproject -ExecCmds="Automation RunTest Labcraft;Quit" -nullrhi -unattended -NoPause`.
- Pipeline gates: 100% pass rate across all 199+ automated unit and integration tests.

## Consequences

### Positive
- Players experience deeply authentic, step-by-step scientific crafting of laboratory companions instead of trivial instant spawning.
- Companions act as meaningful laboratory assistants that mitigate accidents and maintain safety protocols.
- Command wheel priority guarantees responsive, reliable player control during tactical scenarios.
- Standalone packaging automation validates engine stability and prepares the project for distribution.

### Negative / Trade-offs
- Multi-stage assembly requires players to coordinate multiple laboratory disciplines (materials, glassware, spagyrics).
- AI perception sweeps require spatial spatial-hashing or bounded actor iteration to avoid overhead in dense labs.

## GDD Requirements Addressed

| Requirement ID | Description |
|---|---|
| `TR-construct-005` | PRD §4.2 Multi-Stage Chemical Substrate Synthesis & Structural Apparatus Chassis Assembly |
| `TR-construct-006` | PRD §4.1 Dual-Autonomy Laboratory Perception & Emergency Hazard Remediation |
| `TR-construct-007` | PRD §3.1 Standalone Client Packaging & Headless Automation Test Suite Gating |
