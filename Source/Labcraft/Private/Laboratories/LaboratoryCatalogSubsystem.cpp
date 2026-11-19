// Copyright (c) 2026 Mert Cobanoglu. All Rights Reserved.

#include "Laboratories/LaboratoryCatalogSubsystem.h"
#include "GameplayTagContainer.h"

namespace
{
	FLaboratoryDefinition CreateLabDef(
		FName Id,
		const FString& Name,
		ELaboratoryDiscipline Disc,
		ELaboratoryTier Tier,
		EContainmentRating Cont,
		const FString& Desc,
		double TempK,
		double PressBar,
		double PowerKW,
		bool bThreePhase,
		bool bVac,
		bool bInert,
		bool bCryo,
		bool bScrub,
		bool bWater,
		const TArray<FName>& EquipmentList,
		const TArray<FName>& InstrumentList,
		const TArray<FName>& ReagentList,
		bool bShower,
		bool bEyewash,
		bool bHood,
		bool bBlast,
		bool bClassD)
	{
		FLaboratoryDefinition Def;
		Def.LabIdentifier = Id;
		Def.DisplayName = Name;
		Def.Discipline = Disc;
		Def.Tier = Tier;
		Def.Containment = Cont;
		Def.Description = Desc;
		Def.AmbientTemperatureK = TempK;
		Def.AmbientPressureBar = PressBar;

		Def.Utilities.PowerKW = PowerKW;
		Def.Utilities.bThreePhasePower = bThreePhase;
		Def.Utilities.bHighVacuumLine = bVac;
		Def.Utilities.bInertGasLine = bInert;
		Def.Utilities.bCryogenicCooling = bCryo;
		Def.Utilities.bScrubberExhaust = bScrub;
		Def.Utilities.bProcessWater = bWater;

		for (const FName& Eq : EquipmentList)
		{
			FLaboratoryEquipmentPreset EqPreset;
			EqPreset.EquipmentIdentifier = Eq;
			EqPreset.DisplayName = Eq.ToString();
			EqPreset.Quantity = 1;
			Def.EquipmentPresets.Add(EqPreset);
		}

		Def.AnalyticalInstruments = InstrumentList;

		for (const FName& Rg : ReagentList)
		{
			FLaboratoryReagentStock RgStock;
			RgStock.ChemicalIdentifier = Rg;
			RgStock.ChemicalFormula = Rg.ToString();
			RgStock.InitialQuantityMoles = 10.0;
			RgStock.PurityGrade = TEXT("ACS Analytical Grade");
			Def.InitialReagents.Add(RgStock);
		}

		Def.SafetyControls.bEmergencyShower = bShower;
		Def.SafetyControls.bEyewashFountain = bEyewash;
		Def.SafetyControls.bFumeHood = bHood;
		Def.SafetyControls.bBlastShield = bBlast;
		Def.SafetyControls.bClassDFireExtinguisher = bClassD;
		Def.SafetyControls.StockedNeutralizingAgents.Add(TEXT("SodiumBicarbonate"));
		Def.SafetyControls.StockedNeutralizingAgents.Add(TEXT("CitricAcidBuffer"));

		return Def;
	}
}

ULaboratoryCatalogSubsystem::ULaboratoryCatalogSubsystem()
{
}

void ULaboratoryCatalogSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	PopulateAll84Laboratories();
}

void ULaboratoryCatalogSubsystem::Deinitialize()
{
	LaboratoryRegistry.Empty();
	Super::Deinitialize();
}

int32 ULaboratoryCatalogSubsystem::GetTotalLaboratoryCount() const
{
	return LaboratoryRegistry.Num();
}

bool ULaboratoryCatalogSubsystem::GetLaboratoryDefinition(FName LabId, FLaboratoryDefinition& OutDefinition) const
{
	if (const FLaboratoryDefinition* Found = LaboratoryRegistry.Find(LabId))
	{
		OutDefinition = *Found;
		return true;
	}
	return false;
}

const FLaboratoryDefinition* ULaboratoryCatalogSubsystem::FindLaboratoryPtr(FName LabId) const
{
	return LaboratoryRegistry.Find(LabId);
}

TArray<FLaboratoryDefinition> ULaboratoryCatalogSubsystem::GetAllLaboratories() const
{
	TArray<FLaboratoryDefinition> OutList;
	LaboratoryRegistry.GenerateValueArray(OutList);
	return OutList;
}

TArray<FLaboratoryDefinition> ULaboratoryCatalogSubsystem::GetLaboratoriesByDiscipline(ELaboratoryDiscipline Discipline) const
{
	TArray<FLaboratoryDefinition> Result;
	for (const auto& Pair : LaboratoryRegistry)
	{
		if (Pair.Value.Discipline == Discipline)
		{
			Result.Add(Pair.Value);
		}
	}
	return Result;
}

TArray<FLaboratoryDefinition> ULaboratoryCatalogSubsystem::GetLaboratoriesByTier(ELaboratoryTier Tier) const
{
	TArray<FLaboratoryDefinition> Result;
	for (const auto& Pair : LaboratoryRegistry)
	{
		if (Pair.Value.Tier == Tier)
		{
			Result.Add(Pair.Value);
		}
	}
	return Result;
}

TArray<FLaboratoryDefinition> ULaboratoryCatalogSubsystem::GetLaboratoriesByContainment(EContainmentRating Containment) const
{
	TArray<FLaboratoryDefinition> Result;
	for (const auto& Pair : LaboratoryRegistry)
	{
		if (Pair.Value.Containment == Containment)
		{
			Result.Add(Pair.Value);
		}
	}
	return Result;
}

bool ULaboratoryCatalogSubsystem::HasUtilitySupport(FName LabId, bool bNeedVacuum, bool bNeedArgon, bool bNeedCryo, bool bNeedScrubber) const
{
	if (const FLaboratoryDefinition* Found = LaboratoryRegistry.Find(LabId))
	{
		if (bNeedVacuum && !Found->Utilities.bHighVacuumLine) return false;
		if (bNeedArgon && !Found->Utilities.bInertGasLine) return false;
		if (bNeedCryo && !Found->Utilities.bCryogenicCooling) return false;
		if (bNeedScrubber && !Found->Utilities.bScrubberExhaust) return false;
		return true;
	}
	return false;
}

void ULaboratoryCatalogSubsystem::AddLabDefinition(const FLaboratoryDefinition& Def)
{
	LaboratoryRegistry.Add(Def.LabIdentifier, Def);
}

void ULaboratoryCatalogSubsystem::PopulateAll84Laboratories()
{
	LaboratoryRegistry.Empty();

	RegisterClandestineLabs();
	RegisterAnalyticalLabs();
	RegisterEnvironmentalLabs();
	RegisterMaterialsLabs();
	RegisterForensicLabs();
	RegisterRadiochemistryLabs();
	RegisterPhysicsLabs();
	RegisterPharmacologyLabs();
	RegisterGeneticsLabs();
	RegisterChemicalBiologyLabs();
	RegisterPetrochemicalLabs();
	RegisterExplosivesLabs();
	RegisterAstrochemistryLabs();
	RegisterAlchemyLabs();
}

void ULaboratoryCatalogSubsystem::RegisterClandestineLabs()
{
	AddLabDefinition(CreateLabDef(
		TEXT("LAB-CLAND-001"), TEXT("Underground Forest Bunker Synthesis Lab"),
		ELaboratoryDiscipline::ClandestineChemistry, ELaboratoryTier::ImprovisedField, EContainmentRating::UnratedAmbient,
		TEXT("Subterranean improvised synthesis shelter equipped with charcoal air scrubbers and 5L boiling flasks."),
		287.15, 1.013, 8.0, false, true, false, false, true, false,
		{TEXT("BoilingFlask5L"), TEXT("LiebigCondenser"), TEXT("VacuumFiltrationFlask")},
		{TEXT("MeltingPointApparatus")}, {TEXT("HydrochloricAcid"), TEXT("Acetone"), TEXT("Toluene")},
		false, false, true, false, false));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-CLAND-002"), TEXT("Mobile Cargo Van Rotary Extraction Lab"),
		ELaboratoryDiscipline::ClandestineChemistry, ELaboratoryTier::ImprovisedField, EContainmentRating::UnratedAmbient,
		TEXT("Compact vehicle installation with shock-mounted rotary evaporator and 12V diaphragm vacuum pump."),
		293.15, 1.013, 5.0, false, true, false, false, false, false,
		{TEXT("RotaryEvaporator"), TEXT("DryIceColdFinger"), TEXT("HeatingBath")},
		{TEXT("HandheldRefractometer")}, {TEXT("Methanol"), TEXT("Hexane"), TEXT("Dichloromethane")},
		false, false, false, false, false));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-CLAND-003"), TEXT("Abandoned Industrial Meat-Packing Acid Reactor"),
		ELaboratoryDiscipline::ClandestineChemistry, ELaboratoryTier::StandardAcademic, EContainmentRating::UnratedAmbient,
		TEXT("Heavy repurposed stainless steel brine tanks adapted for exothermic bulk acid digestion and crystallization."),
		285.15, 1.013, 25.0, true, true, false, false, true, true,
		{TEXT("JacketedReactorTank50L"), TEXT("OverheadMechanicalStirrer"), TEXT("ExhaustBlower")},
		{TEXT("IndustrialConductivityProbe")}, {TEXT("SulfuricAcid"), TEXT("SodiumHydroxide")},
		true, true, true, false, false));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-CLAND-004"), TEXT("Suburban Basement Guerrilla Pill-Press Lab"),
		ELaboratoryDiscipline::ClandestineChemistry, ELaboratoryTier::ImprovisedField, EContainmentRating::UnratedAmbient,
		TEXT("Discrete residential facility featuring automated rotary punch pill press and particulate powder isolation."),
		293.15, 1.013, 7.5, false, false, false, false, false, true,
		{TEXT("RotaryPillPress"), TEXT("PowderVBlender"), TEXT("BlisterPackHeatSealer")},
		{TEXT("AnalyticalBalance01mg")}, {TEXT("MicrocrystallineCellulose"), TEXT("MagnesiumStearate")},
		false, false, false, false, false));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-CLAND-005"), TEXT("Mountain Cave Fractional Distillation Cell"),
		ELaboratoryDiscipline::ClandestineChemistry, ELaboratoryTier::ImprovisedField, EContainmentRating::UnratedAmbient,
		TEXT("Natural karst cave with flowing mountain spring cooling loop for multi-plate Vigreux fractional columns."),
		283.15, 0.950, 4.0, false, false, false, false, false, true,
		{TEXT("VigreuxColumn2M"), TEXT("WoodFiredSandBath"), TEXT("CowReceiverAdapter")},
		{TEXT("MercuryPrecisionThermometer")}, {TEXT("CalciumChloride"), TEXT("Ethanol96")},
		false, false, false, false, false));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-CLAND-006"), TEXT("Shipping Container High-Vacuum Sublimation Vault"),
		ELaboratoryDiscipline::ClandestineChemistry, ELaboratoryTier::IndustrialFacility, EContainmentRating::CleanroomISOClass5To8,
		TEXT("Thermally insulated ISO shipping container equipped with high-vacuum cold finger sublimation apparatus."),
		293.15, 1.013, 18.0, true, true, true, false, true, true,
		{TEXT("SublimationApparatus"), TEXT("TurbomolecularPump"), TEXT("ArgonPurgeStation")},
		{TEXT("UVVisSpectrophotometer")}, {TEXT("AnhydrousEther"), TEXT("SodiumMetal")},
		true, true, true, true, true));
}

void ULaboratoryCatalogSubsystem::RegisterAnalyticalLabs()
{
	AddLabDefinition(CreateLabDef(
		TEXT("LAB-ANAL-001"), TEXT("Central Metrology & 900 MHz Cryo-NMR Facility"),
		ELaboratoryDiscipline::AnalyticalChemistry, ELaboratoryTier::FrontierClassified, EContainmentRating::CleanroomISOClass5To8,
		TEXT("Ultra-high-field superconducting magnet suite with liquid helium/nitrogen cryostats and triple-resonance cryoprobes."),
		291.15, 1.013, 45.0, true, true, true, true, false, true,
		{TEXT("HeliumRecoveryManifold"), TEXT("VibrationIsolationPillar"), TEXT("AutosamplerRobot")},
		{TEXT("NMR_900MHz_Spectrometer")}, {TEXT("DeuteriumOxide"), TEXT("DeuteratedChloroform"), TEXT("DMSO_d6")},
		true, true, false, false, false));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-ANAL-002"), TEXT("Ultra-Trace Mass Spectrometry & Orbitrap Cleanroom"),
		ELaboratoryDiscipline::AnalyticalChemistry, ELaboratoryTier::IndustrialFacility, EContainmentRating::CleanroomISOClass1To4,
		TEXT("Positive pressure ISO-4 cleanroom housing high-resolution Orbitrap mass spectrometry and nano-LC separation."),
		293.15, 1.015, 30.0, true, true, true, false, false, true,
		{TEXT("NanoElectrosprayIonSource"), TEXT("MilliQAdvantageA10"), TEXT("NitrogenGasGenerator")},
		{TEXT("HRMS_Orbitrap"), TEXT("UHPLC_BinaryPump")}, {TEXT("OptimaWaterLCMS"), TEXT("AcetonitrileLCMS")},
		true, true, false, false, false));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-ANAL-003"), TEXT("Industrial QC Automated Chromatographic Battery"),
		ELaboratoryDiscipline::AnalyticalChemistry, ELaboratoryTier::IndustrialFacility, EContainmentRating::StandardAcademic,
		TEXT("High-throughput robotic chromatographic testing bay running parallel UHPLC racks and comprehensive GCxGC arrays."),
		293.15, 1.013, 35.0, true, false, true, false, true, true,
		{TEXT("UHPLC_BatteryRack"), TEXT("GCxGC_ThermalModulator"), TEXT("AutoSamplerCarousel")},
		{TEXT("GCMS_TripleQuad"), TEXT("UHPLC_DiodeArray")}, {TEXT("MethanolHPLC"), TEXT("FormicAcid")},
		true, true, true, false, false));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-ANAL-004"), TEXT("Molecular Vibrational Spectroscopy Suite"),
		ELaboratoryDiscipline::AnalyticalChemistry, ELaboratoryTier::StandardAcademic, EContainmentRating::StandardAcademic,
		TEXT("Optical spectroscopy core containing research-grade FTIR with diamond ATR crystal and dual-laser confocal Raman."),
		293.15, 1.013, 12.0, false, true, true, false, false, true,
		{TEXT("DiamondATRModule"), TEXT("ConfocalLaserMicroscope"), TEXT("KBrPelletHydraulicPress")},
		{TEXT("FTIR_Spectrometer"), TEXT("MicroRamanSpectrometer")}, {TEXT("PotassiumBromideSpectroscopic"), TEXT("NujolMull")},
		true, true, false, false, false));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-ANAL-005"), TEXT("Thermal Analysis & Calorimetry Bunker"),
		ELaboratoryDiscipline::AnalyticalChemistry, ELaboratoryTier::IndustrialFacility, EContainmentRating::StandardAcademic,
		TEXT("Controlled-atmosphere thermal characterization facility featuring modulated DSC and TGA coupled to mass spec."),
		293.15, 1.013, 20.0, true, true, true, true, true, true,
		{TEXT("ModulatedDSC_Cell"), TEXT("TGA_MicrobalanceFurnace"), TEXT("LiquidNitrogenCryocooler")},
		{TEXT("TGA_MS_Coupling"), TEXT("DSC_2500")}, {TEXT("IndiumCalibrationStandard"), TEXT("SapphireDisc")},
		true, true, true, false, false));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-ANAL-006"), TEXT("Single-Crystal X-Ray Diffraction (SC-XRD) Lab"),
		ELaboratoryDiscipline::AnalyticalChemistry, ELaboratoryTier::FrontierClassified, EContainmentRating::CleanroomISOClass5To8,
		TEXT("Atomic resolution structural crystallography suite with dual-wavelength microfocus X-ray tubes and 100K cryostream."),
		291.15, 1.013, 28.0, true, true, false, true, false, true,
		{TEXT("KappaFourCircleGoniometer"), TEXT("NitrogenGasCryostream"), TEXT("CrystalMountingMicroscope")},
		{TEXT("SC_XRD_Diffractometer")}, {TEXT("ParatoneOil"), TEXT("NylonCryoLoops")},
		true, true, false, false, false));
}

void ULaboratoryCatalogSubsystem::RegisterEnvironmentalLabs()
{
	AddLabDefinition(CreateLabDef(
		TEXT("LAB-ENV-001"), TEXT("Wetland Acid Mine Drainage Neutralization Station"),
		ELaboratoryDiscipline::EnvironmentalChemistry, ELaboratoryTier::ImprovisedField, EContainmentRating::UnratedAmbient,
		TEXT("Continuous geochemical monitoring and passive anoxic limestone drain field station for heavy metal precipitation."),
		288.15, 1.013, 10.0, false, false, false, false, false, true,
		{TEXT("AnoxicLimestoneBed"), TEXT("ContinuouspHFlowCell"), TEXT("SettlingPondSkimmer")},
		{TEXT("DissolvedOxygenSensor"), TEXT("Turbidimeter")}, {TEXT("CalciumCarbonateLimestone"), TEXT("FlocculantPolymer")},
		false, true, false, false, false));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-ENV-002"), TEXT("Alpine Atmospheric Smog & Particulate Observation Lab"),
		ELaboratoryDiscipline::EnvironmentalChemistry, ELaboratoryTier::IndustrialFacility, EContainmentRating::StandardAcademic,
		TEXT("High-altitude mountain observatory equipped with high-volume aerosol cascade impactors and chemiluminescent gas analyzers."),
		273.15, 0.720, 15.0, true, true, false, false, false, true,
		{TEXT("CascadeImpactorAerosol"), TEXT("QuartzFilterSampler"), TEXT("OzoneCalibrator")},
		{TEXT("ChemiluminescentNOxAnalyzer"), TEXT("AethelometerBC")}, {TEXT("ZeroAirStandard"), TEXT("NitricOxideCalGas")},
		true, true, false, false, false));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-ENV-003"), TEXT("Agricultural Pesticide & PFAS Trace Remediation Station"),
		ELaboratoryDiscipline::EnvironmentalChemistry, ELaboratoryTier::IndustrialFacility, EContainmentRating::CleanroomISOClass5To8,
		TEXT("Ultra-trace environmental contaminant tracking lab featuring automated solid-phase extraction manifolds and LC-MS/MS."),
		293.15, 1.013, 22.0, true, true, true, false, true, true,
		{TEXT("AutomatedSPE_Extractor"), TEXT("NitrogenBlowdownEvaporator"), TEXT("VortexMixer")},
		{TEXT("TripleQuad_LCMS_PFAS")}, {TEXT("PFAS_CalibrationMix"), TEXT("OptimaGradeMethanol")},
		true, true, true, false, false));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-ENV-004"), TEXT("Estuarine Biogeochemical Core Sampling Facility"),
		ELaboratoryDiscipline::EnvironmentalChemistry, ELaboratoryTier::StandardAcademic, EContainmentRating::StandardAcademic,
		TEXT("Marine coastal chemistry station with core slicing extruders and microelectrode redox profiling chambers."),
		289.15, 1.013, 14.0, false, false, true, false, false, true,
		{TEXT("SedimentCoreExtruder"), TEXT("MicroelectrodeManipulator"), TEXT("CentrifugeHighCapacity")},
		{TEXT("SpectrophotometerSulfide")}, {TEXT("ZincAcetate"), TEXT("FerrozineReagent")},
		true, true, false, false, false));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-ENV-005"), TEXT("Soil Heavy Metal Speciation & Phytoremediation Plot Lab"),
		ELaboratoryDiscipline::EnvironmentalChemistry, ELaboratoryTier::StandardAcademic, EContainmentRating::StandardAcademic,
		TEXT("Agricultural research facility featuring microwave-assisted acid digestion bomb rotors and atomic absorption spectrometry."),
		293.15, 1.013, 18.0, true, false, false, false, true, true,
		{TEXT("MicrowaveDigestionRotor"), TEXT("BiocharPyrolysisKiln"), TEXT("SoilSieveShaker")},
		{TEXT("FlameAtomicAbsorptionSpectrometer")}, {TEXT("TraceMetalNitricAcid"), TEXT("HydrofluoricAcid")},
		true, true, true, false, false));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-ENV-006"), TEXT("Deep Aquifer Hydrogeochemical Monitoring Wellhead"),
		ELaboratoryDiscipline::EnvironmentalChemistry, ELaboratoryTier::StandardAcademic, EContainmentRating::UnratedAmbient,
		TEXT("Pressurized groundwater testing station equipped with downhole submersible sampling probes and radon bubblers."),
		286.15, 1.013, 12.0, false, false, true, false, false, true,
		{TEXT("SubmersibleWellheadPump"), TEXT("FlowThroughMultiparameterCell"), TEXT("RadonScintillationChamber")},
		{TEXT("GasChromatographMethane")}, {TEXT("ConductivityStandards"), TEXT("pHBuffers")},
		false, true, false, false, false));
}

void ULaboratoryCatalogSubsystem::RegisterMaterialsLabs()
{
	AddLabDefinition(CreateLabDef(
		TEXT("LAB-MAT-001"), TEXT("Vacuum Induction Melting & Arc-Furnace Foundry"),
		ELaboratoryDiscipline::MaterialsScienceMetallurgy, ELaboratoryTier::IndustrialFacility, EContainmentRating::StandardAcademic,
		TEXT("Heavy metallurgical research foundry housing water-cooled copper hearth arc-melters and high-vacuum diffusion pumps."),
		295.15, 1.013, 80.0, true, true, true, true, true, true,
		{TEXT("CopperHearthArcMelter"), TEXT("DiffusionPumpVacuumSystem"), TEXT("WaterChillerLoop")},
		{TEXT("OpticalPyrometer2500K")}, {TEXT("TitaniumSponge"), TEXT("ZirconiumPellets"), TEXT("ArgonHighPurity")},
		true, true, true, true, true));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-MAT-002"), TEXT("High-Entropy Alloy Sintering & Hot Isostatic Press (HIP) Bay"),
		ELaboratoryDiscipline::MaterialsScienceMetallurgy, ELaboratoryTier::FrontierClassified, EContainmentRating::ExtremeVacuumInertGlovebox,
		TEXT("High-pressure material consolidation bay operating a 2000 bar Hot Isostatic Press at 2200 Kelvin."),
		293.15, 1.013, 120.0, true, true, true, true, false, true,
		{TEXT("HotIsostaticPress2000Bar"), TEXT("MolybdenumDisilicideHeaters"), TEXT("HighPressureCompressor")},
		{TEXT("HighTempDilatometer")}, {TEXT("TungstenPowder"), TEXT("CobaltPowder"), TEXT("ChromiumPowder")},
		true, true, true, true, true));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-MAT-003"), TEXT("Chemical Vapor Deposition (CVD) Graphene Furnace"),
		ELaboratoryDiscipline::MaterialsScienceMetallurgy, ELaboratoryTier::IndustrialFacility, EContainmentRating::CleanroomISOClass5To8,
		TEXT("Precision 3-zone quartz tube CVD furnace for growing 2D graphene sheets and boron nitride monolayers."),
		293.15, 1.013, 30.0, true, true, true, false, true, true,
		{TEXT("ThreeZoneTubeFurnace"), TEXT("MassFlowControllerStack"), TEXT("CopperSubstrateAnnealer")},
		{TEXT("FourPointProbeConductivity")}, {TEXT("MethaneGasUHP"), TEXT("HydrogenGasUHP"), TEXT("ArgonGasUHP")},
		true, true, true, false, false));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-MAT-004"), TEXT("Cryogenic Superconductor Sputtering & Thin-Film Chamber"),
		ELaboratoryDiscipline::MaterialsScienceMetallurgy, ELaboratoryTier::FrontierClassified, EContainmentRating::CleanroomISOClass1To4,
		TEXT("Ultra-high-vacuum multi-target magnetron sputtering system for depositing epitaxial cuprate and pnictide superconductors."),
		293.15, 1.013, 50.0, true, true, true, true, false, true,
		{TEXT("MagnetronSputteringCathodes"), TEXT("RHEED_ElectronDiffraction"), TEXT("CryoPumpSystem")},
		{TEXT("SuperconductingQuantumInterferenceDevice")}, {TEXT("YBaCuO_Target"), TEXT("StrontiumTitanateSubstrate")},
		true, true, false, false, false));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-MAT-005"), TEXT("Ceramic Matrix Composite Spark-Plasma Sintering Facility"),
		ELaboratoryDiscipline::MaterialsScienceMetallurgy, ELaboratoryTier::IndustrialFacility, EContainmentRating::StandardAcademic,
		TEXT("Pulsed direct-current spark plasma sintering apparatus for rapid densification of refractory ceramics."),
		293.15, 1.013, 70.0, true, true, true, false, false, true,
		{TEXT("SparkPlasmaSinteringPress"), TEXT("GraphiteDieSet"), TEXT("HydraulicRamUnit")},
		{TEXT("EddyCurrentTester")}, {TEXT("SiliconCarbideNanopowder"), TEXT("ZirconiaPowder")},
		true, true, true, true, false));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-MAT-006"), TEXT("Metallurgy Failure Analysis & Fractography Electron Beam Lab"),
		ELaboratoryDiscipline::MaterialsScienceMetallurgy, ELaboratoryTier::IndustrialFacility, EContainmentRating::CleanroomISOClass5To8,
		TEXT("Forensic materials characterization suite featuring field-emission SEM with dual EDS and EBSD electron backscatter detectors."),
		291.15, 1.013, 25.0, true, true, false, false, false, true,
		{TEXT("MetallographicPolishingWheels"), TEXT("VibratoryPolisher"), TEXT("GoldSputterCoater")},
		{TEXT("FE_SEM_EDS_EBSD"), TEXT("MicrohardnessVickers")}, {TEXT("DiamondSuspensionPolishing"), TEXT("NitalEtchant")},
		true, true, true, false, false));
}

void ULaboratoryCatalogSubsystem::RegisterForensicLabs()
{
	AddLabDefinition(CreateLabDef(
		TEXT("LAB-FOR-001"), TEXT("Ballistics Gunshot Residue (GSR) & Scanning Electron Lab"),
		ELaboratoryDiscipline::ForensicChemistry, ELaboratoryTier::IndustrialFacility, EContainmentRating::CleanroomISOClass5To8,
		TEXT("Automated gunshot residue detection suite running particle-recognition SEM-EDS over forensic carbon adhesive stubs."),
		293.15, 1.013, 18.0, true, true, false, false, false, true,
		{TEXT("AutomatedGSR_Stage"), TEXT("CarbonStubCoater"), TEXT("ParticleSearchSoftware")},
		{TEXT("SEM_GSR_Analyzer")}, {TEXT("LeadBariumAntimonyStandard")},
		true, true, false, false, false));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-FOR-002"), TEXT("Forensic Toxicology & Post-Mortem Volatiles Suite"),
		ELaboratoryDiscipline::ForensicChemistry, ELaboratoryTier::IndustrialFacility, EContainmentRating::StandardAcademic,
		TEXT("Automated headspace gas chromatography and dual-column FID array for volatile alcohol and drug screening in biofluids."),
		293.15, 1.013, 20.0, true, false, true, false, true, true,
		{TEXT("HeadspaceAutosampler"), TEXT("SolidPhaseMicroextraction"), TEXT("EnzymeDigestionBath")},
		{TEXT("DualFID_GasChromatograph")}, {TEXT("EthanolStandardMix"), TEXT("InternalStandardnPropanol")},
		true, true, true, false, false));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-FOR-003"), TEXT("Arson Accelerant Headspace-GC Vapor Extraction Bay"),
		ELaboratoryDiscipline::ForensicChemistry, ELaboratoryTier::StandardAcademic, EContainmentRating::StandardAcademic,
		TEXT("Fire investigation laboratory equipped with activated charcoal adsorption strip desorption ovens and ASTM E1618 GC-MS library."),
		293.15, 1.013, 15.0, false, true, false, false, true, true,
		{TEXT("CharcoalStripDesorptionOven"), TEXT("AviationFuelSeparationBath"), TEXT("VaporCollectionVessel")},
		{TEXT("GCMS_Accelerant_Engine")}, {TEXT("CarbonDisulfide"), TEXT("ASTM_Accelerant_TestMix")},
		true, true, true, false, false));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-FOR-004"), TEXT("Trace Fiber, Dye & Micro-Spectrophotometry Station"),
		ELaboratoryDiscipline::ForensicChemistry, ELaboratoryTier::StandardAcademic, EContainmentRating::StandardAcademic,
		TEXT("Optical trace evidence workbench with polarized light microscopy and UV-Vis-NIR micro-spectrophotometry."),
		293.15, 1.013, 10.0, false, false, false, false, false, true,
		{TEXT("PolarizedLightMicroscope"), TEXT("HotStageMeltingPointApparatus"), TEXT("FiberMountingBench")},
		{TEXT("MicroSpectrophotometerUVVis")}, {TEXT("RefractiveIndexLiquidsMellor"), TEXT("PermountMedium")},
		true, true, false, false, false));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-FOR-005"), TEXT("Latent Fingerprint Cyanoacrylate & Ninhydrin Fuming Chamber"),
		ELaboratoryDiscipline::ForensicChemistry, ELaboratoryTier::ImprovisedField, EContainmentRating::UnratedAmbient,
		TEXT("Controlled humidity latent print processing cabinet with cyanoacrylate ester fuming and laser luminescence excitation."),
		295.15, 1.013, 8.0, false, false, false, false, true, true,
		{TEXT("CyanoacrylateFumingCabinet"), TEXT("LaserLuminescenceLightSource"), TEXT("HumidityController")},
		{TEXT("ForensicImagingStation")}, {TEXT("EthylCyanoacrylate"), TEXT("NinhydrinReagent"), TEXT("ZincChloride")},
		false, true, true, false, false));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-FOR-006"), TEXT("Document Ink Chromatography & Luminescence Analysis Desk"),
		ELaboratoryDiscipline::ForensicChemistry, ELaboratoryTier::StandardAcademic, EContainmentRating::StandardAcademic,
		TEXT("Questioned document examination suite using Video Spectral Comparators (VSC) and high-performance HPTLC plates."),
		293.15, 1.013, 10.0, false, false, false, false, false, true,
		{TEXT("VideoSpectralComparator"), TEXT("HPTLC_DevelopingChamber"), TEXT("UV_DarkboxTransilluminator")},
		{TEXT("HPTLC_PlateScanner")}, {TEXT("EthylAcetate"), TEXT("Pyridine"), TEXT("WaterMillipore")},
		true, true, false, false, false));
}

void ULaboratoryCatalogSubsystem::RegisterRadiochemistryLabs()
{
	AddLabDefinition(CreateLabDef(
		TEXT("LAB-RADIO-001"), TEXT("Lead-Shielded Alpha/Beta Hot Cell Radiochemical Vault"),
		ELaboratoryDiscipline::RadiochemistryIsotopes, ELaboratoryTier::FrontierClassified, EContainmentRating::RadiologicalHotCell,
		TEXT("Heavy radiological processing vault with 150mm lead-glass windows and remote mechanical master-slave telemanipulators."),
		291.15, 1.010, 60.0, true, true, true, false, true, true,
		{TEXT("MasterSlaveManipulatorPair"), TEXT("LeadGlassWindowUnit"), TEXT("HeavyHEPACharcoalBank")},
		{TEXT("GammaSpectrometerHPGe"), TEXT("DoseCalibratorIonChamber")}, {TEXT("NitricAcidConcentrated"), TEXT("TBP_SolventExtractant")},
		true, true, true, true, true));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-RADIO-002"), TEXT("Gas Centrifuge & Uranium Hexafluoride Vacuum Cascade"),
		ELaboratoryDiscipline::RadiochemistryIsotopes, ELaboratoryTier::FrontierClassified, EContainmentRating::RadiologicalHotCell,
		TEXT("Classified enrichment hall with supercritical maraging steel centrifuge rotors and fluorine-resistant Monel vacuum manifolds."),
		298.15, 0.050, 150.0, true, true, true, true, true, false,
		{TEXT("CentrifugeCascadeModule"), TEXT("MolecularTurbopumpUF6"), TEXT("SublimationFeedColdTrap")},
		{TEXT("QuadrupoleGasMS_UF6")}, {TEXT("UraniumHexafluorideFeed"), TEXT("FluorineGasPurifier")},
		true, true, true, true, true));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-RADIO-003"), TEXT("Calutron Electromagnetic Isotope Separation Hall"),
		ELaboratoryDiscipline::RadiochemistryIsotopes, ELaboratoryTier::FrontierClassified, EContainmentRating::RadiologicalHotCell,
		TEXT("Massive electromagnetic isotope separator with 10-ton water-cooled magnetic yoke and graphite collector pockets."),
		293.15, 0.0001, 200.0, true, true, false, false, true, true,
		{TEXT("ElectromagnetYokeSystem"), TEXT("HighVoltageIonSource"), TEXT("GraphiteCollectorTray")},
		{TEXT("FaradayCupIonArray")}, {TEXT("TetrachlorideFeedSalts")},
		true, true, false, true, true));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-RADIO-004"), TEXT("Medical Radioisotope Generator Synthesis Lab (Tc-99m/Lu-177)"),
		ELaboratoryDiscipline::RadiochemistryIsotopes, ELaboratoryTier::IndustrialFacility, EContainmentRating::CleanroomISOClass5To8,
		TEXT("Sterile radiopharmaceutical production suite equipped with lead-shielded laminar flow isolators and dose calibrators."),
		293.15, 1.013, 25.0, true, false, false, false, true, true,
		{TEXT("LeadLaminarFlowIsolator"), TEXT("MolybdenumAluminaColumn"), TEXT("SterileVialCrimper")},
		{TEXT("RadioTLC_Scanner"), TEXT("SodiumIodideWellCounter")}, {TEXT("SalineEluent09Pct"), TEXT("LutetiumChlorideCarrier")},
		true, true, true, false, false));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-RADIO-005"), TEXT("Nuclear Waste Vitrification & Induction Melter"),
		ELaboratoryDiscipline::RadiochemistryIsotopes, ELaboratoryTier::IndustrialFacility, EContainmentRating::RadiologicalHotCell,
		TEXT("High-temperature induction vitrification cell for immobilizing radioactive fission products in borosilicate glass logs."),
		298.15, 1.013, 90.0, true, true, false, false, true, true,
		{TEXT("InductionVitrificationMelter"), TEXT("OffGasScrubberCondenser"), TEXT("GlassCanisterHandler")},
		{TEXT("ThermalImagingInfraredCamera")}, {TEXT("BorosilicateGlassFrit"), TEXT("SimulatedWasteSlurry")},
		true, true, true, true, true));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-RADIO-006"), TEXT("Actinide Glovebox Train with Negative-Pressure Argon Buffer"),
		ELaboratoryDiscipline::RadiochemistryIsotopes, ELaboratoryTier::FrontierClassified, EContainmentRating::ExtremeVacuumInertGlovebox,
		TEXT("Hermetic 4-station stainless steel glovebox train maintaining ultra-pure argon atmosphere (<0.1 ppm O2/H2O) for transuranics."),
		293.15, 1.008, 35.0, true, true, true, false, true, true,
		{TEXT("StainlessSteelGloveboxTrain"), TEXT("CatalyticPurificationColumn"), TEXT("AirlockTransferAntechamber")},
		{TEXT("AlphaScintillationDetector"), TEXT("OxygenMoistureSensorUHP")}, {TEXT("ArgonUHP_5_0"), TEXT("ThoriumNitrate")},
		true, true, true, true, true));
}

void ULaboratoryCatalogSubsystem::RegisterPhysicsLabs()
{
	AddLabDefinition(CreateLabDef(
		TEXT("LAB-PHYS-001"), TEXT("Synchrotron Beamline X-Ray Absorption Spectroscopy Station"),
		ELaboratoryDiscipline::HighEnergyPhysics, ELaboratoryTier::FrontierClassified, EContainmentRating::CleanroomISOClass5To8,
		TEXT("Experimental hutch receiving synchrotron radiation through silicon (111) double-crystal monochromators."),
		293.15, 1.013, 50.0, true, true, false, true, false, true,
		{TEXT("DoubleCrystalMonochromator"), TEXT("IonizationChamberStack"), TEXT("SampleCryostatRig")},
		{TEXT("MultiElementGermaniumDetector")}, {TEXT("Silicon111Crystals"), TEXT("XAS_ReferenceFoils")},
		true, true, false, false, false));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-PHYS-002"), TEXT("Tokamak Fusion Divertor Plasma-Surface Interaction Lab"),
		ELaboratoryDiscipline::HighEnergyPhysics, ELaboratoryTier::FrontierClassified, EContainmentRating::ExtremeVacuumInertGlovebox,
		TEXT("Linear plasma device simulating steady-state fusion reactor divertor heat and particle flux on tungsten armor tiles."),
		295.15, 0.001, 180.0, true, true, true, true, false, true,
		{TEXT("LinearPlasmaGenerator"), TEXT("TungstenTileTargetManipulator"), TEXT("MagneticConfinementCoils")},
		{TEXT("ThomsonScatteringSpectrometer"), TEXT("LangmuirProbeArray")}, {TEXT("DeuteriumGasUHP"), TEXT("HeliumGasUHP")},
		true, true, false, true, true));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-PHYS-003"), TEXT("Superconducting RF Cavity & Particle Accelerator Target Hall"),
		ELaboratoryDiscipline::HighEnergyPhysics, ELaboratoryTier::FrontierClassified, EContainmentRating::ExtremeVacuumInertGlovebox,
		TEXT("Liquid helium cryomodule test bunker operating 1.3 GHz 9-cell niobium superconducting accelerating cavities at 2.0 K."),
		293.15, 1.013, 140.0, true, true, false, true, false, true,
		{TEXT("NiobiumSRFCavityModule"), TEXT("KlystronPowerWaveguide"), TEXT("SuperfluidHeliumVessel2K")},
		{TEXT("RF_CavityNetworkAnalyzer")}, {TEXT("LiquidHeliumBulk"), TEXT("HighPurityNiobium")},
		true, true, false, false, false));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-PHYS-004"), TEXT("Dilution Refrigerator Quantum Lab (10 mK)"),
		ELaboratoryDiscipline::HighEnergyPhysics, ELaboratoryTier::FrontierClassified, EContainmentRating::CleanroomISOClass5To8,
		TEXT("Ultra-low-temperature quantum computing physics lab housing a 10 milliKelvin Helium-3/Helium-4 dilution refrigerator."),
		293.15, 1.013, 40.0, true, true, true, true, false, true,
		{TEXT("DilutionRefrigerator10mK"), TEXT("RF_ShieldedEnclosureCage"), TEXT("CoaxialCryoWiringLoom")},
		{TEXT("CryogenicMicrowavePNA"), TEXT("LockInAmplifier")}, {TEXT("Helium3IsotopeMix"), TEXT("Helium4Gas")},
		true, true, false, false, false));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-PHYS-005"), TEXT("Muon Tomography & Cosmic Ray Detector Array Station"),
		ELaboratoryDiscipline::HighEnergyPhysics, ELaboratoryTier::IndustrialFacility, EContainmentRating::StandardAcademic,
		TEXT("Particle physics station with scintillating plastic strip hodoscopes and multi-channel silicon photomultiplier arrays."),
		293.15, 1.013, 15.0, false, false, false, false, false, true,
		{TEXT("ScintillatorPlasticHodoscope"), TEXT("SiPM_ReadoutModule"), TEXT("CoincidenceTriggerUnit")},
		{TEXT("DigitalPhosphorOscilloscope")}, {TEXT("OpticalGrease"), TEXT("WavelengthShiftingFibers")},
		true, true, false, false, false));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-PHYS-006"), TEXT("High-Intensity Laser Wakefield Acceleration Vacuum Bay"),
		ELaboratoryDiscipline::HighEnergyPhysics, ELaboratoryTier::FrontierClassified, EContainmentRating::CleanroomISOClass1To4,
		TEXT("100-terawatt femtosecond Ti:Sapphire laser plasma accelerator firing into supersonic gas jets for relativistic electron generation."),
		291.15, 0.00001, 95.0, true, true, false, false, false, true,
		{TEXT("TiSapphireLaserCompressor"), TEXT("SupersonicGasJetNozzle"), TEXT("VacuumInteractionChamber")},
		{TEXT("MagneticElectronSpectrometer")}, {TEXT("HeliumGasTarget"), TEXT("NitrogenGasDopant")},
		true, true, false, true, false));
}

void ULaboratoryCatalogSubsystem::RegisterPharmacologyLabs()
{
	AddLabDefinition(CreateLabDef(
		TEXT("LAB-PHARM-001"), TEXT("Automated High-Throughput Kinase Binding Assay Suite"),
		ELaboratoryDiscipline::PharmacologyNeurochemistry, ELaboratoryTier::IndustrialFacility, EContainmentRating::CleanroomISOClass5To8,
		TEXT("Robotic 384-well microplate screening room with fluorescence polarization readers and automated compound hotel."),
		293.15, 1.013, 25.0, true, false, false, false, false, true,
		{TEXT("BiomekLiquidHandler"), TEXT("MicroplateHotelStorage"), TEXT("PlateCentrifugeAutomated")},
		{TEXT("FluorescencePolarizationReader")}, {TEXT("DMSO_HighGrade"), TEXT("KinaseAssayBuffer")},
		true, true, false, false, false));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-PHARM-002"), TEXT("Blood-Brain Barrier Microfluidic Organ-on-a-Chip Lab"),
		ELaboratoryDiscipline::PharmacologyNeurochemistry, ELaboratoryTier::IndustrialFacility, EContainmentRating::BiosafetyLevel2,
		TEXT("Microfluidic biochip station simulating endothelial and astrocytic barrier transport under dynamic pulsatile flow."),
		310.15, 1.013, 18.0, false, false, false, false, false, true,
		{TEXT("MicrofluidicPulsatilePump"), TEXT("PDMS_ChipHolderRig"), TEXT("CellCultureIncubatorCO2")},
		{TEXT("TEER_ResistanceMeter"), TEXT("InvertedFluorescenceScope")}, {TEXT("EndothelialMedium"), TEXT("AstrocyteConditionedMedium")},
		true, true, true, false, false));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-PHARM-003"), TEXT("Neurotransmitter Patch-Clamp Electrophysiology Rig"),
		ELaboratoryDiscipline::PharmacologyNeurochemistry, ELaboratoryTier::StandardAcademic, EContainmentRating::StandardAcademic,
		TEXT("Vibration-isolated Faraday cage setup with motorized micromanipulators and patch-clamp amplifier for neuronal ion channels."),
		293.15, 1.013, 12.0, false, false, false, false, false, true,
		{TEXT("VibrationIsolationOpticalTable"), TEXT("FaradayCageEnclosure"), TEXT("GlassMicropipettePuller")},
		{TEXT("PatchClampAmplifierRig"), TEXT("DigidataDigitizer")}, {TEXT("ArtificialCSF"), TEXT("TetrodotoxinSolution")},
		true, true, false, false, false));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-PHARM-004"), TEXT("Stereoselective Chiral HPLC Drug Synthesis Bay"),
		ELaboratoryDiscipline::PharmacologyNeurochemistry, ELaboratoryTier::StandardAcademic, EContainmentRating::StandardAcademic,
		TEXT("Preparative chiral separation laboratory resolving enantiomeric pharmaceutical drugs using polysaccharide chiral columns."),
		293.15, 1.013, 16.0, false, true, true, false, true, true,
		{TEXT("PreparativeChiralHPLC"), TEXT("FractionCollectorAutomated"), TEXT("RotovapStation")},
		{TEXT("OpticalRotatoryPolarimeter")}, {TEXT("IsopropanolHPLC"), TEXT("HexaneHPLC"), TEXT("DiethylamineModifier")},
		true, true, true, false, false));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-PHARM-005"), TEXT("Lyophilization & Sterile Parenteral Formulation Cleanroom"),
		ELaboratoryDiscipline::PharmacologyNeurochemistry, ELaboratoryTier::IndustrialFacility, EContainmentRating::CleanroomISOClass1To4,
		TEXT("Sterile injectable drug formulation cleanroom with industrial shelf freeze-dryer and automated vial stopper crimping."),
		293.15, 1.015, 35.0, true, true, true, true, false, true,
		{TEXT("PilotFreezeDryerLyophilizer"), TEXT("AsepticVialFillingSkid"), TEXT("PeristalticDispenser")},
		{TEXT("LaserParticleCounterAir")}, {TEXT("WaterForInjectionWFI"), TEXT("MannitolCryoprotectant")},
		true, true, false, false, false));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-PHARM-006"), TEXT("Receptor Autoradiography & Scintillation Counting Vault"),
		ELaboratoryDiscipline::PharmacologyNeurochemistry, ELaboratoryTier::IndustrialFacility, EContainmentRating::BiosafetyLevel2,
		TEXT("Neuroreceptor distribution imaging suite with cryostat microtomes and liquid scintillation counting for tritium-labeled ligands."),
		291.15, 1.013, 20.0, false, false, false, false, true, true,
		{TEXT("CryostatMicrotomeTissue"), TEXT("PhosphorStorageImagingCassette"), TEXT("ScintillationVialDispenser")},
		{TEXT("LiquidScintillationCounter"), TEXT("TyphoonTyphoonScanner")}, {TEXT("UltimaGoldCocktail"), TEXT("TritiumRadioligand")},
		true, true, true, false, false));
}

void ULaboratoryCatalogSubsystem::RegisterGeneticsLabs()
{
	AddLabDefinition(CreateLabDef(
		TEXT("LAB-GEN-001"), TEXT("High-Throughput Next-Generation DNA Sequencing Cleanroom"),
		ELaboratoryDiscipline::GeneticsCloning, ELaboratoryTier::IndustrialFacility, EContainmentRating::CleanroomISOClass5To8,
		TEXT("Massively parallel short-read and long-read genomic sequencing core featuring flow-cell sequencers and acoustic sonicators."),
		291.15, 1.013, 30.0, true, false, false, false, false, true,
		{TEXT("IlluminaSequencerCore"), TEXT("CovarisSonicator"), TEXT("CapillaryBioanalyzer")},
		{TEXT("QubitFluorometer4")}, {TEXT("SequencingReagentCartridges"), TEXT("MagneticPurificationBeads")},
		true, true, false, false, false));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-GEN-002"), TEXT("CRISPR-Cas9 Precision RNP Assembly Bay"),
		ELaboratoryDiscipline::GeneticsCloning, ELaboratoryTier::StandardAcademic, EContainmentRating::BiosafetyLevel1,
		TEXT("Targeted genetic engineering station for ribonucleoprotein (RNP) complex assembly and in-vitro cleavage validation."),
		293.15, 1.013, 10.0, false, false, false, false, false, true,
		{TEXT("ThermalCyclerPCRGradient"), TEXT("HorizontalGelElectrophoresis"), TEXT("MicrocentrifugeRefrigerated")},
		{TEXT("GelDocImagingSystem")}, {TEXT("Cas9ProteinRecombinant"), TEXT("SyntheticGuideRNA")},
		true, true, false, false, false));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-GEN-003"), TEXT("BSL-3 Viral Vector Packaging & Lentivirus Core"),
		ELaboratoryDiscipline::GeneticsCloning, ELaboratoryTier::IndustrialFacility, EContainmentRating::BiosafetyLevel3,
		TEXT("Certified negative-pressure BSL-3 laboratory with 100% exhaust biosafety cabinets and ultracentrifuges for viral concentration."),
		293.15, 1.008, 25.0, true, true, false, false, true, true,
		{TEXT("ClassII_TypeB2_Cabinet"), TEXT("PreparativeUltracentrifuge"), TEXT("PassThroughAutoclave")},
		{TEXT("InvertedFluorescentMicroscope")}, {TEXT("HEK293T_PackagingCells"), TEXT("PolyethylenimineTransfection")},
		true, true, true, false, false));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-GEN-004"), TEXT("Automated Robotic Biomek PCR Synthesis Suite"),
		ELaboratoryDiscipline::GeneticsCloning, ELaboratoryTier::IndustrialFacility, EContainmentRating::CleanroomISOClass5To8,
		TEXT("Robotic 96-channel liquid handling platform coupled with motorized plate heat sealers and continuous RT-qPCR engines."),
		293.15, 1.013, 20.0, false, false, false, false, false, true,
		{TEXT("RoboticPipettingDeck96"), TEXT("PlateHeatSealerAutomated"), TEXT("PCR_BarCodeTracker")},
		{TEXT("QuantStudio_RTqPCR")}, {TEXT("TaqPolymeraseMasterMix"), TEXT("SYBR_GreenMasterMix")},
		true, true, false, false, false));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-GEN-005"), TEXT("Plant Protoplast Electroporation & Agro-Infiltration Greenhouse"),
		ELaboratoryDiscipline::GeneticsCloning, ELaboratoryTier::StandardAcademic, EContainmentRating::BiosafetyLevel1,
		TEXT("Agricultural plant biotechnology facility with exponential decay electroporation cuvette arrays and diurnal LED incubators."),
		295.15, 1.013, 15.0, false, false, false, false, false, true,
		{TEXT("GenePulserElectroporator"), TEXT("VacuumInfiltrationBellJar"), TEXT("LED_PlantGrowthChamber")},
		{TEXT("ChlorophyllFluorometer")}, {TEXT("CellulaseEnzyme"), TEXT("AgrobacteriumTumefaciens")},
		true, true, false, false, false));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-GEN-006"), TEXT("Ancient DNA Ultracleanroom with Positive Pressure Airflow"),
		ELaboratoryDiscipline::GeneticsCloning, ELaboratoryTier::FrontierClassified, EContainmentRating::CleanroomISOClass1To4,
		TEXT("Isolated ultra-clean facility with continuous overhead UV irradiation and dedicated bone powder milling glovebox."),
		290.15, 1.015, 22.0, false, true, false, false, false, true,
		{TEXT("BoneGrindingGlovebox"), TEXT("OverheadUVSterilizationBank"), TEXT("PositiveAirShowerInterlock")},
		{TEXT("MicroVolumeSpectrophotometer")}, {TEXT("EDTA_DecalcificationBuffer"), TEXT("ProteinaseK")},
		true, true, false, false, false));
}

void ULaboratoryCatalogSubsystem::RegisterChemicalBiologyLabs()
{
	AddLabDefinition(CreateLabDef(
		TEXT("LAB-BIO-001"), TEXT("500-Liter Pilot Bioreactor & Chemostat Fermentation Hall"),
		ELaboratoryDiscipline::ChemicalBiologyFermentation, ELaboratoryTier::IndustrialFacility, EContainmentRating::BiosafetyLevel1,
		TEXT("Industrial pilot bioprocess hall equipped with 500-liter steam-sterilizable fermenters and automated dissolved O2 spargers."),
		303.15, 1.013, 65.0, true, false, false, false, true, true,
		{TEXT("Fermenter500L_Jacketed"), TEXT("MassFlowOxygenSparger"), TEXT("PeristalticFeedArray")},
		{TEXT("OffGasO2CO2Analyzer"), TEXT("DissolvedOxygenElectrode")}, {TEXT("YeastExtractBroth"), TEXT("GlucoseFeedstock70Pct")},
		true, true, true, false, false));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-BIO-002"), TEXT("FPLC Fast-Protein Chromatography Cold Room (4°C)"),
		ELaboratoryDiscipline::ChemicalBiologyFermentation, ELaboratoryTier::StandardAcademic, EContainmentRating::StandardAcademic,
		TEXT("Walk-in cold room running automated ÄKTA Pure FPLC systems for His-tag, ion-exchange, and size-exclusion purification."),
		277.15, 1.013, 14.0, false, false, false, false, false, true,
		{TEXT("AKTA_Pure_FPLC"), TEXT("FractionCollectorCold"), TEXT("PeristalticBufferPump")},
		{TEXT("InLineUVConductivityMonitor")}, {TEXT("NickelNTA_Resin"), TEXT("ImidazoleElutionBuffer")},
		true, true, false, false, false));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-BIO-003"), TEXT("Anaerobic Chamber Microbiome Cultivation Glovebox"),
		ELaboratoryDiscipline::ChemicalBiologyFermentation, ELaboratoryTier::StandardAcademic, EContainmentRating::BiosafetyLevel2,
		TEXT("Strictly anoxic vinyl chamber with palladium catalyst baskets maintaining 85% N2 / 10% H2 / 5% CO2 for gut anaerobes."),
		310.15, 1.013, 12.0, false, true, true, false, false, true,
		{TEXT("VinylAnaerobicGloveChamber"), TEXT("PalladiumCatalystBasket"), TEXT("AirlockVacuumPump")},
		{TEXT("AnaerobicGasIndicatorStrip")}, {TEXT("ResazurinRedoxIndicator"), TEXT("L_CysteineReducingAgent")},
		true, true, false, false, false));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-BIO-004"), TEXT("Cell-Free Enzymatic Biocatalysis Cascade Suite"),
		ELaboratoryDiscipline::ChemicalBiologyFermentation, ELaboratoryTier::IndustrialFacility, EContainmentRating::StandardAcademic,
		TEXT("Synthetic enzymatic cascade lab using continuous packed-bed immobilized enzyme flow reactors with cofactor regeneration."),
		298.15, 1.013, 18.0, false, false, false, false, false, true,
		{TEXT("ImmobilizedEnzymeReactor"), TEXT("FlowCellSpectrophotometer"), TEXT("DialysisConcentrator")},
		{TEXT("ContinuousFlowUVMonitor")}, {TEXT("NADH_Cofactor"), TEXT("GlucoseDehydrogenase")},
		true, true, false, false, false));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-BIO-005"), TEXT("Algal Photobioreactor Biodiesel Synthesis Array"),
		ELaboratoryDiscipline::ChemicalBiologyFermentation, ELaboratoryTier::StandardAcademic, EContainmentRating::StandardAcademic,
		TEXT("Helical glass tubular photobioreactor installation with adjustable LED banks and disc-stack centrifuge harvesting."),
		298.15, 1.013, 20.0, true, false, false, false, false, true,
		{TEXT("HelicalPhotobioreactor"), TEXT("PhotosyntheticLED_Array"), TEXT("DiscStackCentrifuge")},
		{TEXT("PhotosyntheticallyActiveRadiationSensor")}, {TEXT("ChlorellaNutrientSalts"), TEXT("CarbonDioxideGas")},
		true, true, false, false, false));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-BIO-006"), TEXT("Downstream Tangential Flow Filtration & Crystallization Bay"),
		ELaboratoryDiscipline::ChemicalBiologyFermentation, ELaboratoryTier::IndustrialFacility, EContainmentRating::CleanroomISOClass5To8,
		TEXT("Industrial protein isolation bay equipped with hollow-fiber ultrafiltration cassettes and controlled-cooling crystallizers."),
		293.15, 1.013, 28.0, true, false, false, false, false, true,
		{TEXT("TangentialFlowFiltrationSkid"), TEXT("ControlledCrystallizerVessel"), TEXT("MembraneFilterHolder")},
		{TEXT("TurbidityProbeInSitu")}, {TEXT("PEG_PrecipitantSol"), TEXT("AmmoniumSulfate")},
		true, true, false, false, false));
}

void ULaboratoryCatalogSubsystem::RegisterPetrochemicalLabs()
{
	AddLabDefinition(CreateLabDef(
		TEXT("LAB-PETRO-001"), TEXT("High-Pressure Fixed-Bed Heterogeneous Catalysis Reactor (200 bar)"),
		ELaboratoryDiscipline::PetrochemicalPolymer, ELaboratoryTier::IndustrialFacility, EContainmentRating::StandardAcademic,
		TEXT("Continuous high-pressure tubular reactor rated to 200 bar and 900 Kelvin for reforming and Fischer-Tropsch catalysis."),
		293.15, 1.013, 40.0, true, true, true, false, true, true,
		{TEXT("HastelloyFixedBedReactor"), TEXT("HighPressureGasCompressor"), TEXT("BackPressureRegulator")},
		{TEXT("GasChromatographTCD_FID")}, {TEXT("SyngasFeedMix"), TEXT("CobaltAluminaCatalyst")},
		true, true, true, true, false));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-PETRO-002"), TEXT("Fluidized Catalytic Cracking (FCC) Pilot Plant"),
		ELaboratoryDiscipline::PetrochemicalPolymer, ELaboratoryTier::IndustrialFacility, EContainmentRating::StandardAcademic,
		TEXT("Pilot refinery unit with circulating riser-regenerator loop for catalytic cracking of vacuum gas oil over zeolites."),
		295.15, 1.013, 55.0, true, true, false, false, true, true,
		{TEXT("FCC_RiserRegeneratorLoop"), TEXT("CatalystDisengagingCyclone"), TEXT("GasOilFeedPreheater")},
		{TEXT("RefineryGasAnalyzerGC")}, {TEXT("ZeoliteY_Catalyst"), TEXT("HeavyVacuumGasOil")},
		true, true, true, true, false));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-PETRO-003"), TEXT("Gel Permeation Chromatography (GPC) Polymer Molecular Weight Lab"),
		ELaboratoryDiscipline::PetrochemicalPolymer, ELaboratoryTier::StandardAcademic, EContainmentRating::StandardAcademic,
		TEXT("Polymer characterization facility equipped with refractive index, viscometric, and multi-angle light scattering GPC detectors."),
		298.15, 1.013, 16.0, false, false, false, false, true, true,
		{TEXT("GPC_TripleDetectionSystem"), TEXT("ColumnOvenStabilizer"), TEXT("DegasserUnit")},
		{TEXT("MultiAngleLightScatteringDetector")}, {TEXT("TetrahydrofuranHPLC"), TEXT("PolystyreneNarrowStandards")},
		true, true, true, false, false));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-PETRO-004"), TEXT("Twin-Screw Polymer Extrusion & Melt Rheometry Bay"),
		ELaboratoryDiscipline::PetrochemicalPolymer, ELaboratoryTier::IndustrialFacility, EContainmentRating::StandardAcademic,
		TEXT("Plastics processing hall with co-rotating twin-screw compounding extruder, water quench strand bath, and cone-plate rheometer."),
		293.15, 1.013, 60.0, true, true, false, false, true, true,
		{TEXT("TwinScrewExtruderCompounder"), TEXT("WaterQuenchStrandBath"), TEXT("RotaryStrandPelletizer")},
		{TEXT("RotationalConePlateRheometer")}, {TEXT("PolypropylenePellets"), TEXT("CarbonBlackMasterbatch")},
		true, true, true, false, false));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-PETRO-005"), TEXT("Living Anionic Polymerization Schlenk Line Bay"),
		ELaboratoryDiscipline::PetrochemicalPolymer, ELaboratoryTier::StandardAcademic, EContainmentRating::ExtremeVacuumInertGlovebox,
		TEXT("Dual-manifold high-vacuum and purified argon line setup for precision living anionic polymerization with sec-butyllithium."),
		293.15, 1.013, 20.0, false, true, true, true, true, true,
		{TEXT("DualManifoldSchlenkLine"), TEXT("AmpouleBreakSealRig"), TEXT("DiffusionPumpStation")},
		{TEXT("GasPermeationAnalyzer")}, {TEXT("secButyllithium"), TEXT("PurifiedStyrene"), TEXT("DryCyclohexane")},
		true, true, true, true, true));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-PETRO-006"), TEXT("Bitumen Hydro-processing & Asphalt Viscoelasticity Suite"),
		ELaboratoryDiscipline::PetrochemicalPolymer, ELaboratoryTier::StandardAcademic, EContainmentRating::StandardAcademic,
		TEXT("Civil infrastructure asphalt testing facility operating Dynamic Shear Rheometers and Bending Beam Rheometers."),
		293.15, 1.013, 22.0, true, false, false, false, true, true,
		{TEXT("DynamicShearRheometer"), TEXT("BendingBeamRheometer"), TEXT("RollingThinFilmOven")},
		{TEXT("PenetrometerAutomated")}, {TEXT("AsphaltBinderPG64_22"), TEXT("TrichloroethyleneSolvent")},
		true, true, true, false, false));
}

void ULaboratoryCatalogSubsystem::RegisterExplosivesLabs()
{
	AddLabDefinition(CreateLabDef(
		TEXT("LAB-EXPL-001"), TEXT("Nitration Continuous-Flow Microreactor with Chiller"),
		ELaboratoryDiscipline::ExplosivesEnergetics, ELaboratoryTier::IndustrialFacility, EContainmentRating::CleanroomISOClass5To8,
		TEXT("Silicon carbide microchannel continuous reactor equipped with recirculating glycol chiller (-20°C) and real-time thermal IR."),
		293.15, 1.013, 30.0, true, false, false, true, true, true,
		{TEXT("SiC_MicrochannelReactor"), TEXT("GlycolRecirculatingChiller"), TEXT("PistonMeteringPumps")},
		{TEXT("InfraredThermalCamera")}, {TEXT("FumingNitricAcid"), TEXT("ConcentratedSulfuricAcid"), TEXT("Glycerin")},
		true, true, true, true, true));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-EXPL-002"), TEXT("Instrumented Explosion Pit & High-Speed Schlieren Bunker"),
		ELaboratoryDiscipline::ExplosivesEnergetics, ELaboratoryTier::FrontierClassified, EContainmentRating::ExtremeVacuumInertGlovebox,
		TEXT("Reinforced underground blast bunker with Z-type Schlieren shockwave mirrors and 100,000 FPS ultra-high-speed camera."),
		293.15, 1.013, 45.0, true, false, false, false, true, true,
		{TEXT("ReinforcedBlastPitChamber"), TEXT("Z_SchlierenMirrorRig"), TEXT("PiezoelectricPressureGauges")},
		{TEXT("HighSpeedVideo100kFPS")}, {TEXT("PETN_StandardCharges"), TEXT("LeadAzidePrimers")},
		true, true, true, true, true));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-EXPL-003"), TEXT("Friction & Drop-Weight Impact Sensitivity Testing Cell"),
		ELaboratoryDiscipline::ExplosivesEnergetics, ELaboratoryTier::IndustrialFacility, EContainmentRating::StandardAcademic,
		TEXT("Standardized hazard characterization lab operating BAM porcelain friction testers and Kast drop-weight impact hammers."),
		293.15, 1.013, 12.0, false, false, false, false, true, true,
		{TEXT("BAM_FrictionApparatus"), TEXT("KastDropWeightHammer"), TEXT("AcousticBlastSensor")},
		{TEXT("DecibelSoundLevelMeter")}, {TEXT("RDX_ReferencePowder"), TEXT("PorcelainPegPlates")},
		true, true, true, true, true));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-EXPL-004"), TEXT("Composite Solid Rocket Propellant Planetary Mixer & Vacuum Curing Bay"),
		ELaboratoryDiscipline::ExplosivesEnergetics, ELaboratoryTier::FrontierClassified, EContainmentRating::ExtremeVacuumInertGlovebox,
		TEXT("Explosion-proof planetary vacuum mixer and temperature-controlled curing oven for ammonium perchlorate HTPB propellants."),
		298.15, 1.013, 50.0, true, true, true, false, true, true,
		{TEXT("ExplosionProofPlanetaryMixer"), TEXT("VacuumCuringOven"), TEXT("OxidizerSifterGlovebox")},
		{TEXT("ShoreDurometerMeter")}, {TEXT("AmmoniumPerchlorate200um"), TEXT("HTPB_Polymer"), TEXT("AluminumPowderSpherical")},
		true, true, true, true, true));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-EXPL-005"), TEXT("Thermobaric Formulation & Calorimetric Bomb Vessel Vault"),
		ELaboratoryDiscipline::ExplosivesEnergetics, ELaboratoryTier::IndustrialFacility, EContainmentRating::ExtremeVacuumInertGlovebox,
		TEXT("Heavy oxygen bomb calorimetry cell for measuring detonation heat of pyrophoric aluminum and boron thermobaric formulations."),
		293.15, 1.013, 20.0, true, true, true, false, true, true,
		{TEXT("ParrOxygenCombustionBomb"), TEXT("ArgonInertHandlingBox"), TEXT("RuptureDiscMonitor")},
		{TEXT("BombCalorimeterDigital")}, {TEXT("BoronNanopowder"), TEXT("MagnesiumPowder"), TEXT("OxygenGasUHP")},
		true, true, true, true, true));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-EXPL-006"), TEXT("Primary Explosive Azide & Fulminate Micro-Handling Chamber"),
		ELaboratoryDiscipline::ExplosivesEnergetics, ELaboratoryTier::FrontierClassified, EContainmentRating::ExtremeVacuumInertGlovebox,
		TEXT("Electrostatic-grounded micro-handling station behind laminated Lexan blast shields for lead azide and mercury fulminate."),
		293.15, 1.013, 15.0, false, false, false, false, true, true,
		{TEXT("GroundedCopperWorkbench"), TEXT("StaticIonizerBlower"), TEXT("PolycarbonateBlastShield")},
		{TEXT("OpticalStereomicroscope")}, {TEXT("SodiumAzide"), TEXT("LeadNitrate"), TEXT("MercuryMetal")},
		true, true, true, true, true));
}

void ULaboratoryCatalogSubsystem::RegisterAstrochemistryLabs()
{
	AddLabDefinition(CreateLabDef(
		TEXT("LAB-ASTRO-001"), TEXT("Ultra-High Vacuum Interstellar Ice Analog Chamber (10 K)"),
		ELaboratoryDiscipline::AstrochemistryPlanetary, ELaboratoryTier::FrontierClassified, EContainmentRating::ExtremeVacuumInertGlovebox,
		TEXT("10 Kelvin closed-cycle helium cold-head in a turbomolecular pumped UHV chamber (10^-10 mbar) with transmission FTIR."),
		10.0, 0.0000000001, 35.0, true, true, false, true, false, true,
		{TEXT("ClosedCycleHeliumColdHead"), TEXT("UHV_ChamberTurbopump"), TEXT("GasDosingMicrocapillary")},
		{TEXT("TransmissionFTIR_Cryo")}, {TEXT("MethanolIcePrecursor"), TEXT("CarbonMonoxideGas"), TEXT("WaterVaporUHP")},
		true, true, false, false, false));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-ASTRO-002"), TEXT("Mars Environmental Simulation Wind Tunnel & UV Pod"),
		ELaboratoryDiscipline::AstrochemistryPlanetary, ELaboratoryTier::IndustrialFacility, EContainmentRating::ExtremeVacuumInertGlovebox,
		TEXT("Low-pressure CO2 chamber (6 mbar) with solar deuterium UV simulator and Mars regolith simulant dust storm loop."),
		210.15, 0.006, 25.0, true, true, false, true, false, true,
		{TEXT("MarsAtmosphereChamber"), TEXT("DeuteriumSolarUVSimulator"), TEXT("RegolithDustLoop")},
		{TEXT("InSituRamanSpectrometer")}, {TEXT("CarbonDioxideGasPurified"), TEXT("JSC_Mars1_RegolithSimulant")},
		true, true, false, false, false));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-ASTRO-003"), TEXT("Carbonaceous Chondrite Meteorite Acid Dissolution Cleanroom"),
		ELaboratoryDiscipline::AstrochemistryPlanetary, ELaboratoryTier::IndustrialFacility, EContainmentRating::CleanroomISOClass1To4,
		TEXT("Metal-free laminar flow cleanroom with perchloric and hydrofluoric acid digestion Teflon bombs for chondritic meteorites."),
		293.15, 1.015, 20.0, false, false, false, false, true, true,
		{TEXT("TeflonAcidDigestionBomb"), TEXT("PerchloricAcidFumeHood"), TEXT("SubBoilingAcidStill")},
		{TEXT("ICPMS_TraceElements")}, {TEXT("HydrofluoricAcidUltraPure"), TEXT("PerchloricAcidUltraPure")},
		true, true, true, false, false));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-ASTRO-004"), TEXT("Titan Cryogenic Methane/Ethane Lake Equilibrium Reactor"),
		ELaboratoryDiscipline::AstrochemistryPlanetary, ELaboratoryTier::FrontierClassified, EContainmentRating::ExtremeVacuumInertGlovebox,
		TEXT("Liquid nitrogen jacketed optical cell operating at 94 Kelvin and 1.5 bar N2 for Titan hydrocarbon lake phase equilibrium."),
		94.15, 1.500, 30.0, true, true, true, true, false, true,
		{TEXT("TitanCryogenicPressureCell"), TEXT("SapphireOpticalWindowSet"), TEXT("CryogenicLiquidNitrogenJacket")},
		{TEXT("ImmersionRamanFiberProbe")}, {TEXT("MethaneGasUltraPure"), TEXT("EthaneGasUltraPure"), TEXT("NitrogenGas5_5")},
		true, true, false, false, false));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-ASTRO-005"), TEXT("Cometary Volatiles Sublimation & Gas Jet Analyzer"),
		ELaboratoryDiscipline::AstrochemistryPlanetary, ELaboratoryTier::FrontierClassified, EContainmentRating::ExtremeVacuumInertGlovebox,
		TEXT("Thermal desorption vacuum chamber coupled with quadrupole mass spectrometer gas sniffers for cometary ice analogs."),
		150.15, 0.00001, 28.0, true, true, false, true, false, true,
		{TEXT("CometaryIceSublimationStage"), TEXT("MicrocapillaryGasInjector"), TEXT("TurbomolecularSkid")},
		{TEXT("QuadrupoleMassSpectrometerGas")}, {TEXT("FormaldehydeGas"), TEXT("HydrogenCyanideIceSimulant")},
		true, true, false, false, false));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-ASTRO-006"), TEXT("Planetary Regolith Hydrothermal Leaching & Carbonation Cell"),
		ELaboratoryDiscipline::AstrochemistryPlanetary, ELaboratoryTier::IndustrialFacility, EContainmentRating::StandardAcademic,
		TEXT("In-situ resource utilization autoclave investigating serpentinization and supercritical CO2 mineral carbonation of regolith."),
		373.15, 50.000, 35.0, true, true, false, false, true, true,
		{TEXT("ParrHydrothermalAutoclave"), TEXT("SupercriticalCO2BoosterPump"), TEXT("SlurrySamplingValve")},
		{TEXT("InSitupHHighPressureProbe")}, {TEXT("OlivinePowderSimulant"), TEXT("SupercriticalCO2")},
		true, true, true, false, false));
}

void ULaboratoryCatalogSubsystem::RegisterAlchemyLabs()
{
	AddLabDefinition(CreateLabDef(
		TEXT("LAB-ALCH-001"), TEXT("Athanor Tower & Multi-Tier Sand Bath Calcination Chamber"),
		ELaboratoryDiscipline::AncientAlchemySpagyrics, ELaboratoryTier::ImprovisedField, EContainmentRating::UnratedAmbient,
		TEXT("Self-feeding charcoal gravity tower furnace with graded iron sand baths for steady philosophical digestion."),
		293.15, 1.013, 0.0, false, false, false, false, false, true,
		{TEXT("CharcoalAthanorTower"), TEXT("TieredSandBathDish"), TEXT("CeramicCucurbitRetort")},
		{TEXT("PhilosophicalWaxScale")}, {TEXT("PurifiedCharcoalLumps"), TEXT("RiverSandGraded")},
		false, true, false, false, false));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-ALCH-002"), TEXT("Pelican Circulatory Distillation & Hermes Vas Reflex Vault"),
		ELaboratoryDiscipline::AncientAlchemySpagyrics, ELaboratoryTier::StandardAcademic, EContainmentRating::UnratedAmbient,
		TEXT("Hand-blown dual-beak glass Pelican continuous condensation vessel sealed hermetically with lead lute."),
		293.15, 1.013, 0.0, false, false, false, false, false, true,
		{TEXT("GlassPelicanVessel"), TEXT("BeeswaxCirculationBath"), TEXT("HermeticLuteSealKit")},
		{TEXT("HourglassTimer")}, {TEXT("SpiritOfWine"), TEXT("HermeticLutingClay")},
		false, true, false, false, false));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-ALCH-003"), TEXT("Dew of May Botanical Collection & Solar Imbibition Yard"),
		ELaboratoryDiscipline::AncientAlchemySpagyrics, ELaboratoryTier::ImprovisedField, EContainmentRating::UnratedAmbient,
		TEXT("Open-air celestial harvesting yard using stretched linen sheets and glazed quartz jars for morning dew collection."),
		285.15, 1.013, 0.0, false, false, false, false, false, true,
		{TEXT("LinenDewHarvestingFrame"), TEXT("QuartzSolarDigestionJar"), TEXT("TerraCottaEvaporationPan")},
		{TEXT("AstrologicalAstrolabe")}, {TEXT("DewOfMayHarvested"), TEXT("RainwaterSpringRun")},
		false, false, false, false, false));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-ALCH-004"), TEXT("Hermetic Cupellation & Bone-Ash Slagging Hearth"),
		ELaboratoryDiscipline::AncientAlchemySpagyrics, ELaboratoryTier::StandardAcademic, EContainmentRating::UnratedAmbient,
		TEXT("Forced-air muffle furnace with bone-ash porous cupel dishes for absorbing base lead and separating noble silver and gold."),
		298.15, 1.013, 5.0, false, false, false, false, true, true,
		{TEXT("BoneAshCupelArray"), TEXT("HandBellowsMuffleFurnace"), TEXT("CrucibleTongsHeavy")},
		{TEXT("TouchstoneAssayNeedles")}, {TEXT("BoneAshPowder"), TEXT("LithargeLeadOxide"), TEXT("NativeSilverOre")},
		false, true, true, false, false));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-ALCH-005"), TEXT("Spagyric Salt of Tartar & Vitriol Philosophical Extraction Cell"),
		ELaboratoryDiscipline::AncientAlchemySpagyrics, ELaboratoryTier::StandardAcademic, EContainmentRating::UnratedAmbient,
		TEXT("Retort distillation facility for extracting spirit of vitriol (sulfuric acid) and calcining tartar potassium carbonate."),
		293.15, 1.013, 2.0, false, false, false, false, true, true,
		{TEXT("StonewareRetortReceiver"), TEXT("IronSandEvaporatorDish"), TEXT("CastIronMortarPestle")},
		{TEXT("HydrometerBaume")}, {TEXT("GreenVitriolIronSulfate"), TEXT("CrudePotassiumBitartrate")},
		false, true, true, false, false));

	AddLabDefinition(CreateLabDef(
		TEXT("LAB-ALCH-006"), TEXT("Magnum Opus Triple-Sealed Aludel Furnace of the Philosophers"),
		ELaboratoryDiscipline::AncientAlchemySpagyrics, ELaboratoryTier::FrontierClassified, EContainmentRating::ExtremeVacuumInertGlovebox,
		TEXT("The supreme furnace of the Adepts holding the philosophical egg hermetically sealed above the eternal lamp of Athys."),
		313.15, 1.013, 1.0, false, false, true, false, false, true,
		{TEXT("AludelSublimationTower"), TEXT("HermeticGlassPhilosophicalEgg"), TEXT("EternalLampOfAthys")},
		{TEXT("HermeticColorComparator")}, {TEXT("PhilosophicalMercury"), TEXT("PhilosophicalSulfur")},
		true, true, true, true, false));
}
