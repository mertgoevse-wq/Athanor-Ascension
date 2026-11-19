# Story 006-2: Universal Reaction Chamber with Live Kinetics Graphing

> **Epic**: [chembox-sandbox](EPIC.md)  
> **Type**: Integration  
> **Status**: Complete  
> **Estimate**: 2.0 days  
> **Requirement**: `TR-creative-001`, `TR-creative-004`, `TR-creative-006`, `TR-creative-007` (from `design/gdd/creative-mode.md` §3.3, §3.4, §4.2)  
> **ADR Governing Implementation**: [ADR-0010](../../docs/architecture/adr-0010-chembox-sandbox-and-ai-grounding-architecture.md) (Accepted)  
> **ADR Decision Summary**: Non-ticking `AChemBoxReactionChamberActor` hosts unbounded thermodynamic simulation ($0.1\,\text{K} - 20,000\,\text{K}$, $0.01 - 100,000\,\text{bar}$). Delegates Arrhenius/Eyring kinetics to pure C++ `FReactionKineticsSolver` (ADR-0001). God Mode HP clamping implemented via GAS attribute override. Environmental remediation via `UChemBoxRemediationToolComponent`. Real-time kinetics graphing uses `FSlateDrawElement::MakeLines` in `UChemBoxKineticsGraphWidget::SKineticsGraphSlate`.  
> **ADR Version**: 2026-11-19  
> **Manifest Version**: 2026-11-19  
> **Control Manifest Rules**: Feature Layer Rules  
> **Engine**: Unreal Engine 5.4.4  
> **Risk**: MEDIUM  
> **Engine Notes**: Non-ticking actor (`PrimaryActorTick.bCanEverTick = false`). Simulation runs on background thread via `FReactionKineticsSolver::RunAsync`. Slate graph widget renders vector curves at 60 FPS without texture allocation.

---

## Context

The Universal Reaction Chamber is the centerpiece of Creative Mode: a physically authentic reaction vessel where players combine arbitrary reagents, set temperature/pressure without standard safety clamps, and observe real-time concentration-vs-time curves. All reaction kinetics, thermal boundary equations, phase equilibrium, and glassware fracture mechanics remain identical to Story Mode—only the economic, progression, and regulatory constraints are lifted.

Key capabilities:
- **Unbounded Thermodynamics**: Van der Waals equation extrapolation for extreme $T/P$ (up to 20,000 K, 100,000 bar).
- **God Mode**: Player character immune to all chemical, thermal, and shrapnel damage.
- **Instant Remediation**: One-click deletion of all spills, gas clouds, and glass fragments.
- **Real-Time Kinetics Visualization**: Vector-graph rendering of $C_i(t)$ for all species, with scrubbing, log/lin axes, and peak annotations.

---

## Acceptance Criteria

1. **Non-Ticking Spatial Actor**: `AChemBoxReactionChamberActor` is an `AActor` with `PrimaryActorTick.bCanEverTick = false`. All simulation runs on `FReactionKineticsSolver` background thread.
2. **Unconstrained Parameter Input**: Temperature range $0.1\,\text{K} - 20,000\,\text{K}$, Pressure $0.01 - 100,000\,\text{bar}$, arbitrary reactant volumes and concentrations.
3. **Authentic Kinetics Execution**: When reagents are combined, the Arrhenius/Eyring ODE system (`FReactionKineticsSolver::Integrate`) produces rate constants, yields, and purities matching standard engine formulas within $10^{-6}$ relative error.
4. **God Mode Damage Immunity**: With `bGodModeEnabled = true`, player character HP attribute remains at 100.0% regardless of explosions, acid splashes, or toxic gas exposure.
5. **Instant Environmental Remediation**: Invoking `UChemBoxRemediationToolComponent::ClearAllHazards()` deletes all fluid surface actors, gas cloud actors, and Chaos glass fragments within **1 frame**.
6. **Real-Time Slate Kinetics Graph**: `UChemBoxKineticsGraphWidget` renders up to 12 simultaneous species concentration curves at 60 FPS using `FSlateDrawElement::MakeLines`. Supports time scrubbing, logarithmic Y-axis, and peak annotations (max rate, equivalence point).
7. **Glassware Fracture Physics Preserved**: Vessels exceeding overpressure thresholds or thermal shock limits ($|dT/dt| > 50\,^\circ\text{C/s}$) still shatter with Chaos physics fragments and fluid spills.

---

## QA Test Cases

### Test 1: `FReactionChamberUnboundedThermoTest` (Automated Unit Test)
- **Given**: `AChemBoxReactionChamberActor` initialized with `bGodModeEnabled = true`.
- **When**: Setting chamber to $T = 10,000\,\text{K}$, $P = 50,000\,\text{bar}$, adding $\text{H}_2 + \text{Cl}_2$.
- **Then**: Van der Waals pressure calculation matches analytical solution within 0.1%. No parameter clamping occurs.

### Test 2: `FReactionChamberGodModeImmunityTest` (Automated Integration Test)
- **Given**: Creative Mode session, God Mode enabled, player inside chamber.
- **When**: Triggering 2-bar overpressure detonation via runaway reaction.
- **Then**: Player HP remains 100.0%. No contamination tracks applied. No regulatory flags raised.

### Test 3: `FReactionChamberRemediationTest` (Automated Unit Test)
- **Given**: Chamber with 5 fluid spill actors, 3 gas cloud actors, 20 Chaos glass fragments.
- **When**: Calling `ClearAllHazards()`.
- **Then**: All hazard actors destroyed within 1 frame (`GetWorld()->GetTimerManager().IsTimerActive` returns false for all).

### Test 4: `FReactionChamberKineticsGraphTest` (Automated Integration Test)
- **Given**: `SKineticsGraphSlate` with 3 species concentration history buffers (1000 samples each).
- **When**: `OnPaint` executes with linear then logarithmic Y-axis.
- **Then**: `FSlateDrawElement::MakeLines` called 3 times per frame. Frame time < 2 ms. Crosshair interpolation at arbitrary $t$ returns correct concentrations within 1% error.

### Test 5: `FReactionChamberGlasswareFractureTest` (Automated Integration Test)
- **Given**: Borosilicate 3.3 vessel at 298 K, 1 bar.
- **When**: Applying thermal shock $dT/dt = 100\,^\circ\text{C/s}$ via instant 2000 K heat pulse.
- **Then**: `UGlasswareVesselComponent::OnThermalShock` triggers. Chaos fragments spawned. Fluid spill generated. Reaction interrupted.

---

## Test Evidence

- Automated unit and integration tests passing in headless `-nullrhi` mode (`Source/Labcraft/Private/Tests/ChemBoxReactionChamberTests.cpp`).
- Retained screenshot of reaction chamber with live kinetics graph in `production/qa/evidence/story-006-2-reaction-chamber.png`.

---

## Dependencies

- Depends on: Story 006-1 (Palette widget for reagent selection), ADR-0001 (Pure C++ Kinetic Solver), ADR-0006 (Safety for God Mode)
- Blocks: None

---

## Implementation Files

- `Source/Labcraft/Public/ChemBox/ChemBoxReactionChamberActor.h` & `.cpp`
- `Source/Labcraft/Public/ChemBox/ChemBoxKineticsGraphWidget.h` & `.cpp`
- `Source/Labcraft/Public/ChemBox/ChemBoxRemediationToolComponent.h` & `.cpp`
- `Source/Labcraft/Private/Tests/ChemBoxReactionChamberTests.cpp`