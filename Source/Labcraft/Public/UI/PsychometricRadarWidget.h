// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Character/PsychometricRadarComponent.h"
#include "PsychometricRadarWidget.generated.h"

/**
 * UMG Widget displaying the 8-Axis Circular Psychometric Radar (Spider Graph).
 * Generates vector lines, reference circles, and filled trait polygons.
 */
UCLASS()
class LABCRAFT_API UPsychometricRadarWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    UPsychometricRadarWidget(const FObjectInitializer& ObjectInitializer);

    /** Binds widget to target psychometric radar component */
    UFUNCTION(BlueprintCallable, Category = "Labcraft|UI|Radar")
    void BindToRadarComponent(UPsychometricRadarComponent* InRadarComponent);

    /** Computes current player polygon vertices in local widget pixels */
    UFUNCTION(BlueprintPure, Category = "Labcraft|UI|Radar")
    TArray<FVector2D> GetPlayerPolygonVertices() const;

    /** Computes reference polygon vertices at a given ratio [0.0, 1.0] (e.g. 0.25, 0.50, 0.75, 1.0) */
    UFUNCTION(BlueprintPure, Category = "Labcraft|UI|Radar")
    TArray<FVector2D> GetReferencePolygonVertices(float RadiusFraction) const;

    /** Returns localized title and current score for an axis index [0, 7] */
    UFUNCTION(BlueprintPure, Category = "Labcraft|UI|Radar")
    void GetAxisInfo(int32 AxisIndex, FText& OutAxisName, float& OutScore) const;

    /** Returns current dominant behavioral archetype title */
    UFUNCTION(BlueprintPure, Category = "Labcraft|UI|Radar")
    FText GetDominantArchetypeTitle() const;

    /** Returns trait spikes (>= 75.0) and deficits (<= 30.0) */
    UFUNCTION(BlueprintPure, Category = "Labcraft|UI|Radar")
    void GetSpikesAndDeficits(TArray<FString>& OutSpikes, TArray<FString>& OutDeficits) const;

protected:
    UPROPERTY(BlueprintReadOnly, Category = "Radar|Component")
    TWeakObjectPtr<UPsychometricRadarComponent> BoundRadarComponent;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Radar|Visual")
    float MaxRadiusPixels = 150.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Radar|Visual")
    FLinearColor PolygonFillColor = FLinearColor(0.1f, 0.6f, 0.95f, 0.35f);

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Radar|Visual")
    FLinearColor PolygonOutlineColor = FLinearColor(0.2f, 0.8f, 1.0f, 1.0f);

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Radar|Visual")
    FLinearColor ReferenceGridColor = FLinearColor(0.3f, 0.35f, 0.45f, 0.5f);
};
