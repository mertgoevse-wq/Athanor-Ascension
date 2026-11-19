// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Spagyric/SpagyricSummoningTypes.h"
#include "SpagyricCommandWheelWidget.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCommandOrderSelectedSignature, EConstructCommandOrder, SelectedOrder);

/**
 * UMG Radial Command Wheel Widget for dispatching tactical orders
 * to summoned Anima constructs in real time.
 */
UCLASS()
class LABCRAFT_API USpagyricCommandWheelWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    USpagyricCommandWheelWidget(const FObjectInitializer& ObjectInitializer);

    /** Resolves active command order segment from mouse screen position relative to widget center */
    UFUNCTION(BlueprintCallable, Category = "Labcraft|Spagyric|UI")
    EConstructCommandOrder CalculateSelectedOrderFromCursor(const FVector2D& LocalMousePosition, const FVector2D& WidgetCenter);

    /** Confirms selection and dispatches to summoning subsystem */
    UFUNCTION(BlueprintCallable, Category = "Labcraft|Spagyric|UI")
    void ConfirmSelection();

    /** Returns currently highlighted order */
    UFUNCTION(BlueprintPure, Category = "Labcraft|Spagyric|UI")
    EConstructCommandOrder GetHighlightedOrder() const { return HighlightedOrder; }

    /** Returns whether the cursor is currently outside the center deadzone */
    UFUNCTION(BlueprintPure, Category = "Labcraft|Spagyric|UI")
    bool IsCursorInActiveZone() const { return bIsCursorActive; }

    /** Returns label string for a command order */
    UFUNCTION(BlueprintPure, Category = "Labcraft|Spagyric|UI")
    static FText GetOrderDisplayText(EConstructCommandOrder Order);

    /** Returns segment start and end angles in radians for rendering */
    UFUNCTION(BlueprintPure, Category = "Labcraft|Spagyric|UI")
    static void GetSegmentAngleRange(int32 SegmentIndex, float& OutStartAngleRad, float& OutEndAngleRad);

    UPROPERTY(BlueprintAssignable, Category = "Labcraft|Spagyric|UI")
    FOnCommandOrderSelectedSignature OnCommandOrderSelected;

protected:
    UPROPERTY(BlueprintReadOnly, Category = "Spagyric|UI")
    EConstructCommandOrder HighlightedOrder = EConstructCommandOrder::FollowAndGuard;

    UPROPERTY(BlueprintReadOnly, Category = "Spagyric|UI")
    int32 HighlightedSegmentIndex = 0;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Spagyric|UI")
    float CenterDeadzoneRadius = 35.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Spagyric|UI")
    float MaxOuterRadius = 180.0f;

    UPROPERTY(BlueprintReadOnly, Category = "Spagyric|UI")
    bool bIsCursorActive = false;
};
