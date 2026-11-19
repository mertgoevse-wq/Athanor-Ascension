// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#include "UI/SpagyricCommandWheelWidget.h"
#include "Spagyric/SpagyricSummoningSubsystem.h"
#include "Kismet/GameplayStatics.h"

#define LOCTEXT_NAMESPACE "LabcraftSpagyricUI"

USpagyricCommandWheelWidget::USpagyricCommandWheelWidget(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
    , HighlightedOrder(EConstructCommandOrder::FollowAndGuard)
    , HighlightedSegmentIndex(0)
    , CenterDeadzoneRadius(35.0f)
    , MaxOuterRadius(180.0f)
    , bIsCursorActive(false)
{
}

EConstructCommandOrder USpagyricCommandWheelWidget::CalculateSelectedOrderFromCursor(
    const FVector2D& LocalMousePosition,
    const FVector2D& WidgetCenter)
{
    const FVector2D Delta = LocalMousePosition - WidgetCenter;
    const float Dist = Delta.Size();

    if (Dist < CenterDeadzoneRadius)
    {
        bIsCursorActive = false;
        return HighlightedOrder;
    }

    bIsCursorActive = true;

    // Angle in radians: [-PI, PI], where 0 is right (+X), PI/2 is down (+Y)
    float Angle = FMath::Atan2(Delta.Y, Delta.X);

    // Normalize angle with top (-PI/2) as index 0 center:
    // Shift by +PI/2 so top is 0, then add 2*PI if negative
    float NormalizedAngle = Angle + (PI / 2.0f);
    if (NormalizedAngle < 0.0f)
    {
        NormalizedAngle += 2.0f * PI;
    }

    // 5 segments: segment arc = 2*PI / 5 = 1.2566 rad (72 degrees)
    // Offset by half segment so segment 0 is centered around top
    const float SegmentArc = 2.0f * PI / 5.0f;
    float OffsetAngle = NormalizedAngle + (SegmentArc / 2.0f);
    if (OffsetAngle >= 2.0f * PI)
    {
        OffsetAngle -= 2.0f * PI;
    }

    HighlightedSegmentIndex = FMath::Clamp(FMath::FloorToInt(OffsetAngle / SegmentArc), 0, 4);

    switch (HighlightedSegmentIndex)
    {
    case 0:
        HighlightedOrder = EConstructCommandOrder::FollowAndGuard;
        break;
    case 1:
        HighlightedOrder = EConstructCommandOrder::OffensivePerimeter;
        break;
    case 2:
        HighlightedOrder = EConstructCommandOrder::AssistChemicalReaction;
        break;
    case 3:
        HighlightedOrder = EConstructCommandOrder::TransportApparatus;
        break;
    case 4:
    default:
        HighlightedOrder = EConstructCommandOrder::DissolveAndCondense;
        break;
    }

    return HighlightedOrder;
}

void USpagyricCommandWheelWidget::ConfirmSelection()
{
    OnCommandOrderSelected.Broadcast(HighlightedOrder);

    // Dispatch to USpagyricSummoningSubsystem if game instance is present
    UGameInstance* GI = GetGameInstance();
    if (GI)
    {
        USpagyricSummoningSubsystem* Subsystem = GI->GetSubsystem<USpagyricSummoningSubsystem>();
        if (Subsystem)
        {
            Subsystem->BroadcastCommandToAll(HighlightedOrder);
        }
    }
}

FText USpagyricCommandWheelWidget::GetOrderDisplayText(EConstructCommandOrder Order)
{
    switch (Order)
    {
    case EConstructCommandOrder::FollowAndGuard:
        return LOCTEXT("OrderFollowAndGuard", "Follow & Guard");
    case EConstructCommandOrder::OffensivePerimeter:
        return LOCTEXT("OrderOffensivePerimeter", "Offensive Perimeter");
    case EConstructCommandOrder::AssistChemicalReaction:
        return LOCTEXT("OrderAssistReaction", "Assist Chemical Reaction");
    case EConstructCommandOrder::TransportApparatus:
        return LOCTEXT("OrderTransportApparatus", "Transport Apparatus");
    case EConstructCommandOrder::DissolveAndCondense:
        return LOCTEXT("OrderDissolve", "Dissolve & Condense");
    default:
        return LOCTEXT("OrderUnknown", "Order Unknown");
    }
}

void USpagyricCommandWheelWidget::GetSegmentAngleRange(int32 SegmentIndex, float& OutStartAngleRad, float& OutEndAngleRad)
{
    const float SegmentArc = 2.0f * PI / 5.0f;
    const float BaseAngle = - (PI / 2.0f) - (SegmentArc / 2.0f);
    OutStartAngleRad = BaseAngle + (static_cast<float>(SegmentIndex) * SegmentArc);
    OutEndAngleRad = OutStartAngleRad + SegmentArc;
}

#undef LOCTEXT_NAMESPACE
