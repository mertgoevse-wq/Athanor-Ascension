# Game Design Document: Spagyric Anima Summoning & Auxiliary Alchemical Constructs

> **System**: Spagyric Anima Summoning & Auxiliary Alchemical Constructs (System 16)  
> **Category**: Gameplay / RPG Progression / Companion AI / Open World  
> **Status**: Approved  
> **Layer**: Feature / RPG & Open World Simulation  
> **Workflow Rigor**: Full (All 8 Mandated Sections)  

---

## 1. Overview

Spagyric Anima Summoning is the high-tier alchemical discipline of isolating, purifying, and recombining the fundamental metaphysical and physical forces of reality into animated constructs and auxiliary companions. Unlike crude necromancy or spiritual conjuration, Spagyric Anima engineering relies on the empirical extraction of the **Five Alchemical Primes**:
1. **Vulkanischer Azurschwefel** (Blau leuchtender Schwefel — Seele, kinetische Durchschlagskraft, Pyrolyse)
2. **Rotes Quecksilber** (Hydrargyrum Rubrum — Geist, fluide Intelligenz, Reaktionskatalyse, kognitive AI-Wahrnehmung)
3. **Astrales Vitriolsalz der Weisen** (Fixiertes Sternensalz — Physischer Körper, Matrixdichte, strukturelle Integrität)
4. **Ätherischer Azoth (Prima Materia)** (Die Quintessenz — Phasenverschiebung, Levitation, transmutationelle Resonanz)
5. **Terra Damnata (Nigredo-Residuum)** (Schwarzes Basissediment — Schwerkraftsenke, kinetische Absorption, Entropiebarriere)

These Primes are hermetically fused within blown borosilicate, quartz, or forged brass **Anima Matrix Flasks** using specialized high-vacuum induction crucibles. Summoned entities serve as specialized field companions, laboratory technicians, hazard remediators, and auxiliary strike sentries that accompany the player throughout the open world of Athanor.

---

## 2. Player Fantasy

The player embodies an elite Alchemist-Scholar and Natural Philosopher commanding an entourage of living chemical apparatus. In the laboratory, vitreous homunculi scurry across marble benches, adjusting reflux valves, pipetting pyrophoric reagents under inert gas blankets, and steadying oscillating glassware. In dangerous open-world expedition zones, toxic anomaly swamps, and abandoned subterranean laboratories, the Alchemist smashes sealed matrix flasks upon the ground, releasing radiant constructs: a *Vitreous Carrier* to transport 30 slots of volatile acids without personal risk, an *Astral Scryer* detecting invisible nerve-gas plumes and mineral veins, a *Cryo-Nixie* freezing runaway exothermic reactors, and a *Galvanic Clockwork Automaton* raising a magnetic riot shield against hostile wildlife and mercenary raiders.

---

## 3. Detailed Rules

### 3.1 The Five Primes & Matrix Infusion Architecture
Summoning requires synthesizing an **Anima Matrix Core** at a **Spagyric Crucible Workstation** (analogous to an infusion obelisk):
- **Vessel Flask**: 
  - *Borosilicate Grade 3.3*: Standard vessel ($1.0\times$ durability multiplier).
  - *Fused Quartz Optical Glass*: Thermal resistance up to $1400\,\text{K}$ ($1.5\times$ thermodynamic resilience).
  - *Cast Heavy Bell-Bronze*: High kinetic absorption ($2.0\times$ physical HP multiplier).
- **The Core Primes**:
  1. **Vulkanischer Azurschwefel**: Extracted from deep geothermal fumaroles. Burns with an intense cerulean flame. Dictates offensive damage, attack velocity, and exothermic burst capabilities.
  2. **Rotes Quecksilber**: Highly purified cinnabar-mercuric complex synthesized under high-pressure microwave radiation. Dictates perception radius, autonomous decision interval, and neural targeting dexterity.
  3. **Astrales Vitriolsalz der Weisen**: Crystallized copper-iron vitriol sublimated under stellar alignment. Dictates structural mass, maximum containment hitpoints, and resistance to acid spalling.
  4. **Ätherischer Azoth**: Distilled universal solvent. Imparts levitation, frictionless glide velocity, and phase-shifting through solid door gratings.
  5. **Terra Damnata**: Heavy black calcinated residue from destructive distillation. Imparts heavy armor plating, gravitational pull (drawing toxic gas plumes toward itself), and kinetic suppression.

### 3.2 Auxiliary Construct Classifications (8 Specialized Archetypes)

| Archetype ID | Species Name | Prime Dominance | Primary Function | Laboratory Specialization | Open World / Combat Ability |
|---|---|---|---|---|---|
| **BURDEN-01** | *Vitreous Carrier Homunculus* | Astrales Vitriolsalz | Logistische Lastenträger | 30 Reagenzplätze; schützt Glasbehälter vor Stoßbruch | Evakuiert Proben bei Schockflucht; hält unbanked Reagenzien |
| **STABILIZER-02** | *Cryo-Nixie* | Rotes Quecksilber + Azoth | Endothermer Kältesenker | Schockfrostung durchgehender Reaktoren ($< 77\,\text{K}$) | Friert Gewässer ein; verlangsamt Feinde mit Flüssig-Argon-Nebel |
| **STABILIZER-03** | *Pyrosol Salamander* | Vulkanischer Azurschwefel | Thermischer Hochofen | Hält Schmelztiegel auf $1800\,\text{K}$; verbrennt Schlacken | Entzündet brennbare Gase; schmilzt verbarrikadierte Panzertüren |
| **SENTRY-04** | *Galvanischer Uhrwerk-Golem* | Terra Damnata + Vitriolsalz | Frontlinien-Verteidiger | Betätigt Hochdruck-Spindeln und 200-kg-Bleiabschirmungen | Errichtet ballistischen Schirm; schlägt Feinde mit 10-kV-Entladungen |
| **CATALYST-05** | *Alkahest-Ätzschwarm* | Rotes Quecksilber + Schwefel | Säure-Dekontamination | Beschleunigt Festphasen-Digestionen um 400% | Zersetzt feindliche Rüstungen via Arrhenius-Oberflächenauflösung |
| **SCOUT-06** | *Astraler Spektral-Skryer* | Ätherischer Azoth | Analytische Aufklärung | Liest NMR- und FT-IR-Shifts in Echtzeit aus der Ferne | Markiert unsichtbare Giftgasfahnen ($PPM > 5.0$) und Erzvorkommen |
| **PYRO-07** | *Fulminierende Chimäre* | Vulkanischer Azurschwefel | Taktischer Pyrotechniker | Katalysiert hochexplosive Synthesen im Sicherheitsabzug | Feuert konzentrierte Phosphor-Azurschwefel-Geschosse |
| **TITAN-08** | *Quintessenz-Titan (Apex)* | Alle 5 Urprinzipien vereint | Kolossale Schutzbastion | Stabilisiert gesamte Laborflügel vor strukturellem Einsturz | Titanischer Schutzwall; erzeugt gravitative Vakuumbarriere |

### 3.3 Active Incantation Ampoules (Scroll-System)
Each construct can trigger a potent tactical ability by consuming a formulated **Reagent Ampoule** from the player's belt:
1. *Vitreous Carrier*: **Hermetische Notkapsel** — Zieht alle losen Reagenzien im 15-m-Radius magisch in versiegelte Bleifächer ein.
2. *Cryo-Nixie*: **Argon-Kryostase-Puls** — Erzeugt eine 10-m-Sphäre bei $77\,\text{K}$, die alle chemischen Reaktionen und gegnerische Projektile für 5,0 Sekunden einfriert.
3. *Pyrosol Salamander*: **Azurschwefel-Kremierung** — 360-Grad-Flammensturm mit blauer Azurflamme ($2200\,\text{K}$), der toxische Aerosole und biologische Pathogene sofort neutralisiert.
4. *Galvanischer Golem*: **Magnetron-Impuls** — Elektromagnetischer Schock, der Überwachungskameras, elektronische Schlösser und fremde Roboter für 8 Sekunden lähmt.
5. *Alkahest-Schwarm*: **Aqua-Regia-Spitzenangriff** — Vollständige Perforation von 10 mm gehärtetem Stahl innerhalb von 3 Sekunden.
6. *Astraler Skryer*: **Spektrale Enthüllung** — Projiziert die chemische Zusammensetzung, Schwachstellen und Reinheitsgrade aller Ziele im Umkreis von 50 m auf das HUD.
7. *Fulminierende Chimäre*: **Schockwellen-Deflagration** — Richtungsgebundene Druckwelle, die feindliche Formationen umwirft und Rauchschwaden wegbläst.
8. *Quintessenz-Titan*: **Ätherische Singularität** — Zieht alle giftigen Gaswolken und Feinde in ein zentrales Gravitationszentrum und inertisiert sie durch Basen-Neutralisation.

### 3.4 Aetherische Resonanz ($R_A$) & Upkeep-Ökonomie
- Das Halten aktiver Konstrukte entzieht dem Alchemisten kontinuierlich **Aetherische Resonanz ($R_A$)**.
- Der Vorrat an $R_A$ skaliert mit dem *Spagyrik-Fertigkeitslevel* ($1 - 99$) und getragener Resonanzkleidung (Alchemisten-Roben mit eingewebten Silberfäden).
- Bei $R_A = 0$ destabilisiert sich die Matrix: Das Konstrukt löst sich geordnet in feinen Kristallstaub auf, und alle getragenen Gegenstände des Lastenträgers verbleiben in einer verschlossenen Notfallkapsel am Boden.
- $R_A$ regeneriert sich an Labor-Harmoniealtären, durch Trinken destillierter Elixiere (*Aqua Aetheria*) oder durch passive Meditation.

---

## 4. Formulas

### 4.1 Maximale Konstrukt-Armeegröße ($N_{active}$)
Die Anzahl gleichzeitig aktiver Begleiter berechnet sich nach dem Alchemie-Fertigkeitslevel $L_{Spagyrik} \in [1, 99]$:
$$N_{active} = 1 + \left\lfloor \frac{L_{Spagyrik}}{20} \right\rfloor + B_{Perk}$$
- Level 1–19: 1 Konstrukt
- Level 20–39: 2 Konstrukte
- Level 40–59: 3 Konstrukte
- Level 60–79: 4 Konstrukte
- Level 80–99: 5 Konstrukte
- Level 99 + Grandmaster Perk: **Bis zu 6 aktive Konstrukte gleichzeitig (Auxiliar-Armee)**.

### 4.2 Aetherische Resonanz-Drainrate ($\dot{R}_{A}$)
Kontinuierlicher Abzug pro Sekunde für das $i$-te aktive Konstrukt:
$$\dot{R}_{A, i} = \left( R_{base} \cdot (\text{Tier}_i)^{1.35} \cdot \left(0.5 + 0.5 \cdot \frac{M_{load}}{M_{max}}\right) \right) \cdot (1.0 - \eta_{Fokus})$$
- $R_{base} = 0.40\,\text{Punkte/s}$
- $\text{Tier}_i \in \{1, 2, 3, 4, 5\}$
- $M_{load} / M_{max} \in [0.0, 1.0]$: Lastverhältnis des Trägers
- $\eta_{Fokus} \in [0.0, 0.50]$: Geistiger Fokuswert und Ausrüstungs-Boni des Spielers.

### 4.3 Konstrukt-Lebenspunkte & Barrierehärte ($HP_{matrix}$)
Die physische Haltbarkeit des Gefäßes basiert auf der chemischen Reinheit des *Astralen Vitriolsalzes*:
$$HP_{matrix} = HP_{base} \cdot \text{Tier} \cdot \left(1.0 + \frac{Reinheit_{Vitriol}}{100.0}\right) \cdot M_{Vessel}$$
- $HP_{base} = 200.0\,\text{HP}$
- $Reinheit_{Vitriol} \in [50.0, 100.0]\%$
- $M_{Vessel}$: Borosilikat ($1.0$), Quarzglas ($1.4$), Glockenbronze ($2.2$).

---

## 5. Edge Cases

1. **Gleichzeitige Zerstörung mehrerer Konstrukte**:
   - Wenn eine Explosion mehrere Konstrukte zerschlägt, entweicht kein giftiges Gas; die Matrix fängt die chemischen Primes in einer inerten Salzverkrustung ab, um den Alchemisten nicht zu vergiften.
2. **Kryo-Nixie trifft auf Azurschwefel-Feuer**:
   - Berühren sich ein Cryo-Nixie und ein Pyrosol Salamander in unmittelbarer Nähe ($< 1\,\text{m}$), heben sich ihre thermischen Auren gegenseitig auf, was zu starker Wasserdampfentwicklung (Sichtbehinderung) führt, ohne Schaden anzurichten.
3. **Abklingen der Resonanz in Kampfzonen**:
   - Erreicht $R_A$ im Gefecht 0, wird ein 3-sekündiger Notfall-Alarmton ausgelöst. Die Konstrukte schützen in den letzten 3 Sekunden den Spieler mit ihrem Körper als Deckung, bevor sie sich in unbedenklichen Inert-Sand auflösen.
4. **Traglast-Überladung bei Gebietswechsel**:
   - Wechselt der Spieler durch ein Portal oder eine Ladezone, während ein Vitreous Carrier aktiv ist, teleportiert das Konstrukt automatisch mit; der Inhalt der 30 Inventarslots bleibt intakt und synchronisiert.

---

## 6. Dependencies

- **Skill Progression Subsystem** (`USkillProgressionSubsystem`): Berechnet das Spagyrik-Fertigkeitslevel ($1-99$) und schaltet Rezepte für höhere Konstrukt-Tiers frei.
- **Gameplay Ability System** (`ULabcraftAttributeSet`): Verwaltet das $R_A$-Resonanzattribut, Regenerationsraten und Cooldowns für Incantation Ampoules.
- **Glassware Physics & Container DAG** (`AGlasswareItemActor`): Physische Anima-Matrix-Flaschen erben alle Stoß- und Druckberechnungen.
- **World Chemistry & Corrosion** (`AChemicalSubstrateActor`): Alkahest-Schwärme und Pyrosol-Salamander interagieren direkt mit Bodenflächen, Säurespritzern und Gitterrosten.
- **Environmental Plume Dispersion** (`UEnvironmentalPlumeManager`): Astrale Skryer lesen die 3D-Gaussian-Puff-Konzentrationswerte aus und Cryo-Nixies kondensieren Giftwolken.

---

## 7. Tuning Knobs

| Parameter | Standardwert | Gültiger Bereich | Auswirkung auf das Gameplay |
|---|---|---|---|
| `SpagyricBaseDrainRate` | $0.40\,\text{pts/s}$ | $0.10 - 2.00$ | Grundsätzliche Dauer, wie lange Konstrukte ohne Nachtanken aktiv bleiben |
| `CarrierSlotCapacityTier1` | 10 Slots | $5 - 15$ | Transportkapazität des einfachen Lastenträgers |
| `CarrierSlotCapacityTier5` | 30 Slots | $20 - 50$ | Transportkapazität des Meister-Lastenträgers |
| `CryoQuenchRate_K_per_s` | $150.0\,\text{K/s}$ | $50.0 - 500.0$ | Geschwindigkeit, mit der Cryo-Nixie thermische Reaktoren abkühlt |
| `AzureFlameTemperature_K` | $2200.0\,\text{K}$ | $1500.0 - 3000.0$ | Flammentemperatur des Pyrosol Salamanders |
| `EMPStunDurationSeconds` | $4.0\,\text{s}$ | $1.0 - 10.0$ | Lähmungsdauer gegnerischer Automaten durch Galvanischen Golem |
| `MaxSummonArmyGrandmaster` | 6 Einheiten | $3 - 10$ | Maximale Begleiteranzahl bei Level 99 |

---

## 8. Acceptance Criteria

1. **Matrix Crafting Check**: An einem Spagyrik-Tiegel lässt sich aus *Vulkanischem Azurschwefel*, *Rotem Quecksilber* und *Astralem Vitriolsalz* eine Anima-Matrixflasche herstellen.
2. **Summon Spawning**: Das Zerschlagen oder Aktivieren der Flasche spawnt den gewählten Konstrukt-Actor im Umkreis von $2.0\,\text{m}$ vor dem Spieler mit aktivem NavMesh-Pathfinding.
3. **Resonance Upkeep Tick**: Ein aktiver Vitreous Carrier entzieht dem Attribut `AethericResonance` jede Sekunde exakt den nach Formel 4.2 berechneten Betrag.
4. **Despawn on Zero Resonance**: Fällt `AethericResonance` auf $0.0$, despawnt das Konstrukt unter Abspielen eines Zerfalls-Partikeleffekts und hinterlässt eine Notfallkapsel für gelagerte Gegenstände.
5. **Ampoule Ability Execution**: Das Verbrauchen einer Ampulle löst die systemspezifische Spezialfähigkeit (z. B. 360-Grad Azurschwefel-Flammenring) aus und setzt den entsprechenden Gameplay-Tag Cooldown.
6. **Open World Following AI**: Der Begleiter folgt dem Alchemisten auf Schritt und Tritt, meidet Gefahrenbereiche mit $PPM > 50$ (sofern nicht säureresistent) und hilft autonom bei Laborarbeiten.
