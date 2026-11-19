// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Spagyric/SpagyricSummoningTypes.h"
#include "Spagyric/SpagyricSummoningSubsystem.h"
#include "UI/SpagyricCommandWheelWidget.h"

#if WITH_DEV_AUTOMATION_TESTS

// Test 1: AC-1 Army Capacity Gating (Max 6, Floor scaling + Grandmaster Perk)
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpagyricArmyCapacityScalingTest,
    "Labcraft.Spagyric.ArmyCapacityScalingAndGating",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSpagyricArmyCapacityScalingTest::RunTest(const FString& Parameters)
{
    USpagyricSummoningSubsystem* Subsystem = NewObject<USpagyricSummoningSubsystem>();
    Subsystem->Initialize(FSubsystemCollectionBase());

    // Level 1: 1 + (1/20) = 1 construct
    TestEqual(TEXT("Level 1 capacity is 1"), Subsystem->CalculateMaxArmyCapacity(1, false), 1);

    // Level 19: 1 + (19/20) = 1 construct
    TestEqual(TEXT("Level 19 capacity is 1"), Subsystem->CalculateMaxArmyCapacity(19, false), 1);

    // Level 20: 1 + (20/20) = 2 constructs
    TestEqual(TEXT("Level 20 capacity is 2"), Subsystem->CalculateMaxArmyCapacity(20, false), 2);

    // Level 60: 1 + (60/20) = 4 constructs
    TestEqual(TEXT("Level 60 capacity is 4"), Subsystem->CalculateMaxArmyCapacity(60, false), 4);

    // Level 99: 1 + (99/20) = 5 constructs without perk
    TestEqual(TEXT("Level 99 capacity is 5"), Subsystem->CalculateMaxArmyCapacity(99, false), 5);

    // Level 99 with Grandmaster Perk (+1) -> 6 constructs
    TestEqual(TEXT("Level 99 + Grandmaster capacity is 6"), Subsystem->CalculateMaxArmyCapacity(99, true), 6);

    // Hard clamp test: even with hypothetical Level 200, capacity is clamped to 6
    TestEqual(TEXT("Capacity clamped at max 6"), Subsystem->CalculateMaxArmyCapacity(200, true), 6);

    return true;
}

// Test 2: AC-2 Command Wheel Radial Angle Resolution & Deadzone
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpagyricCommandWheelResolutionTest,
    "Labcraft.Spagyric.CommandWheelAngleResolution",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FSpagyricCommandWheelResolutionTest::RunTest(const FString& Parameters)
{
    USpagyricCommandWheelWidget* Wheel = NewObject<USpagyricCommandWheelWidget>();

    const FVector2D Center(200.0f, 200.0f);

    // 1. Deadzone check: mouse close to center (e.g. 10 px away) should not activate
    Wheel->CalculateSelectedOrderFromCursor(Center + FVector2D(10.0f, 0.0f), Center);
    TestFalse(TEXT("Deadzone rejects near-center cursor"), Wheel->IsCursorInActiveZone());

    // 2. Straight Up (0, -100): Should resolve to Sector 0 -> FollowAndGuard
    EConstructCommandOrder OrderTop = Wheel->CalculateSelectedOrderFromCursor(Center + FVector2D(0.0f, -100.0f), Center);
    TestTrue(TEXT("Active outside deadzone"), Wheel->IsCursorInActiveZone());
    TestEqual(TEXT("Top sector is FollowAndGuard"), OrderTop, EConstructCommandOrder::FollowAndGuard);

    // 3. Right & Down (Angle around +72 deg): Sector 1 -> OffensivePerimeter
    // Vector at ~36 deg from top towards right: X = +100*sin(72 deg), Y = -100*cos(72 deg)
    const float AngleSec1 = - (PI / 2.0f) + (2.0f * PI / 5.0f);
    const FVector2D PosSec1 = Center + FVector2D(100.0f * FMath::Cos(AngleSec1), 100.0f * FMath::Sin(AngleSec1));
    EConstructCommandOrder OrderSec1 = Wheel->CalculateSelectedOrderFromCursor(PosSec1, Center);
    TestEqual(TEXT("Sector 1 is OffensivePerimeter"), OrderSec1, EConstructCommandOrder::OffensivePerimeter);

    // 4. Localized display labels
    FText TopLabel = USpagyricCommandWheelWidget::GetOrderDisplayText(EConstructCommandOrder::FollowAndGuard);
    TestTrue(TEXT("Follow label populated"), TopLabel.ToString().Contains(TEXT("Follow")));

    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
