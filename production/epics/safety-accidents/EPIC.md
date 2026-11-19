# Epic: Safety & Accidents

> **Layer**: Feature
> **GDD**: design/gdd/safety-accidents.md
> **Architecture Module**: Labcraft
> **Status**: Complete
> **Stories**: 4 stories (4/4 Complete)

## Overview

Safety & Accidents turns laboratory hazards (thermal runaways, glassware implosions, toxic gas evolutions, chemical splashes) into recoverable, legible simulation consequences across three independent tracks: contamination carried by people, equipment, and surfaces; injuries that temporarily alter player capabilities without collapsing into a health bar; and persistent facility incidents or component damage. It rewards preparation, correct containment, and PPE selection under a strict No-Game-Over design guarantee.

## Governing ADRs

| ADR | Decision Summary | Engine Risk |
|-----|------------------|-------------|
| ADR-0006 | Three-Track Safety, Contamination & Incident Resolution Architecture | LOW |

## Scope

- 7-step atomic transaction safety event pipeline (`FSafetyEventResolutionPipeline`)
- Three independent contamination tracks (chemical, biological, radiological) with transfer matrices
- Six bodily injury conditions (thermal burn, chemical corrosion, vapor inhalation, ocular trauma, glass laceration, systemic toxicity)
- Species-specific exposure evaluation, logarithmic corrosive contact curves, and physical debuffs
- Multi-layer PPE barrier attenuation calculation ($P_{eff} = 1 - \prod(1 - B_i)$) and breakthrough durability
- Facility damage incidents (glassware rupture, fume hood exhaust failure, floor spills, thermal runaway fires)
- Emergency flush stations (safety shower, eyewash), chemical neutralizing agents, and clinic triage recovery

## Stories

| # | Story | Type | Status | ADR |
|---|-------|------|--------|-----|
| 001 | [Safety Event Resolution Pipeline & Contamination Tracks](story-001-safety-event-pipeline-contamination-tracks.md) | Logic | Complete | ADR-0006 |
| 002 | [Six-Condition Injury System & Corrosive Exposure Kinetics](story-002-injury-conditions-corrosive-kinetics.md) | Logic | Complete | ADR-0006 |
| 003 | [Multi-Layer PPE Barrier Stacking & Engineering Controls](story-003-ppe-barrier-stack-engineering-controls.md) | Logic | Complete | ADR-0006 |
| 004 | [Facility Incidents, Runaway Containment & Recoverable Triage](story-004-facility-incidents-fire-remediation-triage.md) | Integration | Complete | ADR-0006 |

## Definition of Done

- Every story implemented, reviewed, and closed with `/story-done`
- Every acceptance criterion of `design/gdd/safety-accidents.md` verified
- Logic and Integration stories have passing tests in the test root (`Source/Labcraft/Private/Tests/`)
- Visual/Feel and UI stories have retained screenshots in `production/qa/evidence/`
- Zero regression against existing reaction kinetics, glassware physics, inventory, or analytical instrument systems
