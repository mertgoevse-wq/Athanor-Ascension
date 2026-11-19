# Epic: Construct Fabrication & Dual-Autonomy AI — Workbench Synthesis, Environmental Remediation & Packaging

> **Epic ID**: `construct-fabrication-autonomy`  
> **Status**: Complete  
> **Sprint Allocation**: Sprint 009  
> **Layer**: Feature & Pipeline  
> **Architecture Module**: `Labcraft`  
> **Dependencies**: `reaction-engine`, `glassware-physics`, `inventory-system`, `spagyric-summoning`, `safety-accidents`, `constructs-vfx-audio`  

---

## 1. Executive Summary

This epic delivers the authentic multi-stage physical and chemical fabrication of companion constructs and their dual-autonomy artificial intelligence, along with automated standalone production packaging. Players manufacture alchemical constructs through a 4-stage Directed Acyclic Graph (DAG) involving chemical substrate synthesis (conductive polymers, piezoelectric crystals, MOFs), structural apparatus assembly with ASTM jointed glassware and PTFE valves, Anima Matrix infusion from distilled Elemental Primes, and optical calibration at an advanced laboratory workstation (`ALabWorkstationActor`). In the field, companion constructs possess dual autonomy: autonomous ambient perception scanning a 15-meter radius for chemical spills, runaway exotherms, toxic clouds, and broken glass to execute rapid triage and remediation, while strictly yielding to player tactical commands via the radial wheel. Finally, this epic establishes the project's standalone client packaging workflow and automated regression test verification under headless Unreal Engine 5.4.

---

## 2. Governing ADRs

| ADR | Title | Layer | Status | Impact on Epic |
|---|---|---|---|---|
| [ADR-0013](../../docs/architecture/adr-0013-construct-workbench-fabrication-and-dual-autonomy-ai.md) | Construct Multi-Stage Workbench Fabrication, Dual-Autonomy AI Perception & Production Packaging | Feature & Pipeline | **Accepted** | Primary architecture governing the 4-stage assembly DAG, AI perception triage, tactical command preemption, and headless packaging |
| [ADR-0008](../../docs/architecture/adr-0008-spagyric-anima-summoning-auxiliary-system.md) | Spagyric Anima Summoning & Auxiliary Construct Architecture | Core | Accepted | Provides the Five Elemental Primes and Anima Matrix synthesis foundations |
| [ADR-0002](../../docs/architecture/adr-0002-astm-glassware-assembly-and-fluid-network.md) | ASTM Standard Glassware Apparatus Network & Fluid Dynamics | Core | Accepted | Provides ASTM 24/40 taper joint definitions, structural glass chassis rules, and pressure sealing |
| [ADR-0005](../../docs/architecture/adr-0005-safety-accidents-and-hazards.md) | Laboratory Safety, Accident Simulation & Hazard Dynamics | Feature | Accepted | Provides hazard pool actors (corrosives, exotherms, vapor clouds) scanned by the AI perception engine |
| [ADR-0011](../../docs/architecture/adr-0011-niagara-vfx-spectral-dissolution-metasound.md) | Niagara GPU Particles, Spectral Thin-Film Shaders & MetaSound Acoustics | Presentation | Accepted | Provides visual assembly cues and auditory feedback during workstation calibration |

---

## 3. GDD Requirements Mapping

| Requirement ID | Description | Source GDD | Story | Governing ADR |
|---|---|---|---|---|
| `TR-construct-005` | Multi-Stage Chemical Substrate Synthesis & Structural Apparatus Chassis Assembly | `design/PRD.md` §4.2 | Story 009-1 | ADR-0013 |
| `TR-construct-006` | Dual-Autonomy Laboratory Perception & Emergency Hazard Remediation | `design/PRD.md` §4.1 | Story 009-2 | ADR-0013 |
| `TR-construct-007` | Standalone Client Packaging & Headless Automation Test Suite Gating | `design/PRD.md` §3.1 | Story 009-3 | ADR-0013 |

---

## 4. Stories

| ID | Title | Layer | Type | Estimate | Status | Governing ADR |
|---|---|---|---|---|---|---|
| **009-1** | [Multi-Stage Construct Workbench Assembly Suite](story-001-construct-workbench-assembly.md) | Feature | Logic | 3.0 days | Complete | ADR-0013 (Accepted) |
| **009-2** | [Dual-Autonomy AI Hazard Perception & Environmental Remediation](story-002-dual-autonomy-hazard-ai.md) | Feature | Logic | 3.0 days | Complete | ADR-0013 (Accepted) |
| **009-3** | [Production Packaging & Headless Automated Test Verification Pipeline](story-003-production-packaging-pipeline.md) | Pipeline | Integration | 2.0 days | Complete | ADR-0013 (Accepted) |

---

## 5. Architectural Hierarchy & Authority Separation

1. **Pure C++ Struct Foundations**: All fabrication stage requirements, hazard perception priority equations, and triage decision logic reside in pure C++ types (`FConstructAssemblyPipeline`, `FConstructHazardScanResult`, `FConstructTriageAction`) decoupled from the engine rendering pipeline for deterministic test execution.
2. **Actor & Subsystem Integration**: `UConstructFabricationSubsystem` manages global recipe validations and assembly sessions; `ALabWorkstationActor` provides physical spatial sockets and player interaction bounds in the 3D laboratory environment.
3. **AI Behavior Precedence**: `UConstructBehaviorComponent` executes perception sweeps and dispatches commands, guaranteeing that tactical radial orders strictly preempt autonomous ambient triage routines.
4. **CI/CD Build Automation**: The packaging pipeline invokes Unreal Engine's `BuildCookRun` automation utility under `-nullrhi` to produce clean standalone client builds with complete test regression validation.
