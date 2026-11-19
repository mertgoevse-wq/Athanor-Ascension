// Copyright Epic Games, Inc. All Rights Reserved.

#include "Misc/AutomationTest.h"
#include "GameMode/LabcraftGameMode.h"
#include "Character/LabcraftCharacter.h"
#include "Controller/LabcraftPlayerController.h"
#include "RPG/LabcraftCharacterAttributes.h"
#include "Inventory/LabcraftInventoryComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "AbilitySystemComponent.h"
#include "EnhancedInputComponent.h"
#include "InputMappingContext.h"
#include "InputAction.h"
#include "UObject/ObjectProperty.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameModeHierarchyTest, "Labcraft.GameMode.Hierarchy",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FGameModeHierarchyTest::RunTest(const FString& Parameters)
{
    // Test that ALabcraftGameMode extends AGameModeBase
    TestTrue(TEXT("ALabcraftGameMode is a child of AGameModeBase"),
        ALabcraftGameMode::StaticClass()->IsChildOf(AGameModeBase::StaticClass()));

    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCharacterHierarchyTest, "Labcraft.Character.Hierarchy",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FCharacterHierarchyTest::RunTest(const FString& Parameters)
{
    // Test that ALabcraftCharacter extends ACharacter
    TestTrue(TEXT("ALabcraftCharacter is a child of ACharacter"),
        ALabcraftCharacter::StaticClass()->IsChildOf(ACharacter::StaticClass()));

    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FControllerHierarchyTest, "Labcraft.Controller.Hierarchy",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FControllerHierarchyTest::RunTest(const FString& Parameters)
{
    // Test that ALabcraftPlayerController extends APlayerController
    TestTrue(TEXT("ALabcraftPlayerController is a child of APlayerController"),
        ALabcraftPlayerController::StaticClass()->IsChildOf(APlayerController::StaticClass()));

    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameModeDefaultPawnClassTest, "Labcraft.GameMode.DefaultPawnClass",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FGameModeDefaultPawnClassTest::RunTest(const FString& Parameters)
{
    // Create a default object to check the DefaultPawnClass property
    ALabcraftGameMode* GameMode = NewObject<ALabcraftGameMode>();
    TestNotNull(TEXT("GameMode object created"), GameMode);

    // Check DefaultPawnClass is set to ALabcraftCharacter
    TestTrue(TEXT("DefaultPawnClass equals ALabcraftCharacter::StaticClass()"),
        GameMode->DefaultPawnClass == ALabcraftCharacter::StaticClass());

    // Check PlayerControllerClass is set to ALabcraftPlayerController
    TestTrue(TEXT("PlayerControllerClass equals ALabcraftPlayerController::StaticClass()"),
        GameMode->PlayerControllerClass == ALabcraftPlayerController::StaticClass());

    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCharacterComponentsTest, "Labcraft.Character.Components",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FCharacterComponentsTest::RunTest(const FString& Parameters)
{
    // Create a default object to check components
    ALabcraftCharacter* Character = NewObject<ALabcraftCharacter>();
    TestNotNull(TEXT("Character object created"), Character);

    // Check AbilitySystemComponent exists
    TestNotNull(TEXT("AbilitySystemComponent exists"), Character->GetAbilitySystemComponent());
    TestTrue(TEXT("AbilitySystemComponent is UAbilitySystemComponent"),
        Character->GetAbilitySystemComponent()->IsA(UAbilitySystemComponent::StaticClass()));

    // Check CharacterAttributes component exists
    TestNotNull(TEXT("CharacterAttributes component exists"), Character->GetCharacterAttributes());
    TestTrue(TEXT("CharacterAttributes is ULabcraftCharacterAttributes"),
        Character->GetCharacterAttributes()->IsA(ULabcraftCharacterAttributes::StaticClass()));

    // Check InventoryComponent exists
    TestNotNull(TEXT("InventoryComponent exists"), Character->GetInventoryComponent());
    TestTrue(TEXT("InventoryComponent is ULabcraftInventoryComponent"),
        Character->GetInventoryComponent()->IsA(ULabcraftInventoryComponent::StaticClass()));

    // Check CameraSpringArm exists
    TestNotNull(TEXT("CameraSpringArm component exists"), Character->GetCameraSpringArm());
    TestTrue(TEXT("CameraSpringArm is USpringArmComponent"),
        Character->GetCameraSpringArm()->IsA(USpringArmComponent::StaticClass()));

    // Check FollowCamera exists
    TestNotNull(TEXT("FollowCamera component exists"), Character->GetFollowCamera());
    TestTrue(TEXT("FollowCamera is UCameraComponent"),
        Character->GetFollowCamera()->IsA(UCameraComponent::StaticClass()));

    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCharacterMovementConfigTest, "Labcraft.Character.MovementConfig",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FCharacterMovementConfigTest::RunTest(const FString& Parameters)
{
    ALabcraftCharacter* Character = NewObject<ALabcraftCharacter>();
    TestNotNull(TEXT("Character object created"), Character);

    UCharacterMovementComponent* Movement = Character->GetCharacterMovement();
    TestNotNull(TEXT("CharacterMovementComponent exists"), Movement);

    // Check movement configuration (data-driven values from character defaults)
    TestTrue(TEXT("bOrientRotationToMovement is true"), Movement->bOrientRotationToMovement == true);
    TestEqual(TEXT("RotationRate.Yaw matches BaseRotationRateYaw"), Movement->RotationRate.Yaw, Character->BaseRotationRateYaw);
    TestEqual(TEXT("MaxWalkSpeed matches BaseMaxWalkSpeed"), Movement->MaxWalkSpeed, Character->BaseMaxWalkSpeed);
    TestEqual(TEXT("JumpZVelocity matches BaseJumpZVelocity"), Movement->JumpZVelocity, Character->BaseJumpZVelocity);
    TestEqual(TEXT("MinAnalogWalkSpeed matches BaseMinAnalogWalkSpeed"), Movement->MinAnalogWalkSpeed, Character->BaseMinAnalogWalkSpeed);
    TestEqual(TEXT("BrakingDecelerationWalking matches BaseBrakingDecelerationWalking"), Movement->BrakingDecelerationWalking, Character->BaseBrakingDecelerationWalking);
    TestEqual(TEXT("BrakingDecelerationFalling matches BaseBrakingDecelerationFalling"), Movement->BrakingDecelerationFalling, Character->BaseBrakingDecelerationFalling);
    TestEqual(TEXT("AirControl matches BaseAirControl"), Movement->AirControl, Character->BaseAirControl);

    // Check controller rotation settings
    TestTrue(TEXT("bUseControllerRotationPitch is false"), Character->bUseControllerRotationPitch == false);
    TestTrue(TEXT("bUseControllerRotationYaw is false"), Character->bUseControllerRotationYaw == false);
    TestTrue(TEXT("bUseControllerRotationRoll is false"), Character->bUseControllerRotationRoll == false);

    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FControllerEnhancedInputSetupTest, "Labcraft.Controller.EnhancedInputSetup",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FControllerEnhancedInputSetupTest::RunTest(const FString& Parameters)
{
    ALabcraftPlayerController* Controller = NewObject<ALabcraftPlayerController>();
    TestNotNull(TEXT("Controller object created"), Controller);

    // Verify the class can be constructed without errors
    // Verify input action properties are exposed with correct types for editor assignment
    UProperty* MoveActionProp = Controller->GetClass()->FindPropertyByName(TEXT("MoveAction"));
    TestNotNull(TEXT("MoveAction property exists"), MoveActionProp);
    TestTrue(TEXT("MoveAction is UInputAction pointer"),
        MoveActionProp->IsA(UObjectProperty::StaticClass()) &&
        Cast<UObjectProperty>(MoveActionProp)->PropertyClass == UInputAction::StaticClass());

    UProperty* LookUpActionProp = Controller->GetClass()->FindPropertyByName(TEXT("LookUpAction"));
    TestNotNull(TEXT("LookUpAction property exists"), LookUpActionProp);
    TestTrue(TEXT("LookUpAction is UInputAction pointer"),
        LookUpActionProp->IsA(UObjectProperty::StaticClass()) &&
        Cast<UObjectProperty>(LookUpActionProp)->PropertyClass == UInputAction::StaticClass());

    UProperty* LookRightActionProp = Controller->GetClass()->FindPropertyByName(TEXT("LookRightAction"));
    TestNotNull(TEXT("LookRightAction property exists"), LookRightActionProp);
    TestTrue(TEXT("LookRightAction is UInputAction pointer"),
        LookRightActionProp->IsA(UObjectProperty::StaticClass()) &&
        Cast<UObjectProperty>(LookRightActionProp)->PropertyClass == UInputAction::StaticClass());

    UProperty* InputMappingContextProp = Controller->GetClass()->FindPropertyByName(TEXT("LabcraftInputMappingContext"));
    TestNotNull(TEXT("LabcraftInputMappingContext property exists"), InputMappingContextProp);
    TestTrue(TEXT("LabcraftInputMappingContext is UInputMappingContext pointer"),
        InputMappingContextProp->IsA(UObjectProperty::StaticClass()) &&
        Cast<UObjectProperty>(InputMappingContextProp)->PropertyClass == UInputMappingContext::StaticClass());

    // Verify UPROPERTY specifiers for editor assignment
    TestTrue(TEXT("MoveAction has EditAnywhere specifier"),
        MoveActionProp && (MoveActionProp->PropertyFlags & CPF_Edit) != 0);
    TestTrue(TEXT("LookUpAction has EditAnywhere specifier"),
        LookUpActionProp && (LookUpActionProp->PropertyFlags & CPF_Edit) != 0);
    TestTrue(TEXT("LookRightAction has EditAnywhere specifier"),
        LookRightActionProp && (LookRightActionProp->PropertyFlags & CPF_Edit) != 0);
    TestTrue(TEXT("LabcraftInputMappingContext has EditAnywhere specifier"),
        InputMappingContextProp && (InputMappingContextProp->PropertyFlags & CPF_Edit) != 0);

    // Note: Actual input binding is tested in integration tests with a world context

    return true;
}

// LABCRAFT_API export macro verification is a compile-time concern.
// If this file compiles and links, the export macros are correctly applied.
// No runtime test needed - the build system validates symbol visibility.

#endif // WITH_DEV_AUTOMATION_TESTS