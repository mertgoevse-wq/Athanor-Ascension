# UX Spec: Main Menu

> **Status**: Approved  
> **Author**: user + ux-designer  
> **Last Updated**: 2026-11-18  
> **Journey Phase(s)**: Discovery / Launch / Return  
> **Platform Target**: PC (Win64, DirectX 12) / Consoles (Xbox Series X/S, PlayStation 5)  
> **Input Methods**: Keyboard & Mouse, Gamepad (Xbox/DualSense via CommonUI), Contactless Webcam Hand Tracking (MediaPipe)  
> **Template**: UX Spec  

---

## Purpose & Player Need

The Main Menu is the primary gateway into *Athanor Ascension: Labcraft*. It establishes the game's identity as an authentic, high-fidelity physical chemistry simulator and scientific research RPG.

### Player Goal
The player arrives at this screen wanting to:
1. Seamlessly launch into active lab research ("Continue" or "New Game"),
2. Resume a specific experimental synthesis or sandbox session via save game selection,
3. Configure audiovisual, control, and accessibility parameters (particularly multimodal input tuning and colorblind safety),
4. Browse unlocked scientific compendia (crystallographic spectra, known compounds, glassware catalog) without committing to a full 3D simulation load,
5. Safely exit the application with guaranteed persistence verification.

### Problem Solved
Without a well-structured, responsive Main Menu, players facing complex chemistry simulations experience cognitive friction before gameplay begins. The menu ensures that players of all motor dexterity levels (including students using webcam tracking or accessibility switches) can orient themselves, adjust comfort parameters, and transition into the laboratory world without barrier.

---

## Player Context on Arrival

### Timing & Frequency
- **First-Time Players**: Arrive after initial launch splash screens (Unreal Engine, Publisher, and Chemical Safety Disclaimers). Emotional state: Curious, analytical, slightly cautious regarding scientific complexity.
- **Returning Players**: Arrive on boot or after exiting an active lab session. Emotional state: Goal-oriented, seeking quick resumption of ongoing reactions or syntheses.
- **Post-Incident Recovery**: Players exiting after a catastrophic lab accident (e.g., vessel implosion or toxic runaway) seeking to load an earlier autosave. Emotional state: High cognitive load, potentially frustrated; menu must be calming, deterministic, and free of jumpy transitions.

---

## Navigation Position

The Main Menu is the root interactive interface of the application stack.
```text
[Engine Launch / Startup Video]
         │
         ▼
[Main Menu (Root CommonActivatableWidget)]
         ├──► [New Game Configuration Modal (Career / Sandbox / Academic)]
         ├──► [Load Game Slot Browser (Save Metadata & State Previews)]
         ├──► [Settings Stack (Video, Audio, Gameplay, Accessibility, Controls)]
         ├──► [Scientific Compendium / Encyclopedia (Compounds, Glassware, Reactions)]
         └──► [Quit Confirmation Dialog]
```

---

## Entry & Exit Points

### Entry Points
| Entry Source | Trigger | Player carries this context |
|---|---|---|
| Startup Flow | Application boot completes | Default profile loaded, latest save metadata polled |
| In-Game Pause Menu | "Exit to Main Menu" selected | Autosave committed; active world unloaded; returns to title |
| Post-Credits / Demo | Campaign conclusion event | Player progression metrics recorded; unlocks reflected in Compendium |

### Exit Points
| Exit Destination | Trigger | Notes |
|---|---|---|
| Laboratory World (`Lab_Main.umap`) | "Continue" or "Load Game" confirmed | World Partition stream commences; loading screen engages |
| New Game Setup | "New Game" selected | Opens character background and lab specialization picker |
| Settings Menu | "Settings" selected | CommonUI pushes Settings widget onto active modal stack |
| Compendium Browser | "Compendium" selected | Pushes 2D encyclopedia overlay; 3D lab background paused |
| Desktop / OS Dashboard | "Exit Game" confirmed | Performs clean shutdown, flushes cloud sync metadata |

---

## Layout Specification

### ASCII Wireframe

```text
┌───────────────────────────────────────────────────────────────────────────────────────────┐
│ ATHANOR ASCENSION: LABCRAFT                                         Build 1.3.0 | UE 5.4.4 │
├───────────────────────────────────────────────────────────────────────────────────────────┤
│                                                                                           │
│  [TITANIC TITRATION 3D LIVE SCENE: Borosilicate Condenser with Gentle Vapor & Stir Plate]  │
│                                                                                           │
│  ┌───────────────────────────────┐                                                        │
│  │ ATHANOR ASCENSION             │                                                        │
│  │ L A B C R A F T               │                                                        │
│  │ Scientific Chemistry RPG      │                                                        │
│  ├───────────────────────────────┤                                                        │
│  │ [ ▶ CONTINUE ]                │  ┌──────────────────────────────────────────────────┐  │
│  │   (Organic Synthesis Lab 03)  │  │ ACTIVE PROFILE: Dr. M. Sterling                  │  │
│  │                               │  │ Level 14 Adept Alchemist | Suspicion: 12%        │  │
│  │ [ ✦ NEW GAME ]                │  │ Last Auto-Save: 12m ago                          │  │
│  │                               │  │ Current Apparatus: Fractional Distillation      │  │
│  │ [ 📂 LOAD GAME ]              │  └──────────────────────────────────────────────────┘  │
│  │                               │                                                        │
│  │ [ 📖 SCIENTIFIC COMPENDIUM ]  │  ┌──────────────────────────────────────────────────┐  │
│  │                               │  │ INPUT DETECTED: Gamepad (CommonUI Active)        │  │
│  │ [ ⚙ SETTINGS & ACCESSIBILITY] │  │ [A] Select   [B] Back   [Y] Quick Profile        │  │
│  │                               │  │ [Webcam Status: Tracking Active (21 Landmarks)]  │  │
│  │ [ ⏻ QUIT TO DESKTOP ]         │  └──────────────────────────────────────────────────┘  │
│  └───────────────────────────────┘                                                        │
│                                                                                           │
│                                                                                           │
├───────────────────────────────────────────────────────────────────────────────────────────┤
│ [F1] Accessibility Quick Menu  │  Audio: Clean  │  Cloud Sync: Synchronized  │ [ESC/B] Back │
└───────────────────────────────────────────────────────────────────────────────────────────┘
```

### Layout Zones
1. **Header Bar (Top Edge)**: Global branding, game version, target platform build, and network/cloud status badge.
2. **Primary Navigation Anchor (Left 35% Column)**: Vertical list of high-contrast action buttons (`UCommonButtonBase`), left-aligned for natural reading hierarchy.
3. **Player Context Card (Right Upper Quadrant)**: Dynamic information card summarizing the most recent save state (Lab location, character discipline, current apparatus setup thumbnail).
4. **Input & Assist Telemetry (Right Lower Quadrant)**: Real-time active input indicator showing connected gamepad layout or webcam tracking confidence badge.
5. **Footer Bar (Bottom Edge)**: Quick-access hotkey bar featuring dedicated Accessibility Quick-Toggle (`F1` or Gamepad `View`/`Touchpad`).

### Component Inventory
- `UCommonActivatableWidget` (Root Main Menu Container)
- `UCommonButtonGroup` (Vertical navigation cluster managing mutual exclusivity and focus index)
- `UCommonButtonBase` (Buttons with hover, pressed, focused, disabled animations and audio feedback)
- `UCommonTextBlock` (Localized typography with font-scaling compliance)
- `UCommonLazyImage` (Save preview thumbnail with streaming texture support)
- `UWebcamStatusIndicator` (Real-time visual dot displaying green/amber/red tracking stability)

### Information Hierarchy
1. **Primary Action**: "Continue" (autofocused if an active save exists) or "New Game" (autofocused on virgin boot).
2. **Secondary Actions**: "Load Game", "Scientific Compendium".
3. **System Utilities**: "Settings & Accessibility", "Quit".
4. **Contextual Readout**: Active save thumbnail, playtime, and chemical synthesis title.

---

## States & Variants

| State Name | Visual Modifications | Focus Default | Available Actions |
|---|---|---|---|
| **First Launch (No Saves)** | "Continue" button hidden or disabled; "New Game" highlighted with subtle pulse animation. | `Btn_NewGame` | New Game, Settings, Compendium (Tutorial only), Quit |
| **Normal State (Saves Present)** | "Continue" displays latest lab type & elapsed time; save thumbnail loaded in context card. | `Btn_Continue` | All actions enabled |
| **Corrupted Save Detected** | Warning icon next to Continue; context card displays "Save Recovery Needed — Auto-backup available". | `Btn_LoadGame` | Load Game (directs to backups), New Game, Settings |
| **Webcam Tracking Lost** | Telemetry pill flashes amber; tooltip suggests checking room lighting or switching to Mouse/Gamepad. | Retains current focus | All actions enabled via KBM/Gamepad |
| **Cloud Sync Conflict** | Modal popup interrupts menu interaction, prompting choice between Local and Remote timestamp. | Modal Focus Target | Resolve Conflict, Launch Offline |

---

## Interaction Map

### Keyboard & Mouse
- **Navigation**: Arrow keys or `W`/`S` cycle button focus; Mouse hover instantly directs focus.
- **Activation**: `Enter`, `Space`, or Left Mouse Click activates highlighted button.
- **Back / Cancel**: `Escape` invokes Quit Confirmation modal.
- **Accessibility Shortcut**: `F1` instantly opens Accessibility Quick Drawer.

### Dual-Stick Gamepad (Xbox Series / PS5 / Joy-Con)
- **Navigation**: D-Pad Up/Down or Left Stick vertical deflection shifts focus with deterministic sound cues.
- **Activation**: Face Button Bottom (`A` on Xbox, `Cross` on PS5).
- **Back / Cancel**: Face Button Right (`B` on Xbox, `Circle` on PS5).
- **Profile Quick-Switch**: Face Button Top (`Y` / `Triangle`).
- **Accessibility Drawer**: `View` (Xbox) / `Touchpad Press` (PlayStation).

### Contactless Webcam Hand Tracking
- **Cursor Movement**: Index finger ray projection maps to screen coordinates with One Euro smoothing.
- **Selection / Click**: Sustained pinch grasp (index tip to thumb tip for 200 ms) or dwell hover (800 ms circular fill).
- **Emergency Safety Dismiss**: Palm open push gesture dismisses modals.

---

## Data Requirements

The Main Menu reads and binds the following non-blocking data sources:
- `ULabcraftSaveGame` metadata header:
  - `SaveSlotName` (FString)
  - `Timestamp` (FDateTime)
  - `LabType` (ELabcraftLabType enum)
  - `CharacterName` (FText)
  - `SkillTierTitle` (FText)
  - `ActiveApparatusThumbnail` (TSoftObjectPtr<UTexture2D>)
- `UGameUserSettings` audio, video, and accessibility configuration values.
- `FWebcamTrackingSubsystem` connection status and calibration metrics.

---

## Events Fired

| Event Name | Payload | Target Listener |
|---|---|---|
| `OnContinueGameClicked` | `SaveSlotName` | `ULabcraftGameInstance` (Begins streaming load) |
| `OnNewGameClicked` | `EGameModeType` | `UCommonActivatableWidgetContainer` (Pushes New Game wizard) |
| `OnLoadMenuRequested` | None | Pushes `ULabcraftLoadGameWidget` to modal stack |
| `OnSettingsRequested` | None | Pushes `ULabcraftSettingsWidget` to modal stack |
| `OnCompendiumRequested` | None | Pushes `ULabcraftCompendiumWidget` to modal stack |
| `OnExitApplicationConfirmed` | None | `FPlatformMisc::RequestExit(false)` |

---

## Transitions & Animations

- **Entry Transition**: 400 ms subtle cross-fade from black; camera slowly drifts forward across the 3D chemistry laboratory workbench; gentle depth-of-field focuses on the foreground UI.
- **Button Hover / Focus**: Micro-scale expansion ($1.00 \rightarrow 1.03\times$) over 120 ms cubic ease-out; glowing border accent activates (`#2A9D8F` emerald glow).
- **Modal Push (Settings/Load)**: Parent menu slides left by 40 pixels and dims by 50% opacity; child modal slides in from right over 250 ms.
- **Exit to Game**: 600 ms fade to black with low-pass audio filter transition into the ambient laboratory soundscape.

---

## Input Method Completeness Checklist

- [x] **Keyboard & Mouse**: 100% interactive via clicks, arrow keys, and standard shortcuts.
- [x] **Gamepad**: Full directional navigation with zero unreachable buttons; focus wrap-around enabled; no mouse cursor required.
- [x] **Contactless Vision**: Pinch and dwell-click support for complete hands-free navigation.
- [x] **Virtual Keyboard / On-Screen Keyboard**: Integrated via Steam/Xbox/PS platform APIs for save renaming.

---

## Accessibility

- **Target Tier Compliance**: Standard Tier (WCAG 2.1 AA compliant).
- **Text Sizing**: All menu text dynamically scales from 100% to 150% without clipping or line truncation. Minimum font size is 18 pt at 1080p.
- **Colorblind Support**: Menu navigation does not rely on color alone. Focused elements utilize a 4-pixel solid high-contrast border and a directional chevron indicator (`▶`).
- **Screen Reader Support**: Integrated with Unreal Engine NVDA/Narrator accessibility API. Every button exposes structured ARIA properties (e.g., `Name: Continue, Description: Resumes Organic Synthesis Lab 03, State: Focused`).
- **Reduced Motion Mode**: Disables the 3D background camera drift and switches menu transitions from sliding transforms to simple alpha fades.
- **Photosensitivity**: Menu lighting clamps strobe/flicker frequencies below 0.5 Hz; Bunsen burner flame animations use non-flashing smooth shader loops.

---

## Localization Considerations

- **Button Width Dynamic Padding**: All button labels support up to 200% horizontal expansion to accommodate long German/French compound nouns (e.g., "Einstellungen und Barrierefreiheit").
- **Font Fallbacks**: Standard typography leverages Unreal Engine Composite Fonts with glyph coverage for Latin, Cyrillic, Greek, Japanese (Kanji/Kana), and Simplified Chinese.
- **Bidi / RTL Layout**: UI anchoring mirrors horizontally when an RTL language (e.g., Arabic, Hebrew) is active.

---

## Acceptance Criteria

1. **GIVEN** a freshly installed client with no save games  
   **WHEN** the Main Menu loads  
   **THEN** the "Continue" option is disabled or hidden, and focus automatically defaults to "New Game".

2. **GIVEN** a player with an existing save file  
   **WHEN** the Main Menu opens  
   **THEN** the "Continue" button is populated with the correct lab type, timestamp, and character summary, and takes immediate primary focus.

3. **GIVEN** a player navigating exclusively with a gamepad  
   **WHEN** cycling down from the bottom-most button ("Quit")  
   **THEN** focus wraps cleanly to the top button ("Continue" or "New Game") without focus loss.

4. **GIVEN** screen-reader mode active in OS settings  
   **WHEN** moving focus between Main Menu options  
   **THEN** synthesized speech announces the button label, hotkey binding, and current focus index (e.g., "Continue, Button 1 of 5").

5. **GIVEN** a player activating Reduced Motion  
   **WHEN** navigating menus  
   **THEN** the 3D laboratory camera remains stationary, and UI transitions use instantaneous cross-fades without sliding transforms.

---

## Open Questions

- `OQ-MM-01`: Should the background 3D laboratory scene dynamically reflect the player's most recently active lab type (e.g., Clandestine vs. Nuclear vs. Biochemical)? *Status: Recommended for post-MVP; default to standard Organic Synthesis workbench for MVP.*
