# Game Design Document: Spagyric Anima Summoning & Auxiliary Entities

> **System**: Spagyric Anima Summoning & Auxiliary Alchemical Constructs  
> **Category**: Gameplay / RPG Progression / Companion AI  
> **Status**: Approved  
> **Layer**: Feature / RPG  
> **Workflow Rigor**: Full (All 8 Mandated Sections)  

---

## 1. Overview

Spagyric Anima Summoning is the advanced alchemical discipline of distilling metaphysical vitality—the three Philosophical Primes: *Sulfur* (Soul/Volatiles), *Mercury* (Mind/Spirit/Solvent), and *Salt* (Body/Ash/Matrix)—from raw chemical reagents and binding them into physical vessel matrices. The resulting entities range from micro-homunculi lab assistants (Beasts of Burden carrying hazardous reagent flasks) to elemental thermal guardians (quelling fires or accelerating endothermic refluxes) and autonomous clockwork-galvanic auxiliary strike golems that defend field research sites against contamination and hostile incursions. The system adapts proven gathering/support/combat paradigms from classic progression RPGs into a scientifically grounded, reagent-driven alchemical framework.

---

## 2. Player Fantasy

The player embodies a master Alchemist-Scientist who is never alone in the laboratory or hazardous field expeditions. In the lab, small vitreous homunculi scurrying across benches steady vibrating condenser columns, carry heavy lead isotope pigs, and inject titrants on command. In hostile open-world anomaly zones or clandestine raid encounters, the alchemist breaks sealed amber flask matrices on the ground, summoning an auxiliary army of pyrosol salamanders and galvanic bronze golems that hold perimeter defensive lines, screen toxic vapor plumes, and execute synchronized catalytic burst abilities.

---

## 3. Detailed Rules

### 3.1 The Three Primes & Matrix Infusion
To summon an entity, the player must craft an **Anima Matrix** at a specialized **Spagyric Crucible Workstation** (analogous to an infusion obelisk):
1. **Matrix Flask**: Borosilicate, Quartz, or Heavy Brass container lined with inert fluoropolymer.
2. **Catalytic Core (Prime)**:
   - *Sublimated Sulfur* (Soul): Dictates attack power, offensive flame, and corrosive potency.
   - *Philosophical Mercury* (Spirit): Dictates AI perception, sensory radius, and autonomous decision speed.
   - *Fixed Salt* (Matrix): Dictates physical durability, mass capacity, and containment hitpoints.
3. **Secondary Chemical Reagent**: The specific chemical precursor that determines the construct's species and specialization (e.g. liquid nitrogen for Cryo-Nixie, copper sulfate for Galvanic Sentry, phosphorus for Pyrosol Salamander).

### 3.2 Auxiliary Construct Classifications
Constructs are categorized into three operational classes:

| Class | Construct Example | Primary Function | Laboratory Utility | Combat / Field Utility |
|---|---|---|---|---|
| **Beast of Burden (Logistics)** | *Vitreous Carrier Homunculus* | Auxiliary Inventory | Holds up to 30 inventory slots; suspends volatile solvents safely | Evacuates high-value samples during lab evacuations |
| **Environmental Stabilizer (Utility)** | *Cryo-Nixie / Pyrosol Salamander* | Thermodynamic Control | Quenches runaway exotherms (< 50 K/s) or preheats mantles | Freezes water/liquid obstacles or incinerates bio-hazards |
| **Auxiliary Sentry (Combat Army)** | *Galvanic Clockwork Automaton* | Tactical Frontline Defense | Transports 150 kg equipment; operates heavy mechanical valves | Deploys ballistic shield barrier; electrocutes hostile intruders |
| **Catalytic Swarm (Assault)** | *Alkahest Acidic Nanite Swarm* | Perimeter Liquefaction | Accelerates bulk digestion reactions by 400% | Swarms enemy vehicles/armor, causing rapid Arrhenius perforation |

### 3.3 Active Incantation Ampoules (Scroll Mechanics)
Every construct species possesses a unique active ability triggered by expending a consumable **Reagent Ampoule** from the player's quick-belt:
- *Vitreous Carrier*: **Emergency Flask Stash** — Instantly transfers all currently held unbanked glassware into secure suspended fluid pocket.
- *Pyrosol Salamander*: **Thermal Flashback** — Emits a 360-degree radiant heat wave ($1800\,\text{K}$ for 0.5 s), neutralizing active bio-contaminants and combusting flammable gas plumes.
- *Cryo-Nixie*: **Absolute Zero Quench** — Instantly reduces adjacent vessel or puddle temperature to $77\,\text{K}$, halting runaway decomposition.
- *Galvanic Automaton*: **Electrolytic EMP Pulse** — Disables enemy electrical sensors, trips breaker switches, and stuns mechanical constructs for 4.0 seconds.

### 3.4 Harmonic Resonance Points ($R_A$) & Upkeep
Maintaining summoned entities consumes the player's **Aetheric Resonance ($R_A$)**.
- Total $R_A$ scales with the player's *Spagyric Mastery Tier* and equipped resonant crystal jewelry.
- Each active summon drains $R_A$ continuously at rate $\dot{R}_A$ based on entity tier and mass.
- If $R_A$ reaches zero, summoned entities destabilize: their vessel matrices shatter, releasing harmless inert vapor, and they despawn.
- $R_A$ is replenished by imbibing distilled elixirs (e.g. *Aqua Vitae*, *Tincture of Gold*) or meditating at an energized laboratory harmonic altar.

---

## 4. Formulas

### 4.1 Maximum Active Constructs (Swarm Cap)
The total number of concurrent active entities $N_{active}$ a player can control is governed by their *Discipline Mastery Tier* in Spagyric Alchemy ($M_{tier} \in \{1, 2, 3, 4, 5\}$):
$$N_{active} = 1 + \left\lfloor \frac{M_{tier} - 1}{2} \right\rfloor + B_{perk}$$
where $B_{perk}$ is bonus capacity from GAS perk unlocks ($[0, 2]$). At Tier 5 (Grandmaster) with perks, an alchemist commands an auxiliary squad of up to **5 constructs**.

### 4.2 Aetheric Resonance Drain Rate ($\dot{R}_A$)
Continuous upkeep drain per second for entity $i$:
$$\dot{R}_{A, i} = \left( R_{base} \cdot \text{Tier}_i^{1.4} \cdot \left(\frac{M_{load}}{M_{max}} + 0.5\right) \right) \cdot (1.0 - \eta_{efficiency})$$
where:
- $R_{base} = 0.50\,\text{points/second}$
- $\text{Tier}_i \in \{1, 2, 3, 4, 5\}$
- $M_{load} / M_{max}$ is fraction of carrier capacity filled ($0.0 \le \text{ratio} \le 1.0$)
- $\eta_{efficiency} \in [0.0, 0.40]$ is player's harmonic conservation stat.

### 4.3 Construct Durability & Armor Rating
The construct's physical integrity hitpoints $HP_{construct}$:
$$HP_{construct} = HP_{base} \cdot \text{Tier} \cdot \left(1.0 + \frac{Purity_{Salt}}{100.0}\right)$$
where $HP_{base} = 150.0\,\text{HP}$ and $Purity_{Salt}$ is the chemical purity percentage of the Fixed Salt reagent used during matrix infusion ($[0.0, 100.0]\%$).

---

## 5. Edge Cases

1. **Player Death / Clinic Triage Evacuation**:
   - If the player suffers catastrophic injury and is evacuated by emergency triage, all active summons are immediately dismissed back into their dormant flask matrices.
   - Reagents held by a *Beast of Burden* homunculus are not lost; the homunculus drops a sealed **Emergency Sample Capsule** at the triage bay recovery locker.
2. **Hazardous Environment Cross-Contamination**:
   - If a *Cryo-Nixie* (liquid nitrogen temperature) touches a hot concentrated acid pool, the sudden Leidenfrost thermal shock vaporizes the puddle, creating an immediate pressurized toxic aerosol puff ($NO_2/Cl_2$) that triggers atmospheric dispersion.
3. **Resonance Depletion during Combat**:
   - When $R_A$ hits 0 mid-combat, constructs do not turn hostile; they emit a 2-second visual warning flare (crystallizing core) and dissolve safely into benign glass dust.

---

## 6. Dependencies

- **Skill Progression Subsystem** (`USkillProgressionSubsystem`): Dictates Spagyric Alchemy mastery tier and unlocks matrix recipes.
- **Gameplay Ability System** (`ULabcraftAttributeSet`): Governs player max resonance pool and efficiency modifiers.
- **Glassware Physics & Container DAG** (`AGlasswareItemActor`): Manages physical storage capsules and carrier inventory slots.
- **Safety & Triage Subsystem** (`UEmergencyTriageSubsystem`): Intercepts construct behavior upon player trauma.
- **World Chemistry Plume Manager** (`UEnvironmentalPlumeManager`): Receives vapor emissions from construct thermal shocks.

---

## 7. Tuning Knobs

| Parameter | Type | Default | Valid Range | Gameplay Effect |
|---|---|---|---|---|
| `BaseResonancePool` | float | 100.0 | $50.0 - 500.0$ | Base duration before player must recharge aetheric points |
| `SummonCastTimeSeconds` | float | 2.5 s | $0.5 - 10.0\text{ s}$ | Invocation delay when breaking an anima flask matrix |
| `AmpouleCooldownSeconds` | float | 15.0 s | $3.0 - 60.0\text{ s}$ | Cooldown between construct burst abilities |
| `CarrierMaxWeightKG` | float | 75.0 kg | $20.0 - 250.0\text{ kg}$ | Maximum carry limit for Beast of Burden homunculi |
| `ThermalAuraRadiusCM` | float | 250.0 cm | $50.0 - 1000.0\text{ cm}$ | Radiant heat/cold zone radius around elemental familiars |

---

## 8. Acceptance Criteria

1. **Matrix Crafting Integrity**: Infusing Sulfur, Mercury, and Salt reagents at a crucible actor generates an inventory item `FAnimaMatrixItem` with correct species tags and purity-scaled stats.
2. **Summon Spawning & Attachment**: Deploying an Anima Matrix spawns the corresponding `AAlchemicalConstructActor` with smooth spatial spring-damper following and collision navigation.
3. **Resonance Drain Accuracy**: Active constructs deplete player $R_A$ at rate matching Equation 4.2 ($\pm 2\%$ tolerance); reaching 0 $R_A$ safely despawns all active constructs.
4. **Beast of Burden Inventory**: Transferring reagents into a Vitreous Carrier correctly updates weight and prevents player encumbrance penalties.
5. **Incantation Ampoule Execution**: Triggering an ampoule executes the construct's special ability, deducts the ampoule item, and applies the cooldown tag (`Cooldown.Construct.Ability`).
