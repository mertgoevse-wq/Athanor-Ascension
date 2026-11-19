// Copyright Epic Games, Inc. All Rights Reserved.

#include "Misc/AutomationTest.h"
#include "Glassware/GlasswareItemActor.h"
#include "Environment/LabcraftWorkbenchActor.h"
#include "Rendering/GlassMaterialParameters.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Misc/ConfigCacheIni.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * Validates ADR-0004 TranslucencySortPriority requirements:
 * Liquid mesh priority must be 10, Glassware outer vessel priority must be 5.
 * This guarantees liquid is sorted before the outer vessel, eliminating sorting artifacts.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStarterLabVisualPolishTranslucencyPriorityTest, "Labcraft.StarterLab.VisualPolish.TranslucencySortPriority",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FStarterLabVisualPolishTranslucencyPriorityTest::RunTest(const FString& Parameters)
{
    // Arrange
    UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestWorld)
    {
        return true;
    }

    FActorSpawnParameters SpawnParams;
    SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    // Act
    AGlasswareItemActor* Glassware = TestWorld->SpawnActor<AGlasswareItemActor>(AGlasswareItemActor::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);

    // Assert
    TestNotNull(TEXT("Spawned glassware actor must be valid"), Glassware);
    if (Glassware)
    {
        TestNotNull(TEXT("GlasswareMesh component must exist"), Glassware->GlasswareMesh);
        TestNotNull(TEXT("LiquidMesh component must exist"), Glassware->LiquidMesh);

        if (Glassware->GlasswareMesh && Glassware->LiquidMesh)
        {
            const int32 GlassPriority = Glassware->GlasswareMesh->TranslucencySortPriority;
            const int32 LiquidPriority = Glassware->LiquidMesh->TranslucencySortPriority;

            TestEqual(TEXT("GlasswareMesh TranslucencySortPriority must equal 5 (ADR-0004)"), GlassPriority, 5);
            TestEqual(TEXT("LiquidMesh TranslucencySortPriority must equal 10 (ADR-0004)"), LiquidPriority, 10);
            TestTrue(TEXT("LiquidMesh sort priority must exceed GlasswareMesh sort priority"), LiquidPriority > GlassPriority);
        }

        Glassware->Destroy();
    }

    TestWorld->DestroyWorld(false);
    return true;
}

/**
 * Validates ALabcraftWorkbenchActor PBR surface material parameters (Criterion 1):
 * Realistic chemical-resistant lab bench texture (stainless / phenolic epoxy resin).
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStarterLabVisualPolishWorkbenchPBRTest, "Labcraft.StarterLab.VisualPolish.WorkbenchPBRParameters",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FStarterLabVisualPolishWorkbenchPBRTest::RunTest(const FString& Parameters)
{
    // Arrange
    UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestWorld)
    {
        return true;
    }

    FActorSpawnParameters SpawnParams;
    SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    // Act
    ALabcraftWorkbenchActor* Workbench = TestWorld->SpawnActor<ALabcraftWorkbenchActor>(ALabcraftWorkbenchActor::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);

    // Assert
    TestNotNull(TEXT("Workbench actor must be valid"), Workbench);
    if (Workbench)
    {
        TestTrue(TEXT("SurfaceMetallic must be >= 0.80 for chemical-resistant stainless bench"), Workbench->SurfaceMetallic >= 0.80f);
        TestTrue(TEXT("SurfaceRoughness must be between 0.20 and 0.30 for satin finish"), Workbench->SurfaceRoughness >= 0.20f && Workbench->SurfaceRoughness <= 0.30f);
        TestTrue(TEXT("SurfaceAlbedo must be non-zero dark charcoal color"), Workbench->SurfaceAlbedo.R > 0.0f && Workbench->SurfaceAlbedo.R < 0.5f);

        Workbench->Destroy();
    }

    TestWorld->DestroyWorld(false);
    return true;
}

/**
 * Validates optical constants on AGlasswareItemActor:
 * Cauchy dispersion parameters, Fresnel normal reflectance, and capillary meniscus.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStarterLabVisualPolishGlassOpticsTest, "Labcraft.StarterLab.VisualPolish.GlassOpticsParameters",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FStarterLabVisualPolishGlassOpticsTest::RunTest(const FString& Parameters)
{
    // Arrange
    const FGlassMaterialParameters Optics;

    // Act & Assert
    // Cauchy dispersion: blue bends more than red
    const FVector RGB_Indices = Optics.CalculateRGBRefractiveIndices();
    TestTrue(TEXT("RGB Refractive indices: Blue > Green > Red for chromatic dispersion"),
        RGB_Indices.Z > RGB_Indices.Y && RGB_Indices.Y > RGB_Indices.X);

    // Fresnel reflectance at normal incidence
    const float R0 = Optics.CalculateFresnelR0();
    TestTrue(TEXT("Fresnel R0 must be ~3.66% (0.036 - 0.037) for borosilicate 3.3"), R0 >= 0.036f && R0 <= 0.037f);

    // Capillary length and contact angle
    TestEqual(TEXT("Capillary length must be 2.7 mm for water"), Optics.CapillaryLengthMm, 2.7f);
    TestEqual(TEXT("Contact angle must be 20.0 deg for aqueous solution on borosilicate"), Optics.ContactAngleDeg, 20.0f);

    return true;
}

/**
 * Validates Lumen Global Illumination and Nanite configuration in DefaultEngine.ini (ADR-0004).
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStarterLabVisualPolishLumenConfigTest, "Labcraft.StarterLab.VisualPolish.LumenConfig",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FStarterLabVisualPolishLumenConfigTest::RunTest(const FString& Parameters)
{
    // Arrange & Act
    int32 DynamicGI = 0;
    int32 ReflectionMethod = 0;
    int32 NaniteTranslucent = 1;

    GConfig->GetInt(TEXT("/Script/Engine.RendererSettings"), TEXT("r.DynamicGlobalIlluminationMethod"), DynamicGI, GEngineIni);
    GConfig->GetInt(TEXT("/Script/Engine.RendererSettings"), TEXT("r.ReflectionMethod"), ReflectionMethod, GEngineIni);
    GConfig->GetInt(TEXT("/Script/Engine.RendererSettings"), TEXT("r.Nanite.TranslucentMaterials"), NaniteTranslucent, GEngineIni);

    // Assert
    TestEqual(TEXT("DynamicGlobalIlluminationMethod must be 1 (Lumen)"), DynamicGI, 1);
    TestEqual(TEXT("ReflectionMethod must be 1 (Lumen)"), ReflectionMethod, 1);
    TestEqual(TEXT("Nanite TranslucentMaterials must be 0 (Disabled per ADR-0004)"), NaniteTranslucent, 0);

    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
