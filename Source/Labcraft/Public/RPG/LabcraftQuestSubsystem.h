// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "LabcraftQuestSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnAnalyticalQuestObjectiveCompleted, const FString&, ObjectiveId, const FString&, CompoundName, float, PurityScore);

/**
 * Analytical quest objective descriptor.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FAnalyticalQuestObjective
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest")
	FString ObjectiveId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest")
	FString Title;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest")
	FString TargetCompound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest")
	float MinimumPurity;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest")
	bool bIsCompleted;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest")
	float RecordedPurity;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest")
	FString SerializedResult;

	FAnalyticalQuestObjective()
		: ObjectiveId(TEXT(""))
		, Title(TEXT(""))
		, TargetCompound(TEXT(""))
		, MinimumPurity(95.0f)
		, bIsCompleted(false)
		, RecordedPurity(0.0f)
		, SerializedResult(TEXT(""))
	{
	}

	FAnalyticalQuestObjective(const FString& InId, const FString& InTitle, const FString& InTarget, float InMinPurity = 95.0f)
		: ObjectiveId(InId)
		, Title(InTitle)
		, TargetCompound(InTarget)
		, MinimumPurity(InMinPurity)
		, bIsCompleted(false)
		, RecordedPurity(0.0f)
		, SerializedResult(TEXT(""))
	{
	}
};

/**
 * Subsystem managing laboratory research quests and synthesis journal records.
 * Receives analytical verification proof (NMR/MS/HPLC purity and spectra) to advance research milestones.
 */
UCLASS()
class LABCRAFT_API ULabcraftQuestSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	ULabcraftQuestSubsystem();

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Registers a synthesis or structural elucidation quest objective. */
	UFUNCTION(BlueprintCallable, Category = "Labcraft|Quest")
	void RegisterObjective(const FString& ObjectiveId, const FString& Title, const FString& TargetCompound, float MinimumPurity = 95.0f);

	/** Records an analytical verification entry and tests against active quest objectives. */
	UFUNCTION(BlueprintCallable, Category = "Labcraft|Quest")
	bool RecordAnalyticalVerification(const FString& ObjectiveId, const FString& CompoundName, float PurityScore, const FString& SerializedSpectralData);

	/** Returns true if the objective is completed. */
	UFUNCTION(BlueprintPure, Category = "Labcraft|Quest")
	bool IsObjectiveCompleted(const FString& ObjectiveId) const;

	/** Retrieves the objective details. */
	UFUNCTION(BlueprintPure, Category = "Labcraft|Quest")
	bool GetObjective(const FString& ObjectiveId, FAnalyticalQuestObjective& OutObjective) const;

	/** Gets all registered objectives. */
	UFUNCTION(BlueprintPure, Category = "Labcraft|Quest")
	const TMap<FString, FAnalyticalQuestObjective>& GetAllObjectives() const { return RegisteredObjectives; }

	/** Delegate broadcast on objective completion. */
	UPROPERTY(BlueprintAssignable, Category = "Labcraft|Quest")
	FOnAnalyticalQuestObjectiveCompleted OnObjectiveCompleted;

protected:
	UPROPERTY()
	TMap<FString, FAnalyticalQuestObjective> RegisteredObjectives;
};
