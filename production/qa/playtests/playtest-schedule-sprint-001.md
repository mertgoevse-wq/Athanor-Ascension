# Playtest Schedule & Protocol — Vertical Slice (Synthesis to Spectral Verification)

**Sprint**: Sprint 001 / Vertical Slice Onboarding  
**Date Scheduled**: 2026-11-25  
**Facilitators**: `qa-lead`, `game-designer`  
**Target Hardware**: Dell Latitude 5530 (Intel Iris Xe) & Standard Dev Rig (RTX 4070)  
**Output Destination**: `production/qa/playtests/playtest-report-sprint-001-2026-11-25.md`  

---

## Objective
Evaluate usability, cognitive friction, and discoverability of the synthesis-to-analysis loop:
1. Synthesizing crude acetylsalicylic acid (Aspirin) via glassware apparatus.
2. Aliquot extraction, dilution in $CDCl_3$, and loading into 500 MHz NMR spectrometer.
3. Interactive 2D Spectral Plotting Canvas navigation (zoom, magnetic peak snapping, trapezoidal baseline integration).
4. Automated compound library identification and quest journal logging via `ULabcraftQuestSubsystem`.

---

## Cohorts & Participant Matrix

| Participant | Profile | Primary Evaluation Focus | Input Method |
|-------------|---------|--------------------------|--------------|
| Cohort A (Tester 1) | Chemistry Domain Specialist (B.Sc. / Ph.D. Chem) | Authenticity of 1H multiplet splitting, chemical shift accuracy ($14 \to 0\text{ ppm}$ inverted axis), baseline integral normalization ($2.00 \pm 0.05\text{ H}$) | Mouse + Keyboard |
| Cohort B (Tester 2) | General RPG / Crafting Game Player | Accessibility of CommonUI controls, gamepad navigation, UI responsiveness, discoverability of "Log to Journal" action | Xbox / DualSense Gamepad |

---

## Observation Checklist & Tasks
- [ ] Task 1: Approach NMR spectrometer actor in `Content/Maps/LabBench.umap` and open analytical workspace modal ($\le 200\text{ ms}$).
- [ ] Task 2: Perform box-zoom on aromatic multiplet cluster ($7.20 - 7.90\text{ ppm}$).
- [ ] Task 3: Hover cursor within 20px of apex to trigger magnetic peak snapping.
- [ ] Task 4: Drag baseline cursor to compute area integral.
- [ ] Task 5: Press `Ctrl+T` (or Gamepad `L3+R3`) to inspect tabular accessibility data grid.
- [ ] Task 6: Commit spectrum to quest journal (`Ctrl+S` / Gamepad `X`).
