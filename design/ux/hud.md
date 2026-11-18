# HUD Design

> **Status**: Approved  
> **Author**: user + ux-designer  
> **Last Updated**: 2026-11-18  
> **Platform Targets**: PC (Win64, DirectX 12) / Consoles (Xbox Series X/S, PlayStation 5)  
> **Input Methods**: Keyboard & Mouse, Gamepad (CommonUI Focus), Contactless Webcam Hand Tracking (MediaPipe)  
> **Template**: HUD Design  

---

## HUD Philosophy

The Labcraft HUD operates on the philosophy of **Adaptive Scientific Immersion**:
> *"The laboratory world is the primary display; digital telemetry appears only where human perception requires augmented scientific precision."*

In practice:
1. **Diegetic Priority**: Real-world markings (meniscus curves, ground-glass joint frosting, vapor wisps, analog temperature needles) communicate physical state first.
2. **Contextual Augmentation**: The digital HUD (`ULabcraftHUDWidget`) remains minimal during open exploration, expanding into high-precision readouts only when a player gazes at, touches, or adjusts an active apparatus or chemical container.
3. **Fail-Safe Safety Visibility**: Laboratory hazards (overpressure buildup, toxic vapor leakage, exothermic thermal spikes) override background states immediately with high-contrast, multi-sensory warnings.

---

## Information Architecture

### Full Information Inventory

Derived from the system GDDs (`reaction-engine.md`, `glassware-physics.md`, `inventory-system.md`, `world-chemistry.md`, `analytical-instruments.md`, and `safety-accidents.md`):

| Data Point | Source System | Units / Format | Gameplay Purpose |
|---|---|---|---|
| **Vessel Fluid Temperature** | `reaction-engine` | Kelvin ($K$) / Celsius ($^\circ C$) | Prevent thermal shock / monitor boiling |
| **Vessel Internal Pressure** | `reaction-engine` | Bar / atmospheres ($atm$) | Prevent overpressure bursting & vacuum implosion |
| **Total Liquid Volume** | `glassware-physics` | Milliliters ($mL$) / Liters ($L$) | Monitor capacity limits and meniscus levels |
| **Chemical Composition** | `reaction-engine` | Molar fractions ($mol\%$) & mass ($g$) | Track reaction stoichiometry and yield |
| **Vessel Tilt Angle & Rate** | `glassware-physics` | Degrees ($^\circ$) vs $\theta_{spill}$ | Prevent accidental liquid spilling |
| **Apparatus Joint Alignment** | `glassware-physics` | Joint size (e.g., 24/40) & lock status | Ensure leak-free glassware assembly |
| **Fume Hood Airflow & Sash** | `world-chemistry` | Face velocity ($m/s$) & sash height | Operator safety against volatile toxins |
| **Ambient Laboratory Temp** | `reaction-engine` | Kelvin ($K$) / Celsius ($^\circ C$) | Thermal boundary baseline calculation |
| **Atmospheric Pressure** | `reaction-engine` | Millibar ($mbar$) / Elevation ($m$) | Clausius-Clapeyron boiling point shifts |
| **Alchemical Companion Buff** | `character-rpg` | Radial cooldown & active buff type | Catalytic rate boost & thermal damping |
| **Character Dexterity / Fatigue**| `character-rpg` | Numerical score ($0-100$) | Pouring jitter and manipulation precision |
| **Reaction Quality Metric ($Q$)**| `reaction-engine` | Score ($0-100\%$) | Real-time synthesis rating & XP awards |
| **Hazard Warning Diamond** | `safety-accidents` | NFPA 704 4-color rating (Health/Fire/Instability/Special) | Immediate toxicity and flammability awareness |

### Categorization

| Category | Elements | Rendering Strategy |
|---|---|---|
| **Must Show** | Central reticle, emergency hazard alerts (overpressure, thermal shock, toxic gas leak). | Always present in active gameplay; maximum opacity. |
| **Contextual** | Focused vessel telemetry (temperature, pressure, volume, composition, tilt meter), joint snap halo, stopcock rotation dial. | Fades in when reticle hovers over apparatus ($\le 2\,\text{m}$ distance) or when holding vessel. |
| **On Demand** | Detailed chemical spectral breakdown, full stoichiometry ledger, companion ability wheel, quest checklist. | Toggled via button press (`Tab` on PC, `View`/`Touchpad` on Gamepad). |
| **Hidden / Diegetic**| Glassware liquid height (meniscus), boiling bubble frequency (Niagara), heating mantle glow, glass thermal stress fractures. | Physical in-world rendering; zero UI overlay. |

---

## Layout Zones

### ASCII Wireframe

```text
┌───────────────────────────────────────────────────────────────────────────────────────────┐
│ [TOP-LEFT: FOCUSED VESSEL TELEMETRY]                   [TOP-RIGHT: SAFETY & ENVIRONMENT]  │
│ ┌──────────────────────────────────────┐               ┌────────────────────────────────┐ │
│ │ 250 mL Round-Bottom Flask (Borosil.) │               │ FUME HOOD: 0.52 m/s [OPTIMAL]  │ │
│ │ Contents: Ethanol-Water Azeotrope    │               │ Ambient: 21.5 °C | 1013 mbar   │ │
│ │ Temp: 78.2 °C (351.35 K) [STABLE]    │               │ Headspace: 1.02 bar [SAFE]     │ │
│ │ Volume: 142.5 mL / 250.0 mL          │               │ HAZARD: [ 1 | 3 | 0 | ⛝ ]      │ │
│ └──────────────────────────────────────┘               └────────────────────────────────┘ │
│                                                                                           │
│                                                                                           │
│                                      [CENTER RETICLE]                                     │
│                                             +                                             │
│                                      (·) Joint Snap OK                                    │
│                                     Tilt: 12° / 48° Max                                   │
│                                                                                           │
│                                                                                           │
│ [BOTTOM-LEFT: RPG & COMPANION TRAY]                    [BOTTOM-RIGHT: REACTION TRACKER]   │
│ ┌──────────────────────────────────────┐               ┌────────────────────────────────┐ │
│ │ HOMUNCULUS COMPANION                 │               │ SYNTHESIS: Aspirin (Stage 2/3) │ │
│ │ Passive: +15% Thermal Damping        │               │ Current Yield: 84.2% [Optimal] │ │
│ │ Active: [Ready] Cryo-Quench (RB/R1)  │               │ Reaction Quality (Q): 91/100   │ │
│ │ Dexterity: Steady Hands (No Jitter)  │               │ +120 XP Organic Chemistry      │ │
│ └──────────────────────────────────────┘               └────────────────────────────────┘ │
│                                                                                           │
│                   [BOTTOM-CENTER: APPARATUS & REAGENT QUICK-SLOTS]                        │
│                   ┌───┬───┬───┬───┬───┬───┬───┬───┬───┬───┐                               │
│                   │ 1 │ 2 │ 3 │ 4 │ 5 │ 6 │ 7 │ 8 │ 9 │ 0 │                               │
│                   └───┴───┴───┴───┴───┴───┴───┴───┴───┴───┘                               │
│                   [1] Pipette  [2] Thermometer  [3] Bunsen  [4] Condenser                 │
└───────────────────────────────────────────────────────────────────────────────────────────┘
```

### Screen Zone Allocations
1. **Top-Left (Vessel & Reaction Telemetry Card)**: Anchored to viewport upper-left corner. Contextually displays real-time thermodynamic state of the focused vessel.
2. **Top-Right (Safety & Environment Card)**: Displays environmental airflow, ambient pressure, room contamination levels, and NFPA hazard ratings.
3. **Center-Screen (Interactive Focus Reticle)**: Dynamic crosshair that transitions between inspection, joint snapping halo, and analog tilt-angle arc during pouring actions.
4. **Bottom-Left (Alchemical Companion & Character Tray)**: Summarizes active player RPG buffs, companion status, and dexterity stability state.
5. **Bottom-Center (Hotbar / Equipment Dock)**: Standard 10-slot tool dock for rapid glassware and instrument selection.
6. **Bottom-Right (Synthesis Progress & Telemetry Toasts)**: Reaction progress bar, real-time yield percentage, quality metric ($Q$), and quest step milestones.

---

## HUD Element Specifications

### 1. Central Interaction Reticle & Focus Inspector
- **Component**: `ULabcraftReticleWidget`
- **Default State**: 4-pixel minimalist circle with 40% white opacity.
- **Hover State**: Expands to 24-pixel diameter with contextual action icon (`Hand`, `Inspect`, `Joint Snap`, or `Rotate Stopcock`).
- **Tilt Pouring Arc**: When tipping a vessel, displays an analog radial arc indicating the exact fluid surface level relative to the vessel spout lip, warning the player when approaching the spontaneous Torricelli outflow threshold ($\theta_{spill}$).

### 2. Primary Vessel Telemetry Card (Top-Left)
- **Component**: `ULabcraftVesselTelemetryWidget`
- **Inputs**: Reads `FReactionTelemetrySnapshot` (zero heap allocation, const reference).
- **Fields**:
  - Vessel Type & Material (`250 mL Round-Bottom Flask, Borosilicate 3.3`),
  - Dominant Chemical Name & Concentration (`Ethanol 95.6% vol`),
  - Temperature in dual units (`78.2 °C / 351.35 K`) with dynamic color coding (Blue for cold, Green for stable, Yellow for boiling, Red for thermal stress),
  - Internal Pressure (`1.02 bar`),
  - Fill Level gauge with volumetric readout (`142.5 mL / 250.0 mL`).

### 3. Safety & Environmental Monitor (Top-Right)
- **Component**: `ULabcraftSafetyMonitorWidget`
- **Fields**:
  - Fume Hood Status: Airface velocity indicator ($0.5\,m/s$ optimal face velocity).
  - Ambient Pressure: Critical for vacuum distillations and elevation-dependent boiling point shifts.
  - NFPA 704 Diamond: Visual 4-box hazard diamond (Health, Flammability, Instability, Special Hazards like $W$ with slash for water-reactive chemicals).
  - Emergency Alarm Banner: Flashes red with directional arrows when toxic vapors exceed permissible exposure limits ($C > \text{IDLH}$).

### 4. Alchemical Companion & Character RPG Tray (Bottom-Left)
- **Component**: `ULabcraftCompanionTrayWidget`
- **Fields**:
  - Companion Name & Resonance Tier (`Athanor Homunculus - Tier 3`),
  - Ability Cooldown Dial (`Cryo-Quench: Ready`),
  - Active Buff Badges (`Catalytic Sync: +10% Rate`, `Thermal Stability Buffer`).

### 5. Equipment Quick-Bar (Bottom-Center)
- **Component**: `ULabcraftQuickBarWidget`
- **Behavior**: Auto-hides after 4 seconds of inactivity; instantly re-appears upon mouse wheel scroll, number key press, or D-Pad tap.
- **Display**: 10 high-contrast slots showing glassware icons, quantity counts, and active reagent volumes.

### 6. Reaction Telemetry & Quality Tracker (Bottom-Right)
- **Component**: `ULabcraftReactionTrackerWidget`
- **Fields**:
  - Active Synthesis Target Name (`Aspirin Synthesis`),
  - Reaction Step Completion Percentage (`76% Complete`),
  - Real-time Yield ($Y\%$) and Quality ($Q$ score out of 100),
  - Experience Toasts displaying skill awards (e.g., `+120 XP Organic Chemistry`).

---

## HUD States by Gameplay Context

| State | Reticle | Vessel Telemetry | Safety Monitor | Quick-Bar | Companion Tray | Reaction Tracker |
|---|---|---|---|---|---|---|
| **Free Exploration** | Minimal dot | Hidden | Collapsed icon | Auto-hidden | Collapsed | Collapsed |
| **Workbench Focus** | Interactive icon | Full telemetry | Expanded | Visible | Expanded | Expanded |
| **Instrument View** | Hidden (2D cursor) | Minimized | Collapsed | Hidden | Hidden | Full spectral canvas |
| **Emergency Hazard** | Warning pulse | Highlighting strain | Flashing Alert | Visible | Emergency Ability Ready | Flashing runaway risk |
| **Dialogue / Story** | Hidden | Hidden | Hidden | Hidden | Hidden | Hidden |

---

## Information Hierarchy

1. **Priority 1 (Catastrophic Physical Failure)**: Imminent vessel implosion, overpressure explosion, thermal shock fracture ($|dT/dt| > 50\,^\circ\text{C/s}$), and toxic gas escape. Displayed with primary audio siren, screen-edge chromatic aberration, and flashing high-contrast text.
2. **Priority 2 (Active Reagent State)**: Current vessel temperature, boiling threshold, and chemical volume. Displayed continuously while actively holding or gazing at apparatus.
3. **Priority 3 (Synthesis Yield & Process Quality)**: Reaction progress, purity estimation, and workup quality metrics. Displayed in bottom-right corner without obscuring the workbench.
4. **Priority 4 (Meta-Progression & RPG Leveling)**: Character XP toasts, companion affection, and skill tier achievements. Displayed briefly upon action completion and auto-dismissed after 3 seconds.

---

## Visual Budget

- **Screen Real Estate Ceiling**: Under standard bench manipulation, all combined active HUD elements must consume **$< 12\%$** of the active viewport pixel area.
- **Opacity Baseline**: Default container background panels use 65% dark slate glass opacity (`#0B131F` with 0.65 alpha and subtle background blur), ensuring that 3D glassware and liquid physics behind the HUD remain legible.
- **Draw Call Overhead**: All HUD widgets leverage texture atlases and CommonUI cached material instances; maximum HUD draw call budget is **$< 25$ draw calls** per frame.

---

## Feedback & Notification Systems

1. **Auditory Redundancy**:
   - Joint snap success: Crisp ground-glass seating click.
   - Boiling threshold reached: Gentle liquid bubbling chime.
   - Critical thermal runaway: Rising pitch acoustic warning tone.
2. **Visual Hazard Cues**:
   - Colorblind-safe palettes: Alerts combine color changes with distinct geometric icon badges (Hexagon for bio-hazard, Diamond for chemical reactivity, Triangle for overpressure).
   - Photosensitivity Clamping: Flashing warning lights never strobe faster than **1.0 Hz** (strictly compliant with the $< 2.0\,\text{Hz}$ epilepsy safety standard).
3. **Haptic Rumble Feedback (Gamepads)**:
   - High-frequency micro-rumble when grinding joints without vacuum grease.
   - Low-frequency heavy rumble pulse when vessel internal pressure reaches 90% burst tolerance.

---

## Platform Adaptation

- **Ultrawide Displays (21:9 & 32:9)**: HUD anchor widgets bind to the standard 16:9 safe zone center by default, preventing vital telemetry from being pushed into extreme peripheral vision. An option in Settings allows players to unclamp widgets to true screen edges.
- **Handheld / Small Screens (Steam Deck 800p / 7-inch displays)**: When running at resolutions $\le 1280 \times 800$, typography scales up by $125\%$, and numerical values drop minor decimal precision (e.g., displaying `78.2 °C` instead of `78.245 °C`).
- **Console / TV Safe Zones**: HUD margins strictly observe a 5% title-safe boundary and 10% action-safe boundary on Xbox Series and PlayStation 5 builds.

---

## Accessibility

- **Target Tier**: Standard Tier (WCAG 2.1 Level AA compliant).
- **Text Scaling**: Full dynamic typography scaling ($100\%$ to $150\%$) without element overlap or container clipping.
- **High-Contrast Backdrop Toggle**: Option to increase HUD container opacity from $65\%$ to $100\%$ solid black.
- **Screen Reader Telemetry Integration**: Pressing `Ctrl + T` (or Gamepad `R3 + L3`) prompts the screen reader to synthesize the current focused vessel telemetry (e.g., *"Flask at 78 degrees Celsius, 142 milliliters volume, Ethanol solution, pressure normal"*).
- **Non-Color Reliance**: Every temperature zone, pH indicator, and safety alert includes textual and numerical labels alongside color codes.

---

## Tuning Knobs

| Config Key | Default Value | Safe Range | Description |
|---|---|---|---|
| `hud.opacity` | 0.65 | 0.20 – 1.00 | Background panel transparency |
| `hud.scale` | 1.00 | 0.80 – 1.50 | Global viewport HUD scale multiplier |
| `hud.reticle_mode` | "Dynamic" | ["Dynamic", "Static Dot", "Crosshair", "Disabled"] | Center reticle visual style |
| `hud.tilt_warning_angle` | 10.0 | 5.0 – 25.0 | Degrees before spill threshold that warning arc appears |
| `hud.toast_duration_sec` | 3.5 | 1.5 – 8.0 | Linger time for XP and synthesis toasts |
| `hud.high_contrast_borders` | false | true / false | Adds 2px solid white outline to all HUD cards |

---

## Acceptance Criteria

1. **GIVEN** a player focusing the reticle on a heated round-bottom flask  
   **WHEN** the reticle enters within 2 meters of the vessel  
   **THEN** the Top-Left telemetry card smoothly fades in within 150 ms, displaying temperature, pressure, volume, and chemical contents with zero garbage collection hitches.

2. **GIVEN** an active chemical synthesis undergoing an exothermic runaway  
   **WHEN** fluid heating rate $|dT/dt|$ exceeds $50\,^\circ\text{C/s}$  
   **THEN** the HUD immediately triggers the Emergency Hazard State, flashing the thermal warning icon at $\le 1.0\,\text{Hz}$, chiming an alert tone, and directing the player to the emergency quench bath.

3. **GIVEN** a player using a gamepad to pour fluid  
   **WHEN** the vessel tilts within 10 degrees of $\theta_{spill}$  
   **THEN** the dynamic tilt arc turns amber and the gamepad emits a localized haptic rumble warning.

4. **GIVEN** a player enabling 150% UI text scaling in accessibility options  
   **WHEN** viewing the Top-Left telemetry and Bottom-Right reaction tracker  
   **THEN** all text scales proportionally without overlapping adjacent panels, clipping borders, or truncating numerical data.

5. **GIVEN** an ultrawide monitor (21:9 aspect ratio)  
   **WHEN** the HUD initializes  
   **THEN** telemetry elements remain positioned within the 16:9 safe zone boundaries unless the user explicitly toggles full ultrawide expansion.

---

## Open Questions

- `OQ-HUD-01`: Should analytical instrument readouts (such as NMR FID signals and GC-MS retention peaks) be minimized into a small Picture-in-Picture HUD window while working at adjacent benches? *Status: Defer to post-MVP; full-screen 2D instrument canvas is sufficient for MVP.*
