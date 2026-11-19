# Athanor Ascension: Labcraft — Autonomous Master Implementation Plan
**Reference Date**: 2026-11-19  
**Status**: ACTIVE & AUTONOMOUS  
**Scope**: 80 Comprehensive Technical Tasks across Sprint 003, Full 84-Laboratory Apparatus Systems, World Chemistry Substrates, and Character RPG Architecture.

---

## Part I: Sprint 003 — Skill Progression & GAS Mastery (Tasks 1–20)

### Story 001: 14-Discipline Trees, Mastery Tiers & Prerequisite Hierarchy
- [x] 01. Author `Source/Labcraft/Public/Progression/SkillProgressionTypes.h`: Define `EDisciplineSkillTree` with all 14 disciplines.
- [x] 02. Define `EDisciplineMasteryTier` (Novice = 1 to Grandmaster = 5) and tier metadata structs in `SkillProgressionTypes.h`.
- [x] 03. Define `FDisciplineProgressRecord` tracking banked XP, unbanked XP, active tier, and unlocked perk tags.
- [x] 04. Author `Source/Labcraft/Public/Progression/SkillProgressionSubsystem.h`: GameInstance Subsystem managing 14 progression states.
- [x] 05. Author `Source/Labcraft/Private/Progression/SkillProgressionSubsystem.cpp`: Initialization of all 14 trees at Tier 1 (Novice) with 0 XP.
- [x] 06. Implement monotonic prerequisite validator `CanAdvanceTier(Discipline, TargetTier)` requiring previous tier completion.
- [x] 07. Implement credential tag requirement check (e.g. `Credential.Radiochemistry.Adept`) for tier advancement.
- [x] 08. Implement strict cross-discipline isolation ensuring zero state spillover between independent disciplines.
- [x] 09. Author `Source/Labcraft/Private/Tests/SkillProgressionHierarchyTest.cpp` with 5 automated unit tests (`TC-SKILL-001-A` through `TC-SKILL-001-E`).
- [x] 10. Update `story-001-discipline-trees-tier-hierarchy.md` to Complete status.

### Story 002: Reaction Quality Evaluation Engine & Exponential XP Curves
- [x] 11. Author `Source/Labcraft/Public/Progression/ReactionQualityEvaluator.h`: Pure C++ static mathematical library.
- [x] 12. Author `Source/Labcraft/Private/Progression/ReactionQualityEvaluator.cpp`: Implement $Q = 0.40Y + 0.30P + 0.15S + 0.10N + 0.05E$.
- [x] 13. Implement input boundary clamping to $[0.0, 100.0]$ with NaN and Infinity sanitization.
- [x] 14. Implement raw XP calculation: $X_{raw} = B \cdot (Q / 100.0) \cdot D \cdot M$ with difficulty weights $D \in [0.5, 2.0]$.
- [x] 15. Implement exponential tier threshold evaluator ($T_1=1k, T_2=5k, T_3=25k, T_4=100k, T_5=500k$).
- [x] 16. Author `Source/Labcraft/Private/Tests/ReactionQualityXPCurveTest.cpp` with 6 automated tests (`TC-SKILL-002-A` through `TC-SKILL-002-F`).
- [x] 17. Update `story-002-reaction-quality-xp-curves.md` to Complete status.

### Story 003: Gameplay Ability System (GAS) Perks, Attributes & Tier Abilities
- [x] 18. Author `Source/Labcraft/Public/Progression/LabcraftAttributeSet.h`: Core GAS attribute set for chemistry RPG stats.
- [x] 19. Author `Source/Labcraft/Private/Progression/LabcraftAttributeSet.cpp`: Implement attributes with clamp guards (`DisciplineXPModifier`, `InventorySlotBonus`, `YieldRetentionBonus`, `PipettingPrecision`).
- [x] 20. Author `Source/Labcraft/Public/Progression/SkillProgressionComponent.h` & `Private/SkillProgressionComponent.cpp`: Actor component bridging character to `UAbilitySystemComponent`.
- [x] 21. Implement tier passive buff applicator (+10% to +50% XP, +1 to +5 slots, +10% to +40% yield retention).
- [x] 22. Implement active experimental ability execution and cooldown Gameplay Tag management (`Cooldown.Ability.*`).
- [x] 23. Author `Source/Labcraft/Private/Tests/SkillProgressionGASTest.cpp` with 5 automated unit tests (`TC-SKILL-003-A` through `TC-SKILL-003-E`).
- [x] 24. Update `story-003-gas-ability-attribute-perks.md` to Complete status.

### Story 004: Unbanked XP State Machine, Laboratory Banking & Respec Reallocation
- [x] 25. Author `Source/Labcraft/Public/Progression/LaboratoryTerminalActor.h`: Interactive laboratory desk/terminal actor.
- [x] 26. Author `Source/Labcraft/Private/Progression/LaboratoryTerminalActor.cpp`: Terminal interaction and banking logic.
- [x] 27. Implement atomic banking transfer moving 100% of `UnbankedXP` into permanent `BankedXP`.
- [x] 28. Implement hazard gating: reject banking if active `Hazard.Fire` or `Hazard.Corrosive` tags exist in the facility room.
- [x] 29. Wire `UEmergencyTriageSubsystem::ProcessEmergencyEvacuation` to deduct 10% from `UnbankedXP` while leaving `BankedXP` untouched.
- [x] 30. Implement full discipline perk respec: refund 100% of invested perk points and clear active gameplay perk tags.
- [x] 31. Author `Source/Labcraft/Private/Tests/SkillProgressionBankingTest.cpp` with 5 automated integration tests (`TC-SKILL-004-A` through `TC-SKILL-004-E`).
- [x] 32. Update `story-004-unbanked-xp-banking-respec.md` to Complete status.

---

## Part II: Full 84-Laboratory Apparatus & Workstation System (Tasks 33–55)

### Specialized Workstations & Infrastructure Actors
- [x] 33. Author `Source/Labcraft/Public/Laboratories/LabWorkstationTypes.h`: Workstation classes, utility connections, and environment ratings.
- [x] 34. Author `Source/Labcraft/Public/Laboratories/LabWorkstationActor.h`: Physical laboratory bench and workstation interactive base actor.
- [x] 35. Author `Source/Labcraft/Private/Laboratories/LabWorkstationActor.cpp`: Grid snap points, power/water/vacuum/gas utility lines, and tare scale binding.
- [x] 36. Author `Source/Labcraft/Public/Laboratories/ContainmentAtmosphereVolume.h`: Specialized volume actor governing ambient atmosphere.
- [x] 37. Author `Source/Labcraft/Private/Laboratories/ContainmentAtmosphereVolume.cpp`: Inert gas purge ($N_2$, $Ar$), vacuum draw down to $10^{-10}\,\text{mbar}$, and radiological air filtration.
- [x] 38. Implement Glovebox Workstation actor (`AGloveboxWorkstationActor`) with $H_2O / O_2 < 0.1\,\text{ppm}$ sensor monitoring and transfer antechamber.
- [x] 39. Implement Schlenk Line Workstation actor (`ASchlenkLineWorkstationActor`) with dual manifold (vacuum vs dry argon) and bubbler pressure regulation.
- [x] 40. Implement High-Pressure Autoclave Bunker actor (`AAutoclaveBunkerActor`) with blast door interlock and $350\,\text{bar}$ rupture disc pressure release.
- [x] 41. Implement Cryogenic Dilution Refrigerator Workstation actor (`ACryogenicWorkstationActor`) with liquid He/N2 boil-off cooling down to $10\,\text{mK}$.
- [x] 42. Implement Hot Cell Radioisotope Manipulator actor (`AHotCellManipulatorActor`) with lead-glass shielding and tele-operated robotic waldo arms.
- [x] 43. Implement Microfluidic Photolithography Station actor (`AMicrofluidicStationActor`) with PDMS spin-coater and UV exposure alignment.
- [x] 44. Implement Petrochemical Continuous Distillation Column actor (`ADistillationColumnActor`) with multi-tray reflux and temperature gradient controls.
- [x] 45. Implement Cleanroom Biosafety Level 4 Air Shower actor (`ABSL4AirShowerActor`) with positive pressure cascade and chemical decontamination mist cycle.
- [x] 46. Implement Spagyric Alchemical Athanor Furnace actor (`AAthanorFurnaceActor`) with continuous charcoal/calcination heat regulation up to $1500\,\text{K}$.
- [x] 47. Implement Archeological Micro-Spectroscopy Bench actor (`AArcheoSpectroscopyBenchActor`) with multi-spectral reflectance and non-destructive XRF.
- [x] 48. Implement Astrochemistry UHV Ice Deposition Chamber actor (`AAstrochemChamberActor`) with $10\,\text{K}$ cryocooler and quadrupole mass spectrometer.
- [x] 49. Implement Computational In Silico Modeling Terminal actor (`AInSilicoTerminalActor`) running DFT/ab initio orbital simulations.
- [x] 50. Author `Source/Labcraft/Public/Laboratories/SpecializedApparatusActor.h` & `Private/SpecializedApparatusActor.cpp`: Universal apparatus base class for specialized glassware, heaters, stirrers, pumps, and chillers.
- [x] 51. Implement digital sensor communication protocol linking apparatus actors to UMG display widgets.
- [x] 52. Implement power load breaker trips: overcurrent or cooling failure triggers emergency shutdown.
- [x] 53. Author `Source/Labcraft/Private/Tests/SpecializedWorkstationTest.cpp`: Automation suite verifying inert atmospheres, glovebox seals, and autoclave pressure interlocks.
- [x] 54. Author `Source/Labcraft/Private/Tests/SpecializedApparatusTest.cpp`: Automation suite verifying apparatus data streams, utility consumption, and safety cutoffs.
- [x] 55. Bind all 84 laboratory definitions in `ULaboratoryCatalogSubsystem` to their corresponding physical workstation layouts.

---

## Part III: World Chemistry & Environmental Reactions (Tasks 56–68)

### Substrate Spills, Runoff & Atmosphere Dynamics
- [x] 56. Author `Source/Labcraft/Public/WorldChemistry/WorldChemistryTypes.h`: Substrate material classes (Borosilicate, Epoxy, Stainless Steel, Concrete, Wood, Skin), corrosion resistances, and weathering parameters.
- [x] 57. Author `Source/Labcraft/Public/WorldChemistry/ChemicalSubstrateActor.h`: Interactive environmental substrate actor receiving chemical deposits.
- [x] 58. Author `Source/Labcraft/Private/WorldChemistry/ChemicalSubstrateActor.cpp`: Substrate thickness loss: $\frac{dh}{dt} = -k_{corr} \cdot [Acid]^n \cdot \exp(-E_a / RT)$.
- [x] 59. Implement concrete acid spalling: reaction of $HNO_3 / HCl$ with $CaCO_3$ producing $CO_2$ effervescence and structural degradation.
- [x] 60. Implement epoxy worksurface chemical resistance: impervious to weak acids, etching under prolonged hot nitric exposure.
- [x] 61. Author `Source/Labcraft/Public/WorldChemistry/EnvironmentalPlumeManager.h`: Volumetric toxic vapor dispersion manager.
- [x] 62. Author `Source/Labcraft/Private/WorldChemistry/EnvironmentalPlumeManager.cpp`: Gaussian puff atmospheric transport model ($\sigma_x, \sigma_y, \sigma_z$) driven by ambient HVAC airflow.
- [x] 63. Implement rainwater dilution dynamics: open-world precipitation washes outdoor spills with exponential concentration decay.
- [x] 64. Implement soil percolation and groundwater transport parameters for environmental runoff tracking.
- [x] 65. Author `Source/Labcraft/Private/Tests/ChemicalSubstrateCorrosionTest.cpp`: Automated unit tests for substrate etching rates and chemical compatibility.
- [x] 66. Author `Source/Labcraft/Private/Tests/EnvironmentalPlumeDispersionTest.cpp`: Automated unit tests for Gaussian puff plume transport and indoor HVAC dilution.
- [x] 67. Author `Source/Labcraft/Private/Tests/WorldChemistryIntegrationTest.cpp`: Integration tests verifying reaction spills interacting with multi-material floors.
- [x] 68. Create Epic and Story documentation for World Chemistry in `production/epics/world-chemistry/`.

---

## Part IV: Character RPG Mechanics & Physical Dexterity (Tasks 69–75)

### Ergonomics, Dexterity & Survival Loops
- [x] 69. Author `Source/Labcraft/Public/Character/LabcraftRPGTypes.h`: Finger fitness, grip fatigue, pipette tremor, and reputation alignment metrics.
- [x] 70. Author `Source/Labcraft/Public/Character/PhysicalDexterityComponent.h`: Component computing physical pipetting error as a function of stamina and injury debuffs.
- [x] 71. Author `Source/Labcraft/Private/Character/PhysicalDexterityComponent.cpp`: Implement procedural tremor noise applied to pipette meniscus alignment.
- [x] 72. Implement grip fatigue decay during sustained manipulation of heavy Dewar flasks and lead containers.
- [x] 73. Implement reputation alignment tracking: Academic Rigor vs Clandestine Discretion vs Industrial Commercialization.
- [x] 74. Author `Source/Labcraft/Private/Tests/PhysicalDexterityTest.cpp`: Automated unit tests for tremor jitter generation and stamina fatigue curves.
- [x] 75. Wire physical dexterity parameters into `ULabcraftInventoryComponent` for encumbrance and transfer accuracy.

---

## Part V: Quality Assurance, Verification & Sprint Closure (Tasks 76–80)

### Verification, DoD Sign-Off & Repository Cleanliness
- [x] 76. Audit all newly authored C++ source files for zero technical debt (0 TODO/FIXME/HACK).
- [x] 77. Execute all automated tests across all test suites verifying 100% pass rate.
- [x] 78. Author Sprint 003 QA Plan and formal smoke check report in `production/qa/`.
- [x] 79. Author Sprint 003 Retrospective in `production/retrospectives/retro-sprint-003-2026-11-19.md`.
- [x] 80. Update `production/session-state/active.md`, `production/sprint-status.yaml`, and commit all deliverables to `main`.
