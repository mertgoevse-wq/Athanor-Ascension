// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "Progression/SkillProgressionTypes.h"
#include "Progression/SkillProgressionSubsystem.h"
#include "LaboratoryTerminalActor.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnTerminalBankingCompletedSignature, const FString&, TerminalID, double, BankedAmount);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnTerminalBankingBlockedByHazardSignature, const FString&, TerminalID, const FGameplayTagContainer&, BlockingHazards);

/**
 * Interactive physical terminal actor located inside laboratory benches and workstations.
 * Enables researchers to secure experimental unbanked XP, evaluate tier advancements, and allocate perks.
 */
UCLASS()
class LABCRAFT_API ALaboratoryTerminalActor : public AActor
{
	GENERATED_BODY()

public:
	ALaboratoryTerminalActor();

	/** Unique identification tag for this terminal workstation */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terminal|Properties")
	FString TerminalID = TEXT("TERM-DEFAULT-001");

	/** Discipline associated with this laboratory bench */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terminal|Properties")
	EDisciplineSkillTree FacilityDiscipline = EDisciplineSkillTree::OrganicChemistry;

	/** Operational status of the computer terminal */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terminal|Properties")
	bool bIsOperational = true;

	/** Active environmental hazard tags currently present in this laboratory room */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terminal|Safety")
	FGameplayTagContainer ActiveRoomHazards;

	/** Evaluates whether banking can currently be executed at this terminal */
	UFUNCTION(BlueprintPure, Category = "Terminal|Interaction")
	bool CanPerformBanking() const;

	/** Interacts with terminal to bank 100% of unbanked XP via the progression subsystem */
	UFUNCTION(BlueprintCallable, Category = "Terminal|Interaction")
	bool InteractBankXP(USkillProgressionSubsystem* ProgressionSubsystem, double& OutBankedXP);

	/** Resets and refunds all perks allocated to a specific discipline */
	UFUNCTION(BlueprintCallable, Category = "Terminal|Interaction")
	bool InteractRespec(USkillProgressionSubsystem* ProgressionSubsystem, EDisciplineSkillTree Discipline);

	/** Adds or removes a room hazard tag impacting this terminal */
	UFUNCTION(BlueprintCallable, Category = "Terminal|Safety")
	void SetRoomHazardActive(const FGameplayTag& HazardTag, bool bActive);

	/** Broadcast when unbanked XP is successfully transferred into banked XP */
	UPROPERTY(BlueprintAssignable, Category = "Terminal|Events")
	FOnTerminalBankingCompletedSignature OnTerminalBankingCompleted;

	/** Broadcast when banking attempt is rejected due to active facility hazards */
	UPROPERTY(BlueprintAssignable, Category = "Terminal|Events")
	FOnTerminalBankingBlockedByHazardSignature OnTerminalBankingBlockedByHazard;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> RootSceneComponent;
};
