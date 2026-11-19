// Copyright (c) 2026 Mert Cobanoglu. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Laboratories/LaboratoryTypes.h"
#include "LaboratoryCatalogSubsystem.generated.h"

/**
 * Game instance subsystem managing the complete catalog of 84+ specialized, fully equipped laboratories.
 * Provides querying by discipline, tier, and containment, as well as facility configuration for level streaming.
 */
UCLASS()
class LABCRAFT_API ULaboratoryCatalogSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	ULaboratoryCatalogSubsystem();

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Total count of registered laboratories in the catalog */
	UFUNCTION(BlueprintPure, Category = "Laboratory|Catalog")
	int32 GetTotalLaboratoryCount() const;

	/** Retrieve a laboratory definition by unique ID (e.g. "LAB-CLAND-001") */
	UFUNCTION(BlueprintPure, Category = "Laboratory|Catalog")
	bool GetLaboratoryDefinition(FName LabId, FLaboratoryDefinition& OutDefinition) const;

	/** Direct const pointer lookup for high-performance C++ usage (returns nullptr if not found) */
	const FLaboratoryDefinition* FindLaboratoryPtr(FName LabId) const;

	/** Retrieve all 84+ registered laboratories */
	UFUNCTION(BlueprintPure, Category = "Laboratory|Catalog")
	TArray<FLaboratoryDefinition> GetAllLaboratories() const;

	/** Filter laboratories by scientific or alchemical discipline */
	UFUNCTION(BlueprintPure, Category = "Laboratory|Catalog")
	TArray<FLaboratoryDefinition> GetLaboratoriesByDiscipline(ELaboratoryDiscipline Discipline) const;

	/** Filter laboratories by technology and resource tier (Tier 1 through 4) */
	UFUNCTION(BlueprintPure, Category = "Laboratory|Catalog")
	TArray<FLaboratoryDefinition> GetLaboratoriesByTier(ELaboratoryTier Tier) const;

	/** Filter laboratories by biosafety or cleanroom containment rating */
	UFUNCTION(BlueprintPure, Category = "Laboratory|Catalog")
	TArray<FLaboratoryDefinition> GetLaboratoriesByContainment(EContainmentRating Containment) const;

	/** Check if a laboratory has a required utility line available */
	UFUNCTION(BlueprintPure, Category = "Laboratory|Catalog")
	bool HasUtilitySupport(FName LabId, bool bNeedVacuum, bool bNeedArgon, bool bNeedCryo, bool bNeedScrubber) const;

protected:
	/** Internal storage mapping unique LabId to full specification */
	UPROPERTY()
	TMap<FName, FLaboratoryDefinition> LaboratoryRegistry;

	/** Internal method populating all 84 historical, industrial, and frontier facilities */
	void PopulateAll84Laboratories();

private:
	void RegisterClandestineLabs();
	void RegisterAnalyticalLabs();
	void RegisterEnvironmentalLabs();
	void RegisterMaterialsLabs();
	void RegisterForensicLabs();
	void RegisterRadiochemistryLabs();
	void RegisterPhysicsLabs();
	void RegisterPharmacologyLabs();
	void RegisterGeneticsLabs();
	void RegisterChemicalBiologyLabs();
	void RegisterPetrochemicalLabs();
	void RegisterExplosivesLabs();
	void RegisterAstrochemistryLabs();
	void RegisterAlchemyLabs();

	void AddLabDefinition(const FLaboratoryDefinition& Def);
};
