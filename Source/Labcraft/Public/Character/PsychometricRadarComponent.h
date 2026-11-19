#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Character/OpenWorldProgressionTypes.h"
#include "PsychometricRadarComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRadarProfileShiftedSignature, const FPsychometricRadarData&, NewRadar);

/**
 * UPsychometricRadarComponent
 * Tracks the player's 8-axis behavioral, cognitive, and alchemical traits.
 * Generates polygon coordinates for circular radar UI rendering and dictates NPC attitudes.
 */
UCLASS(ClassGroup=(Labcraft), meta=(BlueprintSpawnableComponent))
class LABCRAFT_API UPsychometricRadarComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UPsychometricRadarComponent();

    virtual void BeginPlay() override;

    /** Returns the current 8-axis data */
    UFUNCTION(BlueprintCallable, Category = "Labcraft|Psychometrics")
    const FPsychometricRadarData& GetRadarData() const { return CurrentRadar; }

    /** Modifies a specific trait by delta, clamped to [0.0, 100.0] */
    UFUNCTION(BlueprintCallable, Category = "Labcraft|Psychometrics")
    void AdjustTrait(FName TraitName, float Delta);

    /** Calculates 8 2D polygon vertices for circular radar rendering at specified radius in pixels */
    UFUNCTION(BlueprintCallable, Category = "Labcraft|Psychometrics")
    TArray<FVector2D> CalculateRadarPolygonVertices(float MaxRadiusPixels = 150.0f) const;

    /** Resolves the dominant personality archetype based on highest radar spikes */
    UFUNCTION(BlueprintCallable, Category = "Labcraft|Psychometrics")
    FString ResolveDominantArchetype() const;

    /** Identifies traits with values above 75.0 */
    UFUNCTION(BlueprintCallable, Category = "Labcraft|Psychometrics")
    TArray<FName> GetRadarSpikes() const;

    /** Identifies traits with values below 30.0 */
    UFUNCTION(BlueprintCallable, Category = "Labcraft|Psychometrics")
    TArray<FName> GetRadarDeficits() const;

    /** Event fired whenever any radar trait shifts */
    UPROPERTY(BlueprintAssignable, Category = "Labcraft|Psychometrics")
    FOnRadarProfileShiftedSignature OnRadarProfileShifted;

protected:
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Labcraft|Psychometrics")
    FPsychometricRadarData CurrentRadar;
};
