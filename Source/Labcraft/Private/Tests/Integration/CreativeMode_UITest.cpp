// Copyright Epic Games, Inc. All Rights Reserved.

#include "Misc/AutomationTest.h"
#include "GameMode/LabcraftGameMode.h"
#include "Controller/LabcraftPlayerController.h"
#include "Inventory/LabcraftInventoryComponent.h"
#include "UI/LabcraftPauseMenuWidget.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include <cfloat>

#if WITH_DEV_AUTOMATION_TESTS

/**
 * Validates Story 007 Criterion 2:
 * "Creative Mode" button toggles bCreativeMode on ALabcraftGameMode and broadcasts event.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCreativeModeGameModeToggleTest, "Labcraft.StarterLab.CreativeMode.GameModeToggle",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FCreativeModeGameModeToggleTest::RunTest(const FString& Parameters)
{
    // Arrange
    UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestWorld)
    {
        return true;
    }

    FActorSpawnParameters SpawnParams;
    SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    ALabcraftGameMode* GameMode = TestWorld->SpawnActor<ALabcraftGameMode>(ALabcraftGameMode::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);
    TestNotNull(TEXT("ALabcraftGameMode must spawn successfully"), GameMode);

    if (GameMode)
    {
        // Initial state must be false
        TestFalse(TEXT("Creative Mode must default to FALSE"), GameMode->bCreativeMode);
        TestFalse(TEXT("IsCreativeMode() must return FALSE initially"), GameMode->IsCreativeMode());
        TestFalse(TEXT("Static IsCreativeModeActive must return FALSE initially"), ALabcraftGameMode::IsCreativeModeActive(GameMode));

        // Track delegate broadcast
        bool bDelegateFired = false;
        bool bDelegateReceivedState = false;
        GameMode->OnCreativeModeToggled.AddLambda([&](bool bNewState)
        {
            bDelegateFired = true;
            bDelegateReceivedState = bNewState;
        });

        // Act 1: Toggle ON
        GameMode->ToggleCreativeMode();

        // Assert 1
        TestTrue(TEXT("bCreativeMode must be TRUE after toggle"), GameMode->bCreativeMode);
        TestTrue(TEXT("IsCreativeMode() must return TRUE"), GameMode->IsCreativeMode());
        TestTrue(TEXT("Static IsCreativeModeActive must return TRUE"), ALabcraftGameMode::IsCreativeModeActive(GameMode));
        TestTrue(TEXT("OnCreativeModeToggled delegate must fire"), bDelegateFired);
        TestTrue(TEXT("OnCreativeModeToggled must broadcast TRUE"), bDelegateReceivedState);

        // Act 2: Explicit SetCreativeMode(false)
        bDelegateFired = false;
        GameMode->SetCreativeMode(false);

        // Assert 2
        TestFalse(TEXT("bCreativeMode must be FALSE after explicit disable"), GameMode->bCreativeMode);
        TestTrue(TEXT("OnCreativeModeToggled delegate must fire on disable"), bDelegateFired);
        TestFalse(TEXT("OnCreativeModeToggled must broadcast FALSE"), bDelegateReceivedState);

        GameMode->Destroy();
    }

    TestWorld->DestroyWorld(false);
    return true;
}

/**
 * Validates Story 007 Criterion 3:
 * When Creative Mode is ON:
 * - Infinite chemicals/equipment (GetUnreservedChemicalMoles returns DBL_MAX, HasEquipment returns true)
 * - Capacity/encumbrance limits bypassed (IsOverCapacity returns false, CanAcceptItem returns true)
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCreativeModeInventoryUnlimitedTest, "Labcraft.StarterLab.CreativeMode.InventoryUnlimited",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FCreativeModeInventoryUnlimitedTest::RunTest(const FString& Parameters)
{
    // Arrange
    UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestWorld)
    {
        return true;
    }

    AActor* OwnerActor = TestWorld->SpawnActor<AActor>(AActor::StaticClass());
    TestNotNull(TEXT("Owner actor must be valid"), OwnerActor);

    if (OwnerActor)
    {
        ULabcraftInventoryComponent* Inventory = NewObject<ULabcraftInventoryComponent>(OwnerActor);
        TestNotNull(TEXT("Inventory component must be valid"), Inventory);

        if (Inventory)
        {
            Inventory->RegisterComponent();

            // Initial non-creative mode check
            TestFalse(TEXT("Initial inventory must not be in creative mode"), Inventory->IsCreativeMode());
            const double StandardMoles = Inventory->GetUnreservedChemicalMoles(TEXT("CHEM_ETHANOL"));
            TestEqual(TEXT("Non-creative empty inventory has 0 unreserved moles"), StandardMoles, 0.0);

            // Act: Enable Creative Mode
            Inventory->SetCreativeMode(true);

            // Assert: Creative Mode active
            TestTrue(TEXT("Inventory IsCreativeMode() must return TRUE"), Inventory->IsCreativeMode());

            // Assert: Infinite chemical moles (DBL_MAX)
            const double InfiniteMoles = Inventory->GetUnreservedChemicalMoles(TEXT("CHEM_ETHANOL"));
            TestEqual(TEXT("Creative mode must return DBL_MAX moles"), InfiniteMoles, DBL_MAX);

            const double InfiniteMass = Inventory->GetUnreservedChemicalMassKg(TEXT("CHEM_ETHANOL"));
            TestEqual(TEXT("Creative mode must return DBL_MAX mass"), InfiniteMass, DBL_MAX);

            // Assert: Unlimited equipment access (HasEquipment returns true)
            TestTrue(TEXT("Creative mode must grant access to any equipment"), Inventory->HasEquipment(TEXT("BEAKER_500ML")));
            TestTrue(TEXT("Creative mode must grant access to analytical apparatus"), Inventory->HasEquipment(TEXT("SPECTROPHOTOMETER_UVVIS")));

            // Assert: Bypass over-capacity and volume restrictions
            TestFalse(TEXT("Creative mode inventory must never be over capacity"), Inventory->IsOverCapacity());
            TestTrue(TEXT("Creative mode can accept any item"), Inventory->CanAcceptItem(FInventoryEquipmentItem()));
            TestTrue(TEXT("Creative mode can accept any volume"), Inventory->CanAcceptVolume(99999.0));

            Inventory->UnregisterComponent();
        }

        OwnerActor->Destroy();
    }

    TestWorld->DestroyWorld(false);
    return true;
}

/**
 * Validates Story 007 Criteria 1, 5, 6:
 * Pause Menu Widget (ULabcraftPauseMenuWidget) lifecycle:
 * - OpenMenu() pauses game and shows cursor
 * - Creative Mode button toggles GameMode state and updates button text
 * - CloseMenu() / Resume unpauses game and hides cursor
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCreativeModePauseMenuLifecycleTest, "Labcraft.StarterLab.CreativeMode.PauseMenuLifecycle",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FCreativeModePauseMenuLifecycleTest::RunTest(const FString& Parameters)
{
    // Arrange
    UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestWorld)
    {
        return true;
    }

    FActorSpawnParameters SpawnParams;
    SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    ALabcraftGameMode* GameMode = TestWorld->SpawnActor<ALabcraftGameMode>(ALabcraftGameMode::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);
    ALabcraftPlayerController* PC = TestWorld->SpawnActor<ALabcraftPlayerController>(ALabcraftPlayerController::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);

    TestNotNull(TEXT("GameMode must spawn"), GameMode);
    TestNotNull(TEXT("PlayerController must spawn"), PC);

    if (GameMode && PC)
    {
        ULabcraftPauseMenuWidget* PauseMenu = NewObject<ULabcraftPauseMenuWidget>(TestWorld, ULabcraftPauseMenuWidget::StaticClass());
        TestNotNull(TEXT("Pause menu widget must be instantiable"), PauseMenu);

        if (PauseMenu)
        {
            // Initial state
            TestFalse(TEXT("Initially game must not be paused"), UGameplayStatics::IsGamePaused(TestWorld));
            TestFalse(TEXT("Creative mode button initially says OFF"), PauseMenu->GetCreativeModeButtonText().ToString().Contains(TEXT("ON")));

            // Act 1: Open Menu
            PauseMenu->OpenMenu();

            // Assert 1: Game paused & cursor shown
            TestTrue(TEXT("Game must be paused after OpenMenu()"), UGameplayStatics::IsGamePaused(TestWorld));
            TestTrue(TEXT("Mouse cursor must be visible while paused"), PC->bShowMouseCursor);

            // Act 2: Toggle Creative Mode via Menu
            const bool bToggleSuccess = PauseMenu->ToggleCreativeMode();
            TestTrue(TEXT("ToggleCreativeMode() on PauseMenu must return true"), bToggleSuccess);

            // Assert 2: GameMode switched to Creative Mode, Button text updated
            TestTrue(TEXT("GameMode bCreativeMode must now be TRUE"), GameMode->bCreativeMode);
            TestTrue(TEXT("Creative mode button text must now indicate ON"), PauseMenu->GetCreativeModeButtonText().ToString().Contains(TEXT("ON")));

            // Act 3: Resume Game (CloseMenu)
            PauseMenu->OnResumeClicked();

            // Assert 3: Game unpaused & cursor hidden
            TestFalse(TEXT("Game must be unpaused after Resume clicked"), UGameplayStatics::IsGamePaused(TestWorld));
            TestFalse(TEXT("Mouse cursor must be hidden after Resume"), PC->bShowMouseCursor);
        }

        PC->Destroy();
        GameMode->Destroy();
    }

    TestWorld->DestroyWorld(false);
    return true;
}

/**
 * Validates Story 007 Controller pause toggle:
 * ALabcraftPlayerController::TogglePauseMenu() toggles menu and pause state.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCreativeModeControllerToggleTest, "Labcraft.StarterLab.CreativeMode.ControllerPauseAction",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FCreativeModeControllerToggleTest::RunTest(const FString& Parameters)
{
    // Arrange
    UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
    if (!TestWorld)
    {
        return true;
    }

    FActorSpawnParameters SpawnParams;
    SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    ALabcraftGameMode* GameMode = TestWorld->SpawnActor<ALabcraftGameMode>(ALabcraftGameMode::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);
    ALabcraftPlayerController* PC = TestWorld->SpawnActor<ALabcraftPlayerController>(ALabcraftPlayerController::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);

    if (GameMode && PC)
    {
        TestFalse(TEXT("Pause menu must initially be closed"), PC->IsPauseMenuOpen());

        // Act 1: First Toggle -> Opens pause menu
        PC->TogglePauseMenu();
        TestTrue(TEXT("Pause menu must be open after first toggle"), PC->IsPauseMenuOpen());
        TestTrue(TEXT("Game must be paused when menu opens"), UGameplayStatics::IsGamePaused(TestWorld));

        // Act 2: Second Toggle -> Closes pause menu
        PC->TogglePauseMenu();
        TestFalse(TEXT("Pause menu must be closed after second toggle"), PC->IsPauseMenuOpen());
        TestFalse(TEXT("Game must be unpaused when menu closes"), UGameplayStatics::IsGamePaused(TestWorld));

        PC->Destroy();
        GameMode->Destroy();
    }

    TestWorld->DestroyWorld(false);
    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
