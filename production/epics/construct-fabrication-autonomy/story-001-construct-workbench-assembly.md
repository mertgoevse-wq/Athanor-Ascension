# Story 009-1: Multi-Stage Construct Workbench Assembly Suite

> **Epic**: [construct-fabrication-autonomy](EPIC.md)  
> **Type**: Logic  
> **Status**: Complete  
> **Estimate**: 3.0 days  
> **Requirement**: `TR-construct-005` (from `design/PRD.md` §4.2)  
> **ADR Governing Implementation**: [ADR-0013](../../docs/architecture/adr-0013-construct-workbench-fabrication-and-dual-autonomy-ai.md) (Accepted)  
> **ADR Decision Summary**: Multi-stage laboratory workstation assembly suite (`ALabWorkstationActor`, `UConstructFabricationSubsystem`). Executes a 4-stage assembly DAG (Chemical Substrates, Structural Chassis, Anima Infusion, Spectrophotometric Calibration) with strict component validation and rollback safety.  
> **ADR Version**: 2026-11-19  
> **Manifest Version**: 2026-11-19  
> **Control Manifest Rules**: Feature Layer Rules  
> **Engine**: Unreal Engine 5.4.4  
> **Risk**: LOW  
> **Engine Notes**: Pure C++ assembly state machine decoupled from physics meshes. Headless test validation under `-nullrhi`.  

---

## Context

Fabricating advanced alchemical companions requires authentic laboratory synthesis rather than instant summoning. Players synthesize organic polymer conductors, fashion precision ASTM ground-glass chassis, infuse distilled Elemental Primes, and calibrate optical resonance on an advanced laboratory workstation (`ALabWorkstationActor`).

---

## Acceptance Criteria

1. **4-Stage Assembly DAG**: Progresses deterministically through stages:
   - `Stage 1: Chemical Substrates`: Validates organic polymer matrix (PEDOT:PSS), piezoelectric quartz resonator, and MOF framework.
   - `Stage 2: Structural Chassis`: Validates ASTM standard ground-glass jointed chassis (24/40 taper) and PTFE solenoid valves.
   - `Stage 3: Anima Matrix Infusion`: Mounts sealed Anima Matrix Flask containing distilled Elemental Primes.
   - `Stage 4: Optical Calibration`: Verifies spectrophotometric resonance ($R_A \ge 0.85$) and hermetic seal pressure.
2. **Rollback & Abort Safety**: Players can cancel an incomplete assembly at any stage without component duplication or state corruption.
3. **Quality & Efficiency Scaling**: Output construct stats (speed, hazard capacity, resonance) scale proportionally with input component purity:
   $$Q_{\text{construct}} = \frac{1}{4} \sum_{i=1}^{4} Q_i$$
4. **Headless Verification**: Logic implemented in pure C++ `FConstructAssemblyPipeline` and verified with automated unit tests under `-nullrhi`.

---

## QA Test Cases

### Test 1: `FConstructFourStageAssemblySuccessTest` (Automated Unit Test)
- **Given**: Valid chemical substrates (PEDOT:PSS, Quartz, MOF), ASTM 24/40 chassis, Anima Matrix flask, and spectrophotometric alignment $R_A = 0.92$.
- **When**: Advancing step-by-step through the 4-stage assembly DAG.
- **Then**: Assembly completes successfully, producing a valid construct specification with $Q_{\text{construct}} \ge 0.85$.

### Test 2: `FConstructAssemblyRollbackSafetyTest` (Automated Unit Test)
- **Given**: Assembly in progress at Stage 2 (Chassis assembled).
- **When**: Player aborts fabrication session.
- **Then**: Workstation resets to `Unstarted`, reusable structural components are recovered, and no orphaned actor or memory leak occurs.

---

## Dependencies

- Code: `Source/Labcraft/Public/Constructs/ConstructFabricationTypes.h`
- Code: `Source/Labcraft/Public/Constructs/ConstructFabricationSubsystem.h`
- Test: `Source/Labcraft/Private/Tests/ConstructFabricationTest.cpp`
