// Copyright (c) 2026 Mert Cobanoglu. All Rights Reserved.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Safety/FacilityIncidentTypes.h"
#include "Safety/FacilityIncidentManager.h"
#include "Safety/EmergencyStationActor.h"
#include "Safety/EmergencyTriageSubsystem.h"
#include "Safety/SafetyStateComponent.h"
#include "Safety/SafetyEventPipeline.h"

#if WITH_DEV_AUTOMATION_TESTS

// TC-SAFETY-004-A: Incident State Transition & Lifecycle
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSafetyFacilityIncidentLifecycleTest,
	"Labcraft.Safety.Facility.IncidentLifecycle",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSafetyFacilityIncidentLifecycleTest::RunTest(const FString& Parameters)
{
	// 1. Arrange: Create incident manager and register glassware rupture with hot toluene
	AFacilityIncidentManager* Manager = NewObject<AFacilityIncidentManager>();
	Manager->InitializeManager();

	FFacilityIncidentParams RuptureParams;
	RuptureParams.IncidentType = EFacilityIncidentType::GlasswareRupture;
	RuptureParams.Location = FVector(100.0f, 200.0f, 85.0f);
	RuptureParams.ChemicalSpecies = FName("Toluene");
	RuptureParams.VolumeMl = 200.0;
	RuptureParams.TemperatureKelvin = 383.15; // 110 deg C
	RuptureParams.InitialThermalKw = 15.0;

	const FGuid IncidentId = Manager->SpawnIncident(RuptureParams);
	TestTrue(TEXT("Incident ID must be valid"), IncidentId.IsValid());

	// Verify initial state: Active
	FFacilityIncidentRecord IncidentRecord;
	TestTrue(TEXT("Incident record must exist"), Manager->GetIncident(IncidentId, IncidentRecord));
	TestEqual(TEXT("Initial incident state must be Active"), IncidentRecord.CurrentState, EIncidentLifecycleState::Active);
	TestEqual(TEXT("Incident type must match parameters"), IncidentRecord.IncidentType, EFacilityIncidentType::GlasswareRupture);

	// 2. Act: Advance to Contained (flame suppressed / perimeter isolated)
	const bool bContained = Manager->TransitionIncidentState(IncidentId, EIncidentLifecycleState::Contained);
	TestTrue(TEXT("Transition to Contained should succeed"), bContained);
	Manager->GetIncident(IncidentId, IncidentRecord);
	TestEqual(TEXT("State must be Contained"), IncidentRecord.CurrentState, EIncidentLifecycleState::Contained);

	// 3. Act: Apply absorbent/neutralizer to advance to Neutralized
	const bool bNeutralized = Manager->TransitionIncidentState(IncidentId, EIncidentLifecycleState::Neutralized);
	TestTrue(TEXT("Transition to Neutralized should succeed"), bNeutralized);
	Manager->GetIncident(IncidentId, IncidentRecord);
	TestEqual(TEXT("State must be Neutralized"), IncidentRecord.CurrentState, EIncidentLifecycleState::Neutralized);

	// 4. Act: Repair damaged apparatus
	const bool bRepaired = Manager->TransitionIncidentState(IncidentId, EIncidentLifecycleState::Repaired);
	TestTrue(TEXT("Transition to Repaired should succeed"), bRepaired);
	Manager->GetIncident(IncidentId, IncidentRecord);
	TestEqual(TEXT("State must be Repaired"), IncidentRecord.CurrentState, EIncidentLifecycleState::Repaired);

	// 5. Act: Final QA verification
	const bool bClean = Manager->TransitionIncidentState(IncidentId, EIncidentLifecycleState::VerifiedClean);
	TestTrue(TEXT("Transition to VerifiedClean should succeed"), bClean);
	Manager->GetIncident(IncidentId, IncidentRecord);
	TestEqual(TEXT("Final state must be VerifiedClean"), IncidentRecord.CurrentState, EIncidentLifecycleState::VerifiedClean);

	// Verify active count drops to 0
	TestEqual(TEXT("No active unresolved incidents remain"), Manager->GetActiveIncidentCount(), 0);

	return true;
}

// TC-SAFETY-004-B: Thermal Runaway Fire Extinguishment
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSafetyThermalRunawayExtinguishmentTest,
	"Labcraft.Safety.Facility.ThermalFireExtinguishment",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSafetyThermalRunawayExtinguishmentTest::RunTest(const FString& Parameters)
{
	AFacilityIncidentManager* Manager = NewObject<AFacilityIncidentManager>();
	Manager->InitializeManager();

	// Create burning hexane pool fire: 0.5m radius, 50 kW heat release rate
	FFacilityIncidentParams FireParams;
	FireParams.IncidentType = EFacilityIncidentType::ThermalRunawayFire;
	FireParams.Location = FVector(0.0f, 0.0f, 0.0f);
	FireParams.ChemicalSpecies = FName("Hexane");
	FireParams.VolumeMl = 500.0;
	FireParams.TemperatureKelvin = 1100.0;
	FireParams.InitialThermalKw = 50.0;
	FireParams.FireRadiusMeters = 0.5;

	const FGuid FireId = Manager->SpawnIncident(FireParams);
	TestTrue(TEXT("Fire incident ID must be valid"), FireId.IsValid());

	FFacilityIncidentRecord FireRecord;
	Manager->GetIncident(FireId, FireRecord);
	TestTrue(TEXT("Fire must be active and burning"), FireRecord.bIsBurning);
	TestNearlyEqual(TEXT("Heat output must be 50 kW"), FireRecord.CurrentThermalKw, 50.0, 0.1);

	// Discharge CO2 extinguisher directly at fire base for 3.0 seconds
	// CO2 suppression rate = 20 kW/s of heat reduction, extinguishing threshold < 1.0 kW
	const bool bExtinguished = Manager->ApplyFireExtinguisher(FireId, EExtinguisherAgentType::CarbonDioxide, 3.0);

	TestTrue(TEXT("Fire must be extinguished after 3.0s CO2 discharge"), bExtinguished);

	Manager->GetIncident(FireId, FireRecord);
	TestFalse(TEXT("Fire flame node must not be burning"), FireRecord.bIsBurning);
	TestEqual(TEXT("Thermal output drops to 0 kW"), FireRecord.CurrentThermalKw, 0.0);
	TestEqual(TEXT("Reignition probability drops to 0.0"), FireRecord.ReignitionProbability, 0.0);
	TestEqual(TEXT("Extinguished fire automatically enters Contained state"), FireRecord.CurrentState, EIncidentLifecycleState::Contained);

	return true;
}

// TC-SAFETY-004-C: Emergency Eyewash & Safety Shower Flush
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSafetyEmergencyFlushStationTest,
	"Labcraft.Safety.Facility.EmergencyFlushStation",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSafetyEmergencyFlushStationTest::RunTest(const FString& Parameters)
{
	USafetyStateComponent* SafetyComp = NewObject<USafetyStateComponent>();
	SafetyComp->InitializeSafetyState();

	// Contaminate player face with concentrated sulfuric acid (Load = 90.0)
	const FGameplayTag FacialZone = FGameplayTag::RequestGameplayTag(FName("Zone.Player.Head.Face"));
	SafetyComp->DepositContamination(EContaminationTrack::Chemical, 90.0, FName("H2SO4"));
	SafetyComp->ApplyChemicalCorrosion(FacialZone, 45.0, 0.0); // Severe corrosive chemical contact

	TestNearlyEqual(TEXT("Initial facial chemical load is 90.0"),
		SafetyComp->GetContaminationTrackLoad(EContaminationTrack::Chemical), 90.0, 1e-3);
	TestTrue(TEXT("Corrosion must be actively progressing"), SafetyComp->IsCorrosionActiveOnZone(FacialZone));

	// Emergency Eyewash Station: Pull lever and flush for 20.0 seconds
	// Model: Load(t) = Load_0 * (0.15)^(t / 10.0s)
	// For t = 20.0s: Load(20) = 90.0 * (0.15)^2 = 90.0 * 0.0225 = 2.025 (< 2.1)
	AEmergencyStationActor* EyewashStation = NewObject<AEmergencyStationActor>();
	EyewashStation->StationType = EEmergencyStationType::Eyewash;
	EyewashStation->ActivateStation(SafetyComp);

	// Simulate 20.0 seconds of continuous flushing
	EyewashStation->TickFlush(SafetyComp, 20.0);

	const double FinalChemicalLoad = SafetyComp->GetContaminationTrackLoad(EContaminationTrack::Chemical);
	TestNearlyEqual(TEXT("Facial contamination decays by 85% per 10s (approx 2.025 at 20s)"),
		FinalChemicalLoad, 2.025, 0.1);
	TestTrue(TEXT("Contamination is strictly under 2.1"), FinalChemicalLoad < 2.1);
	TestFalse(TEXT("Active corrosive chemical progression must be halted by dilution"),
		SafetyComp->IsCorrosionActiveOnZone(FacialZone));

	return true;
}

// TC-SAFETY-004-D: Chemical Spill Neutralization Reaction
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSafetyChemicalSpillNeutralizationTest,
	"Labcraft.Safety.Facility.ChemicalSpillNeutralization",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSafetyChemicalSpillNeutralizationTest::RunTest(const FString& Parameters)
{
	AFacilityIncidentManager* Manager = NewObject<AFacilityIncidentManager>();
	Manager->InitializeManager();

	// Puddle of 1.0 M Nitric Acid (HNO3), pH ~ 0.0, 500 mL
	FFacilityIncidentParams AcidSpill;
	AcidSpill.IncidentType = EFacilityIncidentType::FloorSpillPuddle;
	AcidSpill.Location = FVector(50.0f, 50.0f, 0.0f);
	AcidSpill.ChemicalSpecies = FName("HNO3");
	AcidSpill.VolumeMl = 500.0;
	AcidSpill.ConcentrationMolar = 1.0;
	AcidSpill.InitialPH = 0.0;

	const FGuid SpillId = Manager->SpawnIncident(AcidSpill);
	FFacilityIncidentRecord Record;
	Manager->GetIncident(SpillId, Record);
	TestTrue(TEXT("Acid spill has active corrosive tag"), Record.HazardTags.Contains(FName("Hazard.Corrosive")));
	TestEqual(TEXT("Initial pH is 0.0"), Record.CurrentPH, 0.0);

	// Apply Calcium Carbonate (CaCO3) neutralizer powder
	// Reaction: 2 HNO3 + CaCO3 -> Ca(NO3)2 + H2O + CO2
	// Target pH: 6.8 +/- 0.3
	const bool bNeutralized = Manager->ApplySpillNeutralizer(SpillId, FName("CalciumCarbonate"), 1.2 /* Stoichiometric excess */);

	TestTrue(TEXT("Neutralizer application must succeed"), bNeutralized);

	Manager->GetIncident(SpillId, Record);
	TestNearlyEqual(TEXT("Neutralized spill pH reaches 6.8 +/- 0.3"), Record.CurrentPH, 6.8, 0.3);
	TestFalse(TEXT("Corrosive hazard tag must be removed once pH reaches neutral range"),
		Record.HazardTags.Contains(FName("Hazard.Corrosive")));
	TestEqual(TEXT("Incident state transitions to Neutralized"), Record.CurrentState, EIncidentLifecycleState::Neutralized);

	return true;
}

// TC-SAFETY-004-E: Clinic Triage Recovery (No Game Over)
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSafetyClinicTriageRecoveryTest,
	"Labcraft.Safety.Facility.ClinicTriageRecovery",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSafetyClinicTriageRecoveryTest::RunTest(const FString& Parameters)
{
	USafetyStateComponent* SafetyComp = NewObject<USafetyStateComponent>();
	SafetyComp->InitializeSafetyState();

	// Induce lethal-equivalent state: severe toxic vapor inhalation and third-degree burn
	const FGameplayTag FacialZone = FGameplayTag::RequestGameplayTag(FName("Zone.Player.Head.Face"));
	const FGameplayTag ChestZone = FGameplayTag::RequestGameplayTag(FName("Zone.Player.Torso.Chest"));

	SafetyComp->ApplyThermalBurn(ChestZone, 95.0, 0.0); // Critical thermal burn
	SafetyComp->ApplyToxicInhalation(95.0, 0.0);        // Critical systemic toxicity
	SafetyComp->EvaluateIncapacitation();

	TestTrue(TEXT("Safety component marks player as incapacitated"), SafetyComp->IsIncapacitated());
	TestEqual(TEXT("Consciousness state must be Incapacitated"),
		SafetyComp->GetConsciousnessState(), EPlayerConsciousnessState::Incapacitated);

	// Trigger Clinic Triage Recovery
	UEmergencyTriageSubsystem* TriageSubsystem = NewObject<UEmergencyTriageSubsystem>();
	TriageSubsystem->InitializeSubsystem();

	float UnbankedSkillXP = 1000.0f;
	const FEmergencyEvacuationResult EvacResult = TriageSubsystem->ProcessEmergencyEvacuation(
		SafetyComp,
		FacialZone,
		UnbankedSkillXP
	);

	TestTrue(TEXT("Evacuation must be successful"), EvacResult.bEvacuationSuccessful);
	TestFalse(TEXT("No game over / permadeath triggered"), EvacResult.bTriggeredGameOver);

	// Post-triage state checks:
	TestFalse(TEXT("Player is no longer incapacitated"), SafetyComp->IsIncapacitated());
	TestEqual(TEXT("Consciousness restored to Conscious"),
		SafetyComp->GetConsciousnessState(), EPlayerConsciousnessState::Conscious);

	// Systemic toxicity cleared to 0.0
	TestEqual(TEXT("Life-support clears systemic toxicity to 0.0"),
		SafetyComp->GetInjurySeverity(EInjuryConditionType::SystemicToxicity), 0.0);

	// Thermal burn bandaged/stabilized (capped at manageable 10.0 healing stage)
	TestTrue(TEXT("Burn severity reduced to bandaged stage (<= 15.0)"),
		SafetyComp->GetInjurySeverity(EInjuryConditionType::ThermalBurn) <= 15.0);

	// 10% unbanked XP deduction
	TestNearlyEqual(TEXT("10% unbanked XP penalty applied (1000 -> 900)"),
		UnbankedSkillXP, 900.0f, 0.1f);

	// Procedural cosmetic scar applied
	TestTrue(TEXT("Procedural scar cosmetic parameter applied to injured facial zone"),
		EvacResult.bCosmeticScarApplied);
	TestEqual(TEXT("Scar record zone tag matches injured zone"),
		EvacResult.ScarZoneTag, FacialZone);

	return true;
}

// TC-SAFETY-004-F: Creative Mode Immunity Verification
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSafetyCreativeModeBypassTest,
	"Labcraft.Safety.Facility.CreativeModeBypass",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSafetyCreativeModeBypassTest::RunTest(const FString& Parameters)
{
	USafetyStateComponent* SafetyComp = NewObject<USafetyStateComponent>();
	SafetyComp->InitializeSafetyState();

	// Enable Creative Mode immunity
	SafetyComp->SetImmuneToInjuries(true);
	TestTrue(TEXT("Immunity to injuries must be active"), SafetyComp->IsImmuneToInjuries());

	// Expose character to lethal thermal and corrosive event
	const FGameplayTag TorsoZone = FGameplayTag::RequestGameplayTag(FName("Zone.Player.Torso"));
	SafetyComp->ApplyThermalBurn(TorsoZone, 100.0, 0.0);
	SafetyComp->ApplyChemicalCorrosion(TorsoZone, 100.0, 0.0);
	SafetyComp->ApplyToxicInhalation(100.0, 0.0);
	SafetyComp->EvaluateIncapacitation();

	// Verify all injury conditions remained at 0.0 and character is NOT incapacitated
	TestEqual(TEXT("Thermal burn severity remains 0.0 in Creative Mode"),
		SafetyComp->GetInjurySeverity(EInjuryConditionType::ThermalBurn), 0.0);
	TestEqual(TEXT("Chemical corrosion severity remains 0.0 in Creative Mode"),
		SafetyComp->GetInjurySeverity(EInjuryConditionType::ChemicalCorrosion), 0.0);
	TestEqual(TEXT("Systemic toxicity remains 0.0 in Creative Mode"),
		SafetyComp->GetInjurySeverity(EInjuryConditionType::SystemicToxicity), 0.0);
	TestFalse(TEXT("Player must never be incapacitated in Creative Mode"),
		SafetyComp->IsIncapacitated());

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
