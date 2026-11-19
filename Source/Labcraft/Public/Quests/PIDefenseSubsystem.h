// Copyright (c) 2026 Mert Gövse. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Quests/PIDefenseTypes.h"
#include "PIDefenseSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnPIDefenseConcluded, EPIDefenseResult, Result, float, CompositeScore);

/**
 * Subsystem governing the climactic Principal Investigator accreditation defense before the Council.
 */
UCLASS()
class LABCRAFT_API UPIDefenseSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/**
	 * Submits portfolio and executes deterministic jury evaluation.
	 */
	UFUNCTION(BlueprintCallable, Category = "PI Defense")
	FPIDefenseScorecard SubmitPortfolioForAccreditation(const FPIDefenseCandidatePortfolio& Portfolio);

	UFUNCTION(BlueprintPure, Category = "PI Defense")
	FPIDefenseScorecard GetLatestScorecard() const { return LatestScorecard; }

	UFUNCTION(BlueprintPure, Category = "PI Defense")
	bool IsGrandmasterPIAccredited() const { return LatestScorecard.FinalResult == EPIDefenseResult::PassWithHighDistinction; }

	UPROPERTY(BlueprintAssignable, Category = "PI Defense")
	FOnPIDefenseConcluded OnPIDefenseConcluded;

private:
	FPIDefenseScorecard LatestScorecard;
};
