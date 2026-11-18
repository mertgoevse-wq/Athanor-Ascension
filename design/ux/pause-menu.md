# UX Spec: Pause Menu

> **Status**: Approved  
> **Author**: user + ux-designer  
> **Last Updated**: 2026-11-18  
> **Journey Phase(s)**: Active Gameplay / Mid-Session Reflection / Emergency Pause  
> **Platform Target**: PC (Win64, DirectX 12) / Consoles (Xbox Series X/S, PlayStation 5)  
> **Input Methods**: Keyboard & Mouse, Gamepad (CommonUI Focus Navigation), Contactless Webcam Hand Tracking (MediaPipe)  
> **Template**: UX Spec  

---

## Purpose & Player Need

The Pause Menu provides an instantaneous, deterministic cognitive and physical halt to active simulation in *Athanor Ascension: Labcraft*.

### Player Goal
The player arrives at this screen wanting to:
1. Temporarily freeze high-pressure chemical reactions (such as rapidly heating exotherms or critical distillation cuts) to consult documentation, deliberate, or step away from the keyboard,
2. Perform manual game saves (Quick Save or custom slot creation) prior to attempting volatile reactions,
3. Access the Laboratory Synthesis Journal and Recipe Codex to review reaction formulas, stoichiometries, and hazard datasheets without simulation time elapsing,
4. Adjust audiovisual settings, control sensitivities, or accessibility options (such as activating high-contrast borders or adjusting webcam smoothing),
5. Invoke fail-safe recovery options ("Emergency Decontamination & Bench Reset") to recover from catastrophic laboratory spills without restarting the campaign,
6. Safely return to the Main Menu or Desktop.

### Problem Solved
In a first-principles chemistry simulator, unexpected runaway reactions, sudden vapor releases, or physical glass drops can cause immediate panic. The Pause Menu acts as a stress buffer, completely pausing the 100 Hz numerical kinetic integrator, thermal network stepping, and Chaos rigid body simulation, allowing the player to regain situational awareness.

---

## Player Context on Arrival

### Timing & Frequency
- **Routine Pause**: Player pauses to take a break, adjust audio volume, or check quest objectives. Emotional state: Relaxed, exploratory.
- **Panic / Emergency Pause**: Player triggers the pause menu during a sudden temperature runaway, bubbling effervescence, or accidental knock-over of an expensive apparatus. Emotional state: High adrenaline, anxious; needs immediate confirmation that the simulation is 100% frozen.
- **Reference Pause**: Player pauses during a multi-step organic synthesis to verify reagent molar ratios in their laboratory notes. Emotional state: Focused, analytical.

---

## Navigation Position

The Pause Menu is an activatable modal overlay pushed on top of the active gameplay world.
```text
[Active Gameplay (In-World Simulation)]
         │
         ▼ (Escape / Gamepad Menu / Palm Push)
[Pause Menu (Root CommonActivatableWidget Modal)]
         ├──► [Resume Simulation (Pops Modal, Unfreezes Engine)]
         ├──► [Save / Load Game Sub-Menu]
         ├──► [Laboratory Synthesis Journal & Chemical Codex]
         ├──► [Emergency Decontamination Dialog (Bench Reset)]
         ├──► [Settings Stack (Video, Audio, Gameplay, Accessibility, Controls)]
         └──► [Exit Confirmation Dialog (Return to Main Menu / Desktop)]
```

---

## Entry & Exit Points

### Entry Points
| Entry Source | Trigger | Player carries this context |
|---|---|---|
| Active Laboratory Gameplay | `Escape` (KBM), `Menu` / `Options` (Gamepad), `Palm Push` (Webcam) | Current active vessel state, temperatures, reaction kinetics, and camera transform |
| Window Focus Loss (Alt-Tab) | OS focus lost event | Automatic pause triggered if "Pause on Focus Loss" is enabled in settings |

### Exit Points
| Exit Destination | Trigger | Notes |
|---|---|---|
| Active Laboratory Gameplay | "Resume", `Escape`, or `B` button | Unpauses numerical solver; restores camera input; clears blur overlay |
| Settings Menu | "Settings" selected | CommonUI pushes Settings widget; parent menu dims |
| Synthesis Journal | "Laboratory Journal" selected | Opens full-screen 2D notebook with reaction mechanism notes |
| Decontaminated Bench | "Emergency Decontamination" confirmed | Clears shattered glass/spills; restores vessel state to pre-reaction checkpoint |
| Main Menu | "Exit to Main Menu" confirmed | Commits emergency autosave; unloads level stream; returns to title |

---

## Layout Specification

### ASCII Wireframe

```text
┌───────────────────────────────────────────────────────────────────────────────────────────┐
│ [FROZEN 3D SIMULATION BACKDROP WITH 50% GAUSSIAN BLUR & VIGNETTE]                         │
├───────────────────────────────────────────────────────────────────────────────────────────┤
│                                                                                           │
│  ┌───────────────────────────────┐     ┌───────────────────────────────────────────────┐  │
│  │ SIMULATION PAUSED             │     │ EXPERIMENTAL STATUS SNAPSHOT                  │  │
│  ├───────────────────────────────┤     ├───────────────────────────────────────────────┤  │
│  │ [ ▶ RESUME SIMULATION ]       │     │ Lab: Organic Chemistry Station 02             │  │
│  │                               │     │ Active Reaction: Aspirin Acetylation (Stage 2)│  │
│  │ [ 💾 QUICK SAVE ]             │     │ Vessel Temp: 84.5 °C (Exotherm Active)        │  │
│  │   (F5 / Y Button)             │     │ Internal Pressure: 1.05 bar [STABLE]          │  │
│  │                               │     │ Time Elapsed: 18m 42s                         │  │
│  │ [ 📂 SAVE & LOAD ]            │     ├───────────────────────────────────────────────┤  │
│  │                               │     │ ACTIVE QUEST: Synthesis of Analgesics         │  │
│  │ [ 📖 LABORATORY JOURNAL ]     │     │ • Maintain temperature between 80 °C - 90 °C │  │
│  │                               │     │ • Add 5.0 mL Acetic Anhydride via Pipette     │  │
│  │ [ 🧹 EMERGENCY DECONTAMINATE ]│     └───────────────────────────────────────────────┘  │
│  │                               │                                                        │
│  │ [ ⚙ SETTINGS & ACCESSIBILITY] │     ┌───────────────────────────────────────────────┐  │
│  │                               │     │ INPUTS & HOTKEYS                              │  │
│  │ [ 🏠 EXIT TO MAIN MENU ]      │     │ [A/Enter] Select    [B/Esc] Resume            │  │
│  │                               │     │ [Y/F5] Quick Save   [X/F9] Quick Load         │  │
│  │ [ ⏻ QUIT TO DESKTOP ]         │     │ [F1] Accessibility Quick Menu                 │  │
│  └───────────────────────────────┘     └───────────────────────────────────────────────┘  │
│                                                                                           │
├───────────────────────────────────────────────────────────────────────────────────────────┤
│ [Simulation Engine: Frozen at t = 1122.45s]        │        [Auto-Save: Committed 2m ago] │
└───────────────────────────────────────────────────────────────────────────────────────────┘
```

### Layout Zones
1. **Left Action Column (35% Width)**: Vertical stack of high-contrast action buttons (`UCommonButtonBase`), prioritizing immediate resumption and quick saving.
2. **Right Status Snapshot (65% Width, Upper)**: Context card summarizing the state of the active laboratory workbench at the exact instant of pause (current vessel, temperature, pressure, and active quest goals).
3. **Right Input Reference (65% Width, Lower)**: Explicit display of controller bindings and quick-action shortcuts.
4. **Bottom Telemetry Bar**: Engineering confirmation indicating that the numerical simulation clock is frozen and showing the elapsed time since the last autosave.

### Component Inventory
- `UCommonActivatableWidget` (Pause Menu Root Modal)
- `UCommonButtonGroup` (Vertical navigation cluster managing mutual exclusivity)
- `UCommonButtonBase` (Buttons with hover, focus, and activation SFX)
- `UCommonTextBlock` (High-legibility typography with scalable font sizes)
- `UBackgroundBlur` (Unreal Engine slate background blur with low-pass Gaussian radius)

### Information Hierarchy
1. **Primary Control**: "Resume Simulation" (always receives default focus on open).
2. **Persistence Controls**: "Quick Save", "Save & Load".
3. **Reference & Recovery**: "Laboratory Journal", "Emergency Decontamination".
4. **Configuration & Exit**: "Settings & Accessibility", "Exit to Main Menu", "Quit to Desktop".

---

## States & Variants

| State Name | Visual Modifications | Focus Default | Available Actions |
|---|---|---|---|
| **Standard Pause** | Normal dark slate layout; snapshot displays active vessel and quest objectives. | `Btn_Resume` | All actions enabled |
| **Hazardous Exotherm Pause** | Snapshot highlights vessel temperature in amber/red; warning banner reads: *"Exotherm Active — Unpause with caution"*. | `Btn_Resume` | All actions enabled; Emergency Decontaminate highlighted |
| **Emergency Decontamination Modal** | Confirmation modal prompts: *"Quench active reactions and clean bench? Reagents will be lost, but apparatus will be preserved."* | `Btn_ConfirmReset` | Confirm Decontamination / Cancel |
| **Unpause Confirmation Active** | When "Confirm Unpause on Hazard" accessibility toggle is ON, pressing Resume requires a double-tap confirmation. | `Btn_ConfirmResume` | Confirm Resume / Cancel |

---

## Interaction Map

### Keyboard & Mouse
- **Open / Close**: `Escape` toggles pause on and off instantly.
- **Navigation**: Up/Down Arrow keys or `W`/`S` shift focus; Mouse hover instantly directs focus.
- **Activation**: `Enter`, `Space`, or Left Mouse Click.
- **Quick Save Shortcut**: `F5` triggers immediate non-blocking autosave from within the pause menu.
- **Quick Load Shortcut**: `F9` invokes quick-load confirmation dialog.

### Gamepad (Xbox Series / PS5)
- **Open / Close**: `Menu` (Xbox) or `Options` (PS5) toggles pause.
- **Navigation**: D-Pad Up/Down or Left Stick vertical tilt shifts button focus with audible click.
- **Activation**: Bottom Face Button (`A` / `Cross`).
- **Dismiss / Resume**: Right Face Button (`B` / `Circle`) instantly resumes gameplay.
- **Quick Save**: Top Face Button (`Y` / `Triangle`).
- **Accessibility Menu**: `View` / `Touchpad Press`.

### Contactless Webcam Hand Tracking
- **Open Pause**: Open palm facing camera held steady for 600 ms.
- **Navigation**: Hand vertical position scrolls menu highlight; index-thumb pinch click selects action.
- **Dismiss / Resume**: Quick swipe-left gesture pops pause menu and resumes simulation.

---

## Data Requirements

The Pause Menu reads the following live subsystems:
- `UReactionEngineSubsystem`: Simulation timestamp, active reaction status, highest vessel temperature, and maximum pressure.
- `AApparatusAssemblyActor`: Active apparatus assembly name and connected joint count.
- `ULabcraftQuestSubsystem`: Current primary quest title, step description, and objective checklist.
- `ULabcraftSaveSubsystem`: Last autosave timestamp and available save slot count.

---

## Events Fired

| Event Name | Payload | Target Listener |
|---|---|---|
| `OnResumeSimulation` | None | `ULabcraftGameMode` (Unfreezes engine, pops CommonUI modal) |
| `OnQuickSaveRequested` | Slot Index (0) | `ULabcraftSaveSubsystem` (Saves game state asynchronously) |
| `OnJournalOpened` | None | Pushes `ULabcraftJournalWidget` to modal stack |
| `OnEmergencyDecontaminate` | BenchID | `ULabcraftLabSubsystem` (Quenches chemicals, clears glass debris) |
| `OnSettingsOpened` | None | Pushes `ULabcraftSettingsWidget` to modal stack |
| `OnExitToMainMenu` | None | `ULabcraftGameInstance` (Returns to title scene) |

---

## Transitions & Animations

- **Freeze Transition**: In 150 ms, simulation time dilation steps smoothly to 0.0 ($1.0 \rightarrow 0.0$); ambient audio applies a 500 Hz low-pass filter; background Gaussian blur radius expands to 12.0.
- **Button Focus Transition**: Subtle $1.03\times$ scale expansion with a teal highlight pulse (`#38B000` emerald accent).
- **Unpause Transition**: In 150 ms, blur collapses to 0; audio filter disengages; time dilation returns to 1.0 with zero physics jitter.

---

## Input Method Completeness Checklist

- [x] **Keyboard & Mouse**: Full support via mouse clicks, arrow navigation, and hotkey accelerators (`Escape`, `F1`, `F5`, `F9`).
- [x] **Gamepad**: 100% reachable via D-pad and sticks; focus wrap-around; `B` button explicitly resumes gameplay.
- [x] **Contactless Vision**: Palm gesture pause and pinch-to-select support.
- [x] **Virtual Keyboard**: Invoked automatically for custom save naming on console platforms.

---

## Accessibility

- **Target Tier**: Standard Tier (WCAG 2.1 AA compliant).
- **Zero Time-Pressure**: The Pause Menu is strictly infinite in duration; no timers or timeouts can force an unpause.
- **Hazardous Unpause Warning**: When resuming during an active thermal runaway ($|dT/dt| > 20\,^\circ\text{C/s}$), an optional accessibility setting prompts: *"Warning: Reaction is unstable. Resume now?"* to prevent accidental unpauses from destroying an experiment.
- **Text Scaling**: Full typography scaling support ($100\%$ to $150\%$) with zero overlapping or text clipping.
- **High-Contrast Focus Indicators**: Active button is framed by a 4-pixel solid high-contrast border and directional arrow icon (`▶`).
- **Screen Reader Support**: Exposes ARIA headings and live snapshot details when queried via `Ctrl + T` or Gamepad `L3 + R3`.

---

## Localization Considerations

- **Dynamic Box Layout**: Left-hand navigation panel auto-expands horizontally (up to 45% screen width) to accommodate lengthy European localized action strings (e.g., German: *"Notfall-Dekontamination & Tisch-Rücksetzung"*).
- **Date/Time Formatting**: Timestamps on saves format dynamically according to system locale settings (e.g., `DD/MM/YYYY` vs `MM/DD/YYYY`).

---

## Acceptance Criteria

1. **GIVEN** an active exothermic chemical reaction heating at 30 °C/s  
   **WHEN** the player presses `Escape` or Gamepad `Menu`  
   **THEN** the simulation completely pauses within 1 frame, delta-time accumulation halts to 0.000s, and the Pause Menu appears with the temperature frozen.

2. **GIVEN** a player in the Pause Menu  
   **WHEN** selecting "Resume Simulation" or pressing `B` / `Escape`  
   **THEN** the Pause modal pops, the blur fades out, and simulation resumes at normal 100 Hz fixed substep without physics explosions or dropped frames.

3. **GIVEN** a broken apparatus with shattered glass and spilled acid on the bench  
   **WHEN** the player selects "Emergency Decontaminate" and confirms the modal  
   **THEN** all loose debris and spilled fluids are cleanly removed, apparatus returns to clean state, and the player resumes with no persistent damage.

4. **GIVEN** a player using a screen reader  
   **WHEN** navigating the Pause Menu  
   **THEN** the screen reader accurately reads the button label, focus position, and the experimental snapshot summary.

5. **GIVEN** a player pressing the Quick Save button (`F5` or `Y`)  
   **WHEN** inside the Pause Menu  
   **THEN** a quick save executes asynchronously, displaying an unobtrusive "Game Saved" confirmation checkmark without stalling the UI.

---

## Open Questions

- `OQ-PM-01`: Should the Emergency Decontamination action incur a minor character "Suspicion" penalty or financial deduction in Career mode? *Status: Yes, in Career mode it deducts a cleanup fee; in Sandbox/Creative mode it is 100% free.*
