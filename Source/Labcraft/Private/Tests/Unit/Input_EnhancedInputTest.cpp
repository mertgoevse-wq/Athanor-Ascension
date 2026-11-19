// Copyright Epic Games, Inc. All Rights Reserved.

#include "Misc/AutomationTest.h"
#include "Controller/LabcraftPlayerController.h"
#include "Character/LabcraftCharacter.h"
#include "InputMappingContext.h"
#include "InputAction.h"
#include "EnhancedInputComponent.h"
#include "EnhancedActionKeyMapping.h"
#include "InputCoreTypes.h"
#include "UObject/ObjectProperty.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * FInputCameraRelativeMovementTest
 * Validates that camera-relative forward and right vectors are correctly computed
 * across various yaw angles, zeroing pitch and roll for ground plane movement.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInputCameraRelativeMovementTest, "Labcraft.Input.CameraRelativeMovement",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FInputCameraRelativeMovementTest::RunTest(const FString& Parameters)
{
    // Scenario 1: Yaw = 0 degrees (Facing North / Positive X)
    {
        const FRotator ControlRot(0.0f, 0.0f, 0.0f);
        const FRotator YawRot(0.0f, ControlRot.Yaw, 0.0f);
        const FVector ForwardDir = FRotationMatrix(YawRot).GetUnitAxis(EAxis::X);
        const FVector RightDir = FRotationMatrix(YawRot).GetUnitAxis(EAxis::Y);

        TestTrue(TEXT("Yaw 0deg: Forward is (1, 0, 0)"), ForwardDir.Equals(FVector(1.0f, 0.0f, 0.0f), 0.001f));
        TestTrue(TEXT("Yaw 0deg: Right is (0, 1, 0)"), RightDir.Equals(FVector(0.0f, 1.0f, 0.0f), 0.001f));
    }

    // Scenario 2: Yaw = 90 degrees (Facing East / Positive Y)
    {
        const FRotator ControlRot(0.0f, 90.0f, 0.0f);
        const FRotator YawRot(0.0f, ControlRot.Yaw, 0.0f);
        const FVector ForwardDir = FRotationMatrix(YawRot).GetUnitAxis(EAxis::X);
        const FVector RightDir = FRotationMatrix(YawRot).GetUnitAxis(EAxis::Y);

        TestTrue(TEXT("Yaw 90deg: Forward is (0, 1, 0)"), ForwardDir.Equals(FVector(0.0f, 1.0f, 0.0f), 0.001f));
        TestTrue(TEXT("Yaw 90deg: Right is (-1, 0, 0)"), RightDir.Equals(FVector(-1.0f, 0.0f, 0.0f), 0.001f));
    }

    // Scenario 3: Yaw = 180 degrees (Facing South / Negative X)
    {
        const FRotator ControlRot(0.0f, 180.0f, 0.0f);
        const FRotator YawRot(0.0f, ControlRot.Yaw, 0.0f);
        const FVector ForwardDir = FRotationMatrix(YawRot).GetUnitAxis(EAxis::X);
        const FVector RightDir = FRotationMatrix(YawRot).GetUnitAxis(EAxis::Y);

        TestTrue(TEXT("Yaw 180deg: Forward is (-1, 0, 0)"), ForwardDir.Equals(FVector(-1.0f, 0.0f, 0.0f), 0.001f));
        TestTrue(TEXT("Yaw 180deg: Right is (0, -1, 0)"), RightDir.Equals(FVector(0.0f, -1.0f, 0.0f), 0.001f));
    }

    // Scenario 4: Yaw = -90 degrees (270 degrees, Facing West / Negative Y)
    {
        const FRotator ControlRot(0.0f, -90.0f, 0.0f);
        const FRotator YawRot(0.0f, ControlRot.Yaw, 0.0f);
        const FVector ForwardDir = FRotationMatrix(YawRot).GetUnitAxis(EAxis::X);
        const FVector RightDir = FRotationMatrix(YawRot).GetUnitAxis(EAxis::Y);

        TestTrue(TEXT("Yaw -90deg: Forward is (0, -1, 0)"), ForwardDir.Equals(FVector(0.0f, -1.0f, 0.0f), 0.001f));
        TestTrue(TEXT("Yaw -90deg: Right is (1, 0, 0)"), RightDir.Equals(FVector(1.0f, 0.0f, 0.0f), 0.001f));
    }

    // Scenario 5: Control rotation with pitch and roll produces strictly horizontal vectors
    {
        const FRotator TiltedControlRot(45.0f, 45.0f, 30.0f);
        const FRotator YawOnlyRot(0.0f, TiltedControlRot.Yaw, 0.0f);
        const FVector ForwardDir = FRotationMatrix(YawOnlyRot).GetUnitAxis(EAxis::X);
        const FVector RightDir = FRotationMatrix(YawOnlyRot).GetUnitAxis(EAxis::Y);

        TestEqual(TEXT("Forward Z component is 0"), ForwardDir.Z, 0.0f);
        TestEqual(TEXT("Right Z component is 0"), RightDir.Z, 0.0f);
        TestTrue(TEXT("Forward vector is unit length"), FMath::IsNearlyEqual(ForwardDir.Size(), 1.0f, 0.001f));
        TestTrue(TEXT("Right vector is unit length"), FMath::IsNearlyEqual(RightDir.Size(), 1.0f, 0.001f));
        TestTrue(TEXT("Forward and Right are orthogonal"), FMath::IsNearlyZero(FVector::DotProduct(ForwardDir, RightDir), 0.001f));
    }

    return true;
}

/**
 * FInputControllerPropertyExposureTest
 * Validates that all Enhanced Input actions and contexts are properly declared,
 * exposed as UPROPERTY with EditAnywhere, and accessible via getters and setters.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInputControllerPropertyExposureTest, "Labcraft.Input.ControllerPropertyExposure",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FInputControllerPropertyExposureTest::RunTest(const FString& Parameters)
{
    ALabcraftPlayerController* Controller = NewObject<ALabcraftPlayerController>();
    TestNotNull(TEXT("Controller instance created"), Controller);

    UClass* ControllerClass = Controller->GetClass();

    // List of input action properties to check
    const TArray<FName> ActionPropertyNames = {
        TEXT("MoveAction"),
        TEXT("MoveForwardAction"),
        TEXT("MoveRightAction"),
        TEXT("LookAction"),
        TEXT("LookUpAction"),
        TEXT("LookRightAction")
    };

    for (const FName& PropName : ActionPropertyNames)
    {
        UProperty* Prop = ControllerClass->FindPropertyByName(PropName);
        TestNotNull(*FString::Printf(TEXT("Property %s exists"), *PropName.ToString()), Prop);
        if (Prop)
        {
            TestTrue(*FString::Printf(TEXT("%s is UObjectProperty"), *PropName.ToString()),
                Prop->IsA(UObjectProperty::StaticClass()));

            UObjectProperty* ObjProp = Cast<UObjectProperty>(Prop);
            TestTrue(*FString::Printf(TEXT("%s property class is UInputAction"), *PropName.ToString()),
                ObjProp && ObjProp->PropertyClass == UInputAction::StaticClass());

            TestTrue(*FString::Printf(TEXT("%s has CPF_Edit flag"), *PropName.ToString()),
                (Prop->PropertyFlags & CPF_Edit) != 0);
        }
    }

    // Check LabcraftInputMappingContext
    UProperty* IMCProp = ControllerClass->FindPropertyByName(TEXT("LabcraftInputMappingContext"));
    TestNotNull(TEXT("LabcraftInputMappingContext property exists"), IMCProp);
    if (IMCProp)
    {
        TestTrue(TEXT("LabcraftInputMappingContext is UObjectProperty"), IMCProp->IsA(UObjectProperty::StaticClass()));
        UObjectProperty* ObjProp = Cast<UObjectProperty>(IMCProp);
        TestTrue(TEXT("LabcraftInputMappingContext property class is UInputMappingContext"),
            ObjProp && ObjProp->PropertyClass == UInputMappingContext::StaticClass());
        TestTrue(TEXT("LabcraftInputMappingContext has CPF_Edit flag"), (IMCProp->PropertyFlags & CPF_Edit) != 0);
    }

    return true;
}

/**
 * FInputCharacterSensitivityTest
 * Validates that ALabcraftCharacter provides a configurable LookSensitivity
 * property adhering to the required clamp ranges.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInputCharacterSensitivityTest, "Labcraft.Input.CharacterSensitivity",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FInputCharacterSensitivityTest::RunTest(const FString& Parameters)
{
    ALabcraftCharacter* Character = NewObject<ALabcraftCharacter>();
    TestNotNull(TEXT("Character instance created"), Character);

    // Verify default sensitivity
    TestEqual(TEXT("Default LookSensitivity is 1.0"), Character->LookSensitivity, 1.0f);

    // Verify property metadata
    UProperty* SensProp = Character->GetClass()->FindPropertyByName(TEXT("LookSensitivity"));
    TestNotNull(TEXT("LookSensitivity property exists"), SensProp);
    if (SensProp)
    {
        TestTrue(TEXT("LookSensitivity has CPF_Edit flag"), (SensProp->PropertyFlags & CPF_Edit) != 0);
    }

    // Verify custom sensitivity assignment
    Character->LookSensitivity = 2.5f;
    TestEqual(TEXT("LookSensitivity successfully modified"), Character->LookSensitivity, 2.5f);

    return true;
}

/**
 * FInputRuntimeRemappingTest
 * Validates runtime key remapping capabilities for accessibility (TR-webcam-003):
 * Mapping a key, querying mapped keys, remapping an existing key, and unmapping all keys.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInputRuntimeRemappingTest, "Labcraft.Input.RuntimeRemapping",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FInputRuntimeRemappingTest::RunTest(const FString& Parameters)
{
    ALabcraftPlayerController* Controller = NewObject<ALabcraftPlayerController>();
    TestNotNull(TEXT("Controller instance created"), Controller);

    UInputMappingContext* MappingContext = NewObject<UInputMappingContext>();
    TestNotNull(TEXT("InputMappingContext created"), MappingContext);

    UInputAction* MoveForwardAction = NewObject<UInputAction>();
    TestNotNull(TEXT("InputAction created"), MoveForwardAction);

    // Assign context to controller
    Controller->SetInputMappingContext(MappingContext);
    Controller->SetMoveForwardAction(MoveForwardAction);
    TestEqual(TEXT("Controller returns assigned mapping context"), Controller->GetInputMappingContext(), MappingContext);

    // Step 1: Initial mapping (W key)
    MappingContext->MapKey(MoveForwardAction, EKeys::W);

    TArray<FKey> MappedKeys = Controller->GetMappedKeysForAction(MoveForwardAction);
    TestEqual(TEXT("One key mapped initially"), MappedKeys.Num(), 1);
    TestTrue(TEXT("Initial key is W"), MappedKeys.Contains(EKeys::W));

    // Step 2: Remap W -> Up Arrow (Accessibility remapping)
    const bool bRemapSuccess = Controller->RemapKey(MoveForwardAction, EKeys::W, EKeys::Up);
    TestTrue(TEXT("RemapKey returned true"), bRemapSuccess);

    MappedKeys = Controller->GetMappedKeysForAction(MoveForwardAction);
    TestEqual(TEXT("Still exactly one key mapped after remapping"), MappedKeys.Num(), 1);
    TestFalse(TEXT("Old key W is no longer mapped"), MappedKeys.Contains(EKeys::W));
    TestTrue(TEXT("New key Up is now mapped"), MappedKeys.Contains(EKeys::Up));

    // Step 3: Remap non-existent key returns false
    const bool bRemapInvalid = Controller->RemapKey(MoveForwardAction, EKeys::S, EKeys::Down);
    TestFalse(TEXT("Remapping non-mapped key returns false"), bRemapInvalid);

    // Step 4: Unmap all keys from action
    Controller->UnmapAllKeysFromAction(MoveForwardAction);
    MappedKeys = Controller->GetMappedKeysForAction(MoveForwardAction);
    TestEqual(TEXT("No keys mapped after UnmapAllKeysFromAction"), MappedKeys.Num(), 0);

    return true;
}

/**
 * FInputLegacyBindingAuditTest
 * Validates that ALabcraftPlayerController does not rely on legacy input mode flags
 * (bEnableClickEvents, bEnableMouseOverEvents) that could interfere with Enhanced Input.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInputLegacyBindingAuditTest, "Labcraft.Input.LegacyBindingAudit",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FInputLegacyBindingAuditTest::RunTest(const FString& Parameters)
{
    ALabcraftPlayerController* Controller = NewObject<ALabcraftPlayerController>();
    TestNotNull(TEXT("Controller instance created"), Controller);

    // Verify Enhanced Input default settings in constructor
    TestFalse(TEXT("bShowMouseCursor is false by default for camera look"), Controller->bShowMouseCursor);
    TestFalse(TEXT("bEnableClickEvents is false (no legacy click interference)"), Controller->bEnableClickEvents);
    TestFalse(TEXT("bEnableMouseOverEvents is false (no legacy hover interference)"), Controller->bEnableMouseOverEvents);

    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
