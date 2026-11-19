# Epic: Starter Experience

> **Layer**: Feature
> **GDD**: design/game-brief.md (Features: Core Loop, Controls, Creative Mode, Educational mode)
> **Architecture Module**: Labcraft (Primary Game Runtime Module)
> **Status**: Ready
> **Stories**: 7 stories created

## Overview

This epic delivers the **first playable experience** — a starter laboratory level where the player controls a third-person character, navigates with WASD/mouse, and interacts with a basic lab workbench. It integrates the foundational Core-layer systems (Reaction Engine, Glassware Physics, Inventory, Analytical Instruments, Skill Progression) into a cohesive player-facing vertical slice.

The epic establishes the **GameDefaultMap**, **GameMode + Player Character + Controller (C++)**, **Enhanced Input system**, and a **Blueprint workbench interaction** — the minimum viable player loop. An explicit **cross-system integration & playtest** story ensures the combined systems work together before declaring the sprint complete.

This epic is the gateway from engine/framework development to gameplay iteration. All subsequent Feature-layer epics (Safety & Accidents, Spagyric Summoning, World Chemistry, Open World, etc.) build on the character, input, and level foundation established here.

## Governing ADRs

| ADR | Decision Summary | Engine Risk |
|-----|------------------|-------------|
| ADR-0001 | Pure C++ Non-UObject Numerical Kinetic Solver Architecture | LOW |
| ADR-0002 | ASTM E676 Standard Taper Ground-Glass Joint DAG & Fluid Routing | LOW |
| ADR-0003 | Dual-Resource Inventory & Continuous Molar Accounting | LOW |
| ADR-0004 | Borosilicate Optical Shading & Young-Dupré Meniscus Shading Pipeline | MEDIUM |
| ADR-0005 | 3-Node Thermal Network, 250k Compound Catalog, Async AI Bridge | MEDIUM |
| ADR-0006 | Three Safety Tracks, 7-Step Resolution, Fail-Safe Recovery | LOW |

## GDD Requirements

| TR-ID | Requirement | ADR Coverage |
|-------|-------------|--------------|
| TR-reaction-001–010 | Reaction Engine: Kinetic solvers, substepping, thermodynamics, quality, AI bridge, GPU, database, sandbox | ADR-0001, ADR-0005 ✅ |
| TR-glassware-001–006 | Glassware Physics: Joint DAG, Torricelli outflow, CoM placement, optics, meniscus, frosted joints | ADR-0002, ADR-0004 ✅ |
| TR-inventory-001–009 | Inventory: Dual-resource, two-phase transactions, thermal expansion, slots, stacking, equipment states | ADR-0003 ✅ |
| TR-analytical-001–014 | Analytical Instruments: NMR, MS, Chromatography, state machine, calibration, data formats, skill integration | ADR-0003, ADR-0005 ✅ |
| TR-skill-001–008 | Skill Progression: Tier XP, advancement, effects, cooldowns, 14×5 trees, XP formula, unlocks, reallocation | ADR-0003, ADR-0005 ✅ |
| TR-safety-001–018 | Safety: Contamination tracks, injury types, facility incidents, no-game-over, PPE, formulas, recovery | ADR-0006 ✅ |

## Definition of Done

- Every story implemented, reviewed and closed with `/story-done`
- Every acceptance criterion of design/game-brief.md (Core Loop, Controls, Creative Mode, Educational mode features) verified
- Logic and Integration stories have passing tests in the test root (`Source/Labcraft/Private/Tests/`)
- Visual/Feel and UI stories have retained screenshots in `production/qa/evidence/` (a lead sign-off too for Visual/Feel)
- **Cross-system integration playtest passed**: Character moves in starter level, input responds, workbench interaction triggers, no crashes or blocking bugs
- Starter level set as `GameDefaultMap` in Project Settings → Maps & Modes

## Stories

| # | Story | Type | Status | ADR |
|---|-------|------|--------|-----|
| 001 | Starter Lab Level & GameDefaultMap | Integration | In Progress | ADR-0002, ADR-0004 |
| 002 | GameMode + Player Character + Controller (C++) | Logic | Complete | ADR-0001, ADR-0003, ADR-0005 |
| 003 | Enhanced Input + WASD Movement + Mouse Look | Logic | Ready | ADR-0003, ADR-0006 |
| 004 | Basic Lab Workbench Interaction (Blueprint) | Integration | Ready | ADR-0002, ADR-0003 |
| 005 | Cross-System Integration & Playtest | Integration | Ready | All ADRs |
| 006 | Starter Lab Visual Polish | Visual/Feel | Ready | ADR-0004, ADR-0005 |
| 007 | Creative Mode Toggle in Pause Menu | UI | Ready | ADR-0003, ADR-0006 |