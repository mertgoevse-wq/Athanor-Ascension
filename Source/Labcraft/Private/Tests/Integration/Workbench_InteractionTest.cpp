// Copyright Epic Games, Inc. All Rights Reserved.

#include "Misc/AutomationTest.h"
#include "Environment/LabcraftWorkbenchActor.h"
#include "Components/StaticMeshComponent.h"
#include "Components/BoxComponent.h"
#include "Glassware/GlasswareItemActor.h"
#include "UObject/ObjectProperty.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * FWorkbenchHierarchyAndComponentsTest
 * Validates that ALabcraftWorkbenchActor properly sets up its table mesh and interaction volume.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWorkbenchHierarchyAndComponentsTest, "Labcraft.Workbench.HierarchyAndComponents",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWorkbenchHierarchyAndComponentsTest::RunTest(const FString& Parameters)
{
    // Arrange & Act
    ALabcraftWorkbenchActor* Workbench = NewObject<ALabcraftWorkbenchActor>();
    TestNotNull(TEXT("Workbench actor instance created"), Workbench);

    // Assert Table Mesh
    TestNotNull(TEXT("TableMesh component exists"), Workbench->TableMesh);
    TestTrue(TEXT("TableMesh is UStaticMeshComponent"), Workbench->TableMesh->IsA(UStaticMeshComponent::StaticClass()));
    TestTrue(TEXT("TableMesh is root component"), Workbench->GetRootComponent() == Workbench->TableMesh);

    // Assert Interaction Volume
    TestNotNull(TEXT("InteractionVolume component exists"), Workbench->InteractionVolume);
    TestTrue(TEXT("InteractionVolume is UBoxComponent"), Workbench->InteractionVolume->IsA(UBoxComponent::StaticClass()));
    TestTrue(TEXT("InteractionVolume generates overlap events"), Workbench->InteractionVolume->GetGenerateOverlapEvents());

    return true;
}

/**
 * FWorkbenchPropertyExposureTest
 * Validates that workbench properties, prompts, and delegates are exposed to Blueprints.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWorkbenchPropertyExposureTest, "Labcraft.Workbench.PropertyExposure",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWorkbenchPropertyExposureTest::RunTest(const FString& Parameters)
{
    ALabcraftWorkbenchActor* Workbench = NewObject<ALabcraftWorkbenchActor>();
    TestNotNull(TEXT("Workbench actor instance created"), Workbench);

    // Verify interaction prompt text
    TestFalse(TEXT("InteractionPromptText is not empty"), Workbench->InteractionPromptText.IsEmpty());

    // Verify default glassware class
    TestNotNull(TEXT("DefaultGlasswareClass is set"), Workbench->DefaultGlasswareClass.Get());
    TestTrue(TEXT("DefaultGlasswareClass is child of AGlasswareItemActor"),
        Workbench->DefaultGlasswareClass->IsChildOf(AGlasswareItemActor::StaticClass()));

    // Verify placement height offset
    TestTrue(TEXT("GlasswarePlacementHeightOffset is positive"), Workbench->GlasswarePlacementHeightOffset > 0.0f);

    // Verify initial interaction state
    TestFalse(TEXT("Player is not in interaction zone initially"), Workbench->IsPlayerInInteractionZone());
    TestNull(TEXT("No interacting pawn initially"), Workbench->GetInteractingPlayerPawn());

    return true;
}

/**
 * FWorkbenchPlacementSurfaceCalculationTest
 * Validates that the surface placement calculation returns a location on top of the workbench.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWorkbenchPlacementSurfaceCalculationTest, "Labcraft.Workbench.PlacementSurfaceCalculation",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWorkbenchPlacementSurfaceCalculationTest::RunTest(const FString& Parameters)
{
    ALabcraftWorkbenchActor* Workbench = NewObject<ALabcraftWorkbenchActor>();
    TestNotNull(TEXT("Workbench actor instance created"), Workbench);

    const FVector SurfaceLocation = Workbench->CalculateSurfaceCenterLocation();
    const FVector ActorLocation = Workbench->GetActorLocation();

    // The surface location Z must be at or above the actor location plus the placement offset
    TestTrue(TEXT("Surface location Z is at or above actor Z + offset"),
        SurfaceLocation.Z >= ActorLocation.Z + Workbench->GlasswarePlacementHeightOffset);

    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
