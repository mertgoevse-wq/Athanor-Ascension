// Copyright (c) 2026 Mert Gövse. All Rights Reserved.

#include "Quests/PIDefenseSubsystem.h"

void UPIDefenseSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	LatestScorecard = FPIDefenseScorecard();
}

void UPIDefenseSubsystem::Deinitialize()
{
	Super::Deinitialize();
}

FPIDefenseScorecard UPIDefenseSubsystem::SubmitPortfolioForAccreditation(const FPIDefenseCandidatePortfolio& Portfolio)
{
	LatestScorecard = FPIDefenseScorecard();
	LatestScorecard.EvaluatePortfolio(Portfolio);

	OnPIDefenseConcluded.Broadcast(LatestScorecard.FinalResult, LatestScorecard.CompositeScore);
	return LatestScorecard;
}
