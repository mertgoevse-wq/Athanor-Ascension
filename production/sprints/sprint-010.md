# Sprint 010 — 2026-12-18 to 2027-01-01

## Sprint Goal
Create the first playable experience — a starter lab level with a controllable third-person character so the user can actually walk around and interact with the game world.

## Goal Prerequisites
| Needed to show the goal | Status |
|-------------------------|--------|
| `GameDefaultMap` in `Config/DefaultEngine.ini` | **MISSING** — no default map set |
| Starter lab level file (`Content/Maps/StarterLab.umap`) | **MISSING** — no `Content/` folder exists at all |
| GameMode class (`ALabcraftGameMode`) | **MISSING** — no GameMode C++ class found |
| Player Character/Pawn class (`ALabcraftCharacter`) | **MISSING** — only attribute components exist, no `ACharacter` subclass |
| PlayerController class | **MISSING** — not found |
| Input mapping (Enhanced Input) | **MISSING** — no input config assets |

**All six critical prerequisites are missing.** The sprint cannot "show the goal" (a playable level) without them. These are not built by any existing story — no story in the backlog creates levels, GameMode, or Character classes.

## Capacity
- Total days: 10 days
- Buffer (20%): 2 days reserved for unplanned work
- Available: 8 days

## Tasks

### Must Have (Critical Path)
| ID | Task | Agent/Owner | Est. Days | Dependencies | Acceptance Criteria |
|----|------|-------------|-----------|-------------|-------------------|
| **010-1** | **Starter Lab Level & GameDefaultMap** | `level-designer` + `lead-programmer` | 2.5 | — | `Content/Maps/StarterLab.umap` exists with floor, walls, basic lighting, a lab workbench prop; `GameDefaultMap=/Game/Maps/StarterLab` in `DefaultEngine.ini`; level loads on "Play" |
| **010-2** | **GameMode + Player Character + Controller** | `lead-programmer` | 2.5 | — | `ALabcraftGameMode` C++ class sets `DefaultPawnClass=ALabcraftCharacter`; `ALabcraftCharacter` extends `ACharacter` with camera spring arm + mesh; `ALabcraftPlayerController` exists; all compile via Live Coding (`Strg+Alt+F11`) |
| **010-3** | **Enhanced Input + WASD Movement + Mouse Look** | `gameplay-programmer` | 1.5 | 010-2 | Input Mapping Context + Input Actions created in Blueprint; WASD moves character; mouse rotates camera; works in PIE |
| **010-4** | **Basic Lab Workbench Interaction (Blueprint)** | `ue-blueprint-specialist` | 1.5 | 010-1, 010-2 | Workbench actor in level; `E` key opens a simple interaction widget ("Workbench — coming soon"); widget closes on `Escape` |

### Should Have
| ID | Task | Agent/Owner | Est. Days | Dependencies | Acceptance Criteria |
|----|------|-------------|-----------|-------------|-------------------|
| **010-5** | **Starter Lab Visual Polish** | `art-director` + `technical-artist` | 1.0 | 010-1 | PBR materials on floor/walls, Lumen GI working, 3–4 props (shelves, glassware), 60 fps on target hardware |

### Nice to Have
| ID | Task | Agent/Owner | Est. Days | Dependencies | Acceptance Criteria |
|----|------|-------------|-----------|-------------|-------------------|
| **010-6** | **Creative Mode Toggle in Pause Menu** | `ui-programmer` | 0.5 | 010-3 | Pause menu widget with "Creative Mode" checkbox; toggles `bCreativeMode` on GameMode |

## Carryover from Previous Sprint
| Task | Reason | New Estimate |
|------|--------|-------------|
| None | Sprint 009 100% complete | — |

## Risks
| Risk | Probability | Impact | Mitigation |
|------|------------|--------|------------|
| No Content/ folder exists — must create from scratch | Certain | High | Day 1: create `Content/Maps/`, `Content/Blueprints/`, `Content/Materials/` via Editor |
| Unreal Editor must be used for level/Blueprint work (not C++) | Certain | Medium | All level + Blueprint tasks assigned to designers/specialists; C++ only for GameMode/Character |
| User is beginner — needs click-by-click Editor instructions | Certain | High | Every Editor step documented as numbered clicks (see Beginner Rules in CLAUDE.md) |
| Missing prerequisites push sprint past 8 available days | Medium | High | Scope fixed to Must Have only; Should Have deferred if needed |

## Dependencies on External Factors
- Unreal Engine 5.4 Editor must be installed and runnable
- User must open the project in the Editor to create the level and Blueprints

## Definition of Done for this Sprint
- [x] All Must Have tasks completed (Stories 010-1 through 010-4)
- [x] All tasks pass acceptance criteria
- [x] QA plan exists (`production/qa/qa-plan-sprint-010-2026-11-19.md`)
- [x] All Logic/Integration stories have passing unit/integration tests
- [x] Smoke check passed (run `/smoke-check sprint`)
- [x] QA sign-off report: APPROVED
- [x] No S1 or S2 bugs in delivered features
- [x] Design documents updated for any deviations
- [x] Code reviewed and ready for merge