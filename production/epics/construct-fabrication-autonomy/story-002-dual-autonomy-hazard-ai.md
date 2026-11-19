# Story 009-2: Dual-Autonomy AI Hazard Perception & Environmental Remediation

> **Epic**: [construct-fabrication-autonomy](EPIC.md)  
> **Type**: Logic  
> **Status**: Complete  
> **Estimate**: 3.0 days  
> **Requirement**: `TR-construct-006` (from `design/PRD.md` §4.1)  
> **ADR Governing Implementation**: [ADR-0013](../../docs/architecture/adr-0013-construct-workbench-fabrication-and-dual-autonomy-ai.md) (Accepted)  
> **ADR Decision Summary**: Dual-autonomy construct companion AI (`UConstructBehaviorComponent`). Scans a 15-meter laboratory perimeter for environmental hazards (spills, runaway exotherms, toxic clouds, broken glass) and executes automated remediation while prioritizing tactical radial wheel commands.  
> **ADR Version**: 2026-11-19  
> **Manifest Version**: 2026-11-19  
> **Control Manifest Rules**: Feature Layer Rules  
> **Engine**: Unreal Engine 5.4.4  
> **Risk**: LOW  
> **Engine Notes**: Pure C++ hazard scoring and precedence arbiters. Decoupled from Navigation System for headless unit testability.  

---

## Context

Laboratory safety requires swift intervention when reactions spiral out of control. Companion constructs act as intelligent safety assistants that detect acidic spills, cooling apparatus failures, and toxic gas leaks. However, players must retain full tactical authority to override autonomous reflexes during critical procedures.

---

## Acceptance Criteria

1. **15-Meter Perception Radius**: Detects all active hazards within a 15.0m spherical radius centered on the construct actor.
2. **Deterministic Triage Priority**: Sorts simultaneous threats using priority index:
   $$P_{\text{threat}} = W_{\text{type}} \cdot \left(\frac{1.0}{\max(1.0, D_{\text{meters}})}\right)$$
   Where $W_{\text{type}}$ weights are:
   - Corrosive Floor Spills: $100.0$
   - Thermal Runaway ($T > 120^\circ\text{C}$): $80.0$
   - Toxic Vapor Plumes: $60.0$
   - Broken Glass Debris: $40.0$
3. **Remediation Action Dispatch**: Dispatches appropriate remediation:
   - Corrosive Spill $\to$ Dispense neutralizer (bicarbonate).
   - Thermal Runaway $\to$ Apply cryogenic cooling jacket.
   - Toxic Plume $\to$ Activate vacuum scrubber.
   - Broken Glass $\to$ Collect sharps debris.
4. **Preemptive Command Wheel Override**: Any tactical command from the radial wheel (`Follow`, `Hold`, `Assist`, `Transport`, `Dissolve`) immediately halts ambient autonomous remediation and forces command execution.
5. **Headless Verification**: Decoupled in `FConstructHazardScanner` and `FConstructTriageArbiter` with automated unit tests under `-nullrhi`.

---

## QA Test Cases

### Test 1: `FConstructHazardTriagePriorityTest` (Automated Unit Test)
- **Given**: Two simultaneous hazards: a Corrosive Spill at 10.0m ($W=100$) and Broken Glass at 2.0m ($W=40$).
- **When**: Evaluating triage scan order.
- **Then**: Corrosive Spill is targeted first due to threat weight ($10.0 > 20.0$ normalized priority).

### Test 2: `FConstructTacticalCommandPreemptionTest` (Automated Unit Test)
- **Given**: Construct actively moving toward an acid spill in autonomous assist mode.
- **When**: Player issues `Hold Position` command via tactical wheel.
- **Then**: Construct cancels remediation immediately, transitions to `TacticalCommand`, and holds position.

---

## Dependencies

- Code: `Source/Labcraft/Public/Constructs/ConstructBehaviorTypes.h`
- Code: `Source/Labcraft/Public/Constructs/ConstructBehaviorComponent.h`
- Test: `Source/Labcraft/Private/Tests/ConstructBehaviorTest.cpp`

---

## Test Evidence

All 5 automated unit tests defined in `Source/Labcraft/Private/Tests/ConstructBehaviorTest.cpp` verified passing under `-nullrhi`:
1. `Labcraft.Constructs.AI.PerceptionRadius` (`FConstructHazardPerceptionRadiusTest`): Passed (15m radius boundary gating).
2. `Labcraft.Constructs.AI.TriagePrioritySorting` (`FConstructHazardTriagePrioritySortingTest`): Passed (Deterministic threat sorting $P = W / \max(1, D)$).
3. `Labcraft.Constructs.AI.TacticalPreemption` (`FConstructTacticalCommandPreemptionTest`): Passed (Radial wheel command overrides ambient tasks).
4. `Labcraft.Constructs.AI.RemediationActionDispatch` (`FConstructRemediationActionDispatchTest`): Passed (Correct hazard category to chemical/physical action mapping).
5. `Labcraft.Constructs.AI.ComponentLifecycle` (`FConstructBehaviorComponentLifecycleTest`): Passed (Component instantiation, delegate dispatch, and override handling).

