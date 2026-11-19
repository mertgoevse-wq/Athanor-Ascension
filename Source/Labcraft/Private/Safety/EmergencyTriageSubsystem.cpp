// Copyright (c) 2026 Mert Cobanoglu. All Rights Reserved.

#include "Safety/EmergencyTriageSubsystem.h"

UEmergencyTriageSubsystem::UEmergencyTriageSubsystem()
{
}

void UEmergencyTriageSubsystem::InitializeSubsystem()
{
	RecordedPermanentScars.Empty();
}

FEmergencyEvacuationResult UEmergencyTriageSubsystem::ProcessEmergencyEvacuation(
	USafetyStateComponent* InSafetyComponent,
	const FGameplayTag& InPrimaryInjuredZone,
	float& InOutUnbankedSkillXP)
{
	FEmergencyEvacuationResult Result;
	if (!InSafetyComponent)
	{
		return Result;
	}

	// 1. Life-Support Stabilization:
	// Acute systemic toxicity is cleared to 0.0 via clinical antidotes and hemodialysis
	InSafetyComponent->SetConditionSeverity(EInjuryConditionType::AcuteSystemicToxicity, 0.0);

	// Severe thermal burns are debrided, bandaged, and stabilized (reduced to manageable healing level <= 10.0)
	const double CurrentBurn = InSafetyComponent->GetInjurySeverity(EInjuryConditionType::ThermalBurn);
	if (CurrentBurn > 15.0)
	{
		InSafetyComponent->SetConditionSeverity(EInjuryConditionType::ThermalBurn, 10.0);
	}

	// Severe chemical corrosion is neutralized and bandaged
	const double CurrentCorrosion = InSafetyComponent->GetInjurySeverity(EInjuryConditionType::ChemicalCorrosion);
	if (CurrentCorrosion > 15.0)
	{
		InSafetyComponent->SetConditionSeverity(EInjuryConditionType::ChemicalCorrosion, 10.0);
	}
	InSafetyComponent->HaltAllActiveCorrosion();

	// Inhalation injury is oxygen-stabilized
	const double CurrentInhalation = InSafetyComponent->GetInjurySeverity(EInjuryConditionType::InhalationInjury);
	if (CurrentInhalation > 15.0)
	{
		InSafetyComponent->SetConditionSeverity(EInjuryConditionType::InhalationInjury, 10.0);
	}

	// Glass lacerations are sutured
	const double CurrentLaceration = InSafetyComponent->GetInjurySeverity(EInjuryConditionType::GlassLaceration);
	if (CurrentLaceration > 15.0)
	{
		InSafetyComponent->SetConditionSeverity(EInjuryConditionType::GlassLaceration, 5.0);
	}

	// Restore consciousness to Conscious
	InSafetyComponent->SetConsciousnessState(EPlayerConsciousnessState::Conscious);

	// 2. Discipline XP Penalty: 10% deduction from unbanked skill progression
	const float XpPenalty = InOutUnbankedSkillXP * 0.10f;
	InOutUnbankedSkillXP = FMath::Max(0.0f, InOutUnbankedSkillXP - XpPenalty);
	Result.DeducedSkillXP = XpPenalty;

	// 3. Procedural Cosmetic Scarring:
	if (InPrimaryInjuredZone.IsValid())
	{
		RecordedPermanentScars.AddUnique(InPrimaryInjuredZone);
		Result.bCosmeticScarApplied = true;
		Result.ScarZoneTag = InPrimaryInjuredZone;
	}

	// 4. No-Game-Over Guarantee (GDD §1.4, §3.10):
	Result.bEvacuationSuccessful = true;
	Result.bTriggeredGameOver = false;
	Result.ClinicRespawnLocation = FVector(0.0f, 0.0f, 100.0f); // Clinic triage bed

	OnEmergencyEvacuationCompleted.Broadcast(Result);

	return Result;
}

bool UEmergencyTriageSubsystem::HasScarOnZone(const FGameplayTag& ZoneTag) const
{
	return RecordedPermanentScars.Contains(ZoneTag);
}
