# ADR-0006: Three-Track Safety, Contamination & Incident Resolution Architecture

## Status
Accepted

## Date
2026-11-19

## Last Verified
2026-11-19

## Decision Makers
- Technical Director (Architecture & Engine Boundaries)
- Systems Designer (Safety & Incident Progression)
- Gameplay Programmer (Injury Conditions & PPE Physics)

## Summary
Solves the challenge of simulating laboratory accidents and hazardous exposures without collapsing player consequences into a punitive "health bar" or permanent death. Decides to implement an authoritative three-track simulation architecture (Contamination, Injury, and Facility Incident tracks) executed via a deterministic, atomic transaction pipeline (`FSafetyEventResolutionPipeline`) that evaluates species-specific chemical toxicity, corrosive contact curves, multiplicative PPE barrier stacks, and recoverable medical treatment pathways.

## Engine Compatibility

| Field | Value |
|-------|-------|
| **Engine** | Unreal Engine 5.4.4 (target) / 5.8 (reference) |
| **Domain** | Gameplay / Simulation |
| **Layer** | Feature |
| **Knowledge Risk** | LOW |
| **References Consulted** | `docs/engine-reference/unreal/VERSION.md`, `Source/LabcraftReactionEngine/Public/Kinetics/KineticIntegrator.h`, `design/gdd/safety-accidents.md` |
| **Post-Cutoff APIs Used** | None (pure ISO C++20 structures, Gameplay Tags, UWorldSubsystem) |
| **Verification Required** | Deterministic resolution ordering across save/load, zero cross-track leakage (decontamination does not heal wounds), multiplicative PPE attenuation ($P_{eff} = 1 - \prod(1 - B_i)$), and guaranteed no-game-over triage recovery |

## ADR Dependencies

| Field | Value |
|-------|-------|
| **Depends On** | ADR-0001 (Pure C++ Numerical Kinetic Solver), ADR-0002 (ASTM Glassware Joint DAG), ADR-0003 (Dual-Resource Inventory), ADR-0005 (Thermodynamics & Phase Equilibrium) |
| **Enables** | Epic: `safety-accidents`, Sprint 002 |
| **Blocks** | Epic `safety-accidents` implementation stories |
| **Ordering Note** | Consumes thermal runaway, overpressure, and fracture events from `ReactionEngine` and `GlasswarePhysics` |

## Context

### Problem Statement
In authentic chemistry simulation, chemical mishaps (thermal runaways, glassware implosions, toxic gas evolutions, acid splashes) are inevitable learning opportunities. Traditional game mechanics reduce these events to either instant "Game Over" deaths or generic health point (HP) subtractions. This completely destroys player exploration, creates fear of experimentation, and obscures real chemical cause-and-effect (e.g. skin contact vs. inhalation toxicity, PPE barrier penetration, and surface contamination transfer).

### Current State
`ReactionEngine` computes thermal runaway and vessel overpressure; `GlasswarePhysics` computes thermal shock shattering; `InventorySystem` tracks reagent masses. However, when a vessel ruptures, there is no standardized framework to determine how chemical droplets land on player hands vs. lab coats, how toxic plumes affect unmasked lungs, how spills damage flooring and fume hoods, or how players seek triage and decontamination.

### Constraints
- **Independent State Tracks**: Contamination, bodily injury, and facility damage must remain strictly orthogonal. Decontaminating a glove must never heal an acid burn; repairing a fume hood must not clear floor puddle residue.
- **No Game Over / No Player Death**: Severe accidents must result in immersive recovery protocols (emergency eyewash/shower, clinic treatment, temporary debuffs, cosmetic scar penalties), never reloading save games.
- **Deterministic Resolution**: Given an identical safety event and equipped PPE state, resolution must be 100% deterministic across client and server.
- **Zero Heap Allocations on Hot Path**: The safety event evaluation pipeline must not allocate dynamic memory during tick evaluations.

### Requirements
- **TR-safety-001 - TR-safety-004**: Model three contamination categories, six injury conditions, five facility damage modes, and guaranteed recoverable failure.
- **TR-safety-005 - TR-safety-008**: Realize event rate formulas, multiplicative PPE barrier stacking, and event duration decay.
- **TR-safety-009 - TR-safety-018**: Realize atomic resolution order, species-specific toxicity thresholds, corrosive contact curves, and facility incident lifecycles.

## Decision

We decide to architect `LabcraftSafetySystem` as a dedicated subsystem and C++ transaction pipeline within `Source/Labcraft/`:

```
+-------------------------------------------------------------------------------+
|                        UReactionEngineSubsystem / Glassware                   |
|           (Overpressure, Exothermic Runaway, Fracture, Outflow)               |
+-------------------------------------------------------------------------------+
                                       |
                                       v
+-------------------------------------------------------------------------------+
|                       FSafetyEventResolutionPipeline                          |
|  1. Validate Payload & Resolve Chemical Species IDs                           |
|  2. Snapshot Player Body Zones, Active PPE Layers, Engineering Controls       |
|  3. Atomic Transaction Dispatch                                               |
+-------------------------------------------------------------------------------+
           |                                |                               |
           v                                v                               v
+--------------------+            +--------------------+          +--------------------+
| Contamination Track|            |    Injury Track    |          |   Facility Track   |
| - Chemical Residue |            | - Thermal Burns    |          | - Fume Hood Loss   |
| - Biological Toxin |            | - Acid/Base Etch   |          | - Glass Fracture   |
| - Radioactive Salt |            | - Vapor Inhalation |          | - Floor Spill Pool |
| - Transfer Matrix  |            | - Eye / Laceration |          | - Active Runaway   |
+--------------------+            +--------------------+          +--------------------+
           \                                |                               /
            +-------------------------------+------------------------------+
                                            v
                         +-------------------------------------+
                         |      Recovery & Triage System       |
                         | - Safety Shower / Eyewash (Flush)   |
                         | - Chemical Neutralizer Application  |
                         | - Clinic / Hospital Treatment Step  |
                         +-------------------------------------+
```

### Key Interfaces

```cpp
UENUM(BlueprintType)
enum class EChemicalExposureRoute : uint8
{
    DermalDirect,
    DermalAerosol,
    InhalationVapor,
    OcularSplash,
    LacerationPuncture
};

UENUM(BlueprintType)
enum class EInjuryConditionType : uint8
{
    ThermalBurn,
    ChemicalCorrosion,
    InhalationInjury,
    OcularTrauma,
    GlassLaceration,
    AcuteSystemicToxicity
};

UENUM(BlueprintType)
enum class EFacilityDamageType : uint8
{
    GlasswareRupture,
    FumeHoodExhaustFailure,
    WorksurfaceCorrosion,
    FloorChemicalPuddle,
    ThermalRunawayFire
};

struct FSafetyEventPayload
{
    int64 EventID;
    int64 TimestampTick;
    FVector WorldLocation;
    TArray<FChemicalMolarFraction> Species;
    double TemperatureKelvin;
    double OverpressureBar;
    double PlumeVolumeLiters;
    EChemicalExposureRoute PrimaryRoute;
};

struct FPPEBarrierDefinition
{
    FGameplayTag PPEIdentifier;
    double DermalAttenuation;      // e.g. 0.95 for Nitrile, 0.99 for Butyl
    double VaporAttenuation;       // e.g. 0.99 for Half-Mask ABEK1
    double SplashAttenuation;      // e.g. 0.98 for Goggles
    double ThermalInsulationK;     // Max temp gradient resisted
    double DurabilitySeconds;      // Breakthrough time under corrosive load
    double CurrentIntegrity;       // 0.0 to 1.0
};

class LABCRAFT_API FSafetyEventResolutionPipeline
{
public:
    static void ResolveSafetyEvent(
        const FSafetyEventPayload& Payload,
        const TArray<FPPEBarrierDefinition>& EquippedPPE,
        bool bInsideFumeHoodSashClosed,
        class USafetyStateComponent* TargetPlayerSafety,
        class AFacilityIncidentManager* FacilityManager);

    static double ComputeMultiplicativeBarrier(
        const TArray<double>& AttenuationFactors);

    static double EvaluateCorrosiveContactDamage(
        double AcidBaseSeverity,
        double ExposureDurationSeconds,
        double ConcentrationMolar);
};
```

### Implementation Guidelines
- **Strict Track Isolation**: Logic must never deduct HP from an injury condition to represent contamination, or vice versa.
- **Snapshot Immutability**: All player positions, PPE integrity states, and fume hood sash positions must be snapshotted at event onset; later damage cannot retroactively alter the initial exposure calculation.
- **No Player Death**: When injury severity reaches maximum thresholds ($Severity = 100$), the player character transitions to `EPlayerConsciousnessState::Incapacitated`, triggering the Emergency Autonomous Responder (hospital transport, skill XP bank deduction, cosmetic scar addition), never a level restart.
- **Deterministic Hash**: Every safety transaction must emit an auditable 64-bit event hash for telemetry and replay validation.

## Alternatives Considered

### Alternative 1: Traditional HP Bar and Instant Death
- **Description**: Exposing player to acids or explosions directly depletes a 100-point Health Bar; reaching 0 triggers a death screen and save reload.
- **Pros**: Familiar RPG convention, simple to implement.
- **Cons**: Destroys player willingness to experiment; fails to teach actual laboratory safety concepts; creates punitive frustration.
- **Rejection Reason**: Violates the foundational design pillar of "Recoverable Failure".

### Alternative 2: Scripted Single-Animation Trigger Accidents
- **Description**: When temperature exceeds 400 K, play a canned explosion VFX and spawn a static broken mesh without calculating exposure or contamination.
- **Pros**: Fast visual implementation.
- **Cons**: Disconnects from real physical chemistry; ignores whether gloves or face shields were worn.
- **Rejection Reason**: Completely incompatible with the first-principles simulation goals of Labcraft.

## Consequences

### Positive
- **Deep Educational & Gameplay Immersion**: Players learn the true value of appropriate PPE (e.g. nitrile vs. butyl gloves against dichloromethane) and engineering controls.
- **Engaging Failure Loop**: Laboratory disasters become memorable narrative moments requiring active triage and cleanup rather than session interruptions.
- **Modular Extensibility**: New chemical species, PPE types, and incident categories can be introduced via data tables without changing core engine code.

### Negative
- **Data Authoring Scope**: Requires curating dermal, ocular, and inhalation toxicity parameters across chemical hazard classes.

## Risks

| Risk | Mitigation |
|------|------------|
| **Cascading Incident Overload** | Multiple simultaneous fires/spills could degrade frame rate; mitigated by spatial pooling and capping active incident ticking to 20 concurrent nodes per facility cell. |
| **Player Frustration from Lingering Debuffs** | Injury debuffs (e.g. hand tremor affecting pipette dexterity) are strictly time-bounded and rapidly remediated by applying correct first-aid items (burn gel, neutralization wash). |

## GDD Requirements Addressed

| GDD System | Requirement | How This ADR Addresses It |
|------------|-------------|--------------------------|
| `safety-accidents.md` | §1.1 Contamination Three Categories (`TR-safety-001`) | Implements distinct chemical, biological, and radiological carrier deposit tracks. |
| `safety-accidents.md` | §1.2 Injury All Types (`TR-safety-002`) | Establishes 6 independent injury conditions with severity, debuffs, and recovery states. |
| `safety-accidents.md` | §1.3 Facility All Types (`TR-safety-003`) | Defines glassware rupture, hood exhaust failure, surface corrosion, spills, and fires. |
| `safety-accidents.md` | §1.4 Recovery No Game Over (`TR-safety-004`) | Implements clinic/hospital triage, emergency flush stations, and scar cosmetic penalty. |
| `safety-accidents.md` | §1.6 PPE Multiplicative Stack (`TR-safety-006`) | Implements $P_{eff} = 1 - \prod (1 - B_i)$ multi-layer barrier attenuation. |
| `safety-accidents.md` | §3.2 Safety Event Resolution Order (`TR-safety-010`) | Establishes 7-step atomic transaction pipeline for safety events. |
| `safety-accidents.md` | §3.6 Corrosive Contact Curve (`TR-safety-014`) | Defines logarithmic acid-base tissue etching rate equation. |

## Performance Implications
- **CPU**: < 0.1 ms per safety event resolution; incident tracking updates at 10 Hz with spatial sleep culling.
- **Memory**: < 256 KB memory footprint for active player safety state and facility incident queues.
- **Load Time**: Negligible (< 1 ms); serialized with standard Actor component save data.
- **Network**: Replicates safety event RPCs and discrete player condition tags using bit-packed Enums.

## Migration Plan
1. Add `Source/Labcraft/Public/Safety/SafetyTypes.h` and `Source/Labcraft/Private/Safety/SafetyEventPipeline.cpp`.
2. Implement `USafetyStateComponent` on the player character actor.
3. Wire thermal shock fracture events in `UGlasswareComponent` and thermal runaway events in `UReactionEngineSubsystem` to dispatch `FSafetyEventPayload`.
4. Create test suite in `Source/Labcraft/Private/Tests/SafetyAccidentsTest.cpp`.

## Validation Criteria
- **Track Independence**: Applying a chemical wash to clear skin contamination leaves chemical burn injury severity and debuffs 100% unaltered.
- **PPE Attenuation Accuracy**: Stacking safety glasses ($B_1 = 0.80$) and face shield ($B_2 = 0.90$) produces effective splash barrier $P_{eff} = 1 - (1 - 0.80)(1 - 0.90) = 0.98 \pm 10^{-5}$.
- **Triage Recovery**: When lethal chemical exposure occurs, the player state safely transitions to Incapacitated, transports to clinic, and restores baseline mobility without game crashes.

## Related
- **Depends On**: `docs/architecture/adr-0001-pure-cpp-kinetic-solver.md`, `docs/architecture/adr-0002-astm-glassware-joint-dag.md`, `docs/architecture/adr-0003-dual-resource-inventory-molar-accounting.md`, `docs/architecture/adr-0005-thermodynamics-phase-equilibrium.md`
- **Related ADRs**: None
- **Design Specifications**: `design/gdd/safety-accidents.md`, `design/gdd/world-chemistry.md`
