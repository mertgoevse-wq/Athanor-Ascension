// Copyright Epic Games, Inc. All Rights Reserved.

#include "Controller/LabcraftPlayerController.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "InputAction.h"
#include "Character/LabcraftCharacter.h"
#include "UI/LabcraftPauseMenuWidget.h"
#include "Blueprint/UserWidget.h"

ALabcraftPlayerController::ALabcraftPlayerController()
{
    // Enable Enhanced Input mouse behavior
    bShowMouseCursor = false;
    bEnableClickEvents = false;
    bEnableMouseOverEvents = false;
}

void ALabcraftPlayerController::BeginPlay()
{
    Super::BeginPlay();

    // Register Input Mapping Context (IMC_Labcraft) with EnhancedInputLocalPlayerSubsystem
    if (ULocalPlayer* LocalPlayer = Cast<ULocalPlayer>(Player))
    {
        if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LocalPlayer))
        {
            if (LabcraftInputMappingContext)
            {
                Subsystem->AddMappingContext(LabcraftInputMappingContext, 0);
            }
        }
    }
}

void ALabcraftPlayerController::SetupInputComponent()
{
    Super::SetupInputComponent();

    // Verify and cast to UEnhancedInputComponent
    UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(InputComponent);
    if (!EnhancedInput)
    {
        return;
    }

    // Bind 2D Movement Action (WASD / Left Stick vector)
    if (MoveAction)
    {
        EnhancedInput->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ALabcraftPlayerController::Move);
    }

    // Bind 1D Forward Movement Action
    if (MoveForwardAction)
    {
        EnhancedInput->BindAction(MoveForwardAction, ETriggerEvent::Triggered, this, &ALabcraftPlayerController::MoveForward);
    }

    // Bind 1D Right Movement Action
    if (MoveRightAction)
    {
        EnhancedInput->BindAction(MoveRightAction, ETriggerEvent::Triggered, this, &ALabcraftPlayerController::MoveRight);
    }

    // Bind 2D Look Action (Mouse XY / Right Stick vector)
    if (LookAction)
    {
        EnhancedInput->BindAction(LookAction, ETriggerEvent::Triggered, this, &ALabcraftPlayerController::Look2D);
    }

    // Bind 1D Look Up/Down Action (Pitch)
    if (LookUpAction)
    {
        EnhancedInput->BindAction(LookUpAction, ETriggerEvent::Triggered, this, &ALabcraftPlayerController::LookUp);
    }

    // Bind 1D Look Left/Right Action (Yaw)
    if (LookRightAction)
    {
        EnhancedInput->BindAction(LookRightAction, ETriggerEvent::Triggered, this, &ALabcraftPlayerController::LookRight);
    }

    // Bind Pause Menu Action (Escape / Joy-Con Plus/Minus / Gamepad Start - Story 007)
    if (PauseAction)
    {
        EnhancedInput->BindAction(PauseAction, ETriggerEvent::Started, this, &ALabcraftPlayerController::TogglePauseMenu);
    }
}

void ALabcraftPlayerController::Move(const FInputActionValue& Value)
{
    if (ALabcraftCharacter* Character = Cast<ALabcraftCharacter>(GetPawn()))
    {
        const FVector2D AxisValue = Value.Get<FVector2D>();
        if (!AxisValue.IsNearlyZero())
        {
            // Camera-relative forward and right vectors using ControlRotation Yaw
            const FRotator ControlRot = GetControlRotation();
            const FRotator YawRot(0.0f, ControlRot.Yaw, 0.0f);
            const FVector ForwardDir = FRotationMatrix(YawRot).GetUnitAxis(EAxis::X);
            const FVector RightDir = FRotationMatrix(YawRot).GetUnitAxis(EAxis::Y);

            // Apply movement input along camera-relative axes
            Character->AddMovementInput(ForwardDir, AxisValue.X);
            Character->AddMovementInput(RightDir, AxisValue.Y);
        }
    }
}

void ALabcraftPlayerController::MoveForward(const FInputActionValue& Value)
{
    if (ALabcraftCharacter* Character = Cast<ALabcraftCharacter>(GetPawn()))
    {
        const float AxisValue = Value.Get<float>();
        if (!FMath::IsNearlyZero(AxisValue))
        {
            const FRotator ControlRot = GetControlRotation();
            const FRotator YawRot(0.0f, ControlRot.Yaw, 0.0f);
            const FVector ForwardDir = FRotationMatrix(YawRot).GetUnitAxis(EAxis::X);
            Character->AddMovementInput(ForwardDir, AxisValue);
        }
    }
}

void ALabcraftPlayerController::MoveRight(const FInputActionValue& Value)
{
    if (ALabcraftCharacter* Character = Cast<ALabcraftCharacter>(GetPawn()))
    {
        const float AxisValue = Value.Get<float>();
        if (!FMath::IsNearlyZero(AxisValue))
        {
            const FRotator ControlRot = GetControlRotation();
            const FRotator YawRot(0.0f, ControlRot.Yaw, 0.0f);
            const FVector RightDir = FRotationMatrix(YawRot).GetUnitAxis(EAxis::Y);
            Character->AddMovementInput(RightDir, AxisValue);
        }
    }
}

void ALabcraftPlayerController::Look2D(const FInputActionValue& Value)
{
    const FVector2D LookAxisVector = Value.Get<FVector2D>();
    if (!LookAxisVector.IsNearlyZero())
    {
        float Sensitivity = 1.0f;
        if (const ALabcraftCharacter* Character = Cast<ALabcraftCharacter>(GetPawn()))
        {
            Sensitivity = Character->LookSensitivity;
        }

        AddYawInput(LookAxisVector.X * Sensitivity);
        AddPitchInput(LookAxisVector.Y * Sensitivity);
    }
}

void ALabcraftPlayerController::LookUp(const FInputActionValue& Value)
{
    const float AxisValue = Value.Get<float>();
    if (!FMath::IsNearlyZero(AxisValue))
    {
        float Sensitivity = 1.0f;
        if (const ALabcraftCharacter* Character = Cast<ALabcraftCharacter>(GetPawn()))
        {
            Sensitivity = Character->LookSensitivity;
        }

        AddPitchInput(AxisValue * Sensitivity);
    }
}

void ALabcraftPlayerController::LookRight(const FInputActionValue& Value)
{
    const float AxisValue = Value.Get<float>();
    if (!FMath::IsNearlyZero(AxisValue))
    {
        float Sensitivity = 1.0f;
        if (const ALabcraftCharacter* Character = Cast<ALabcraftCharacter>(GetPawn()))
        {
            Sensitivity = Character->LookSensitivity;
        }

        AddYawInput(AxisValue * Sensitivity);
    }
}

bool ALabcraftPlayerController::RemapKey(const UInputAction* Action, FKey OldKey, FKey NewKey)
{
    if (!LabcraftInputMappingContext || !Action)
    {
        return false;
    }

    bool bFound = false;
    const TArray<FEnhancedActionKeyMapping>& Mappings = LabcraftInputMappingContext->GetMappings();
    for (const FEnhancedActionKeyMapping& Mapping : Mappings)
    {
        if (Mapping.Action == Action && Mapping.Key == OldKey)
        {
            bFound = true;
            break;
        }
    }

    if (!bFound)
    {
        return false;
    }

    // Unmap old key and map new key in the Input Mapping Context
    LabcraftInputMappingContext->UnmapKey(Action, OldKey);
    LabcraftInputMappingContext->MapKey(Action, NewKey);

    // Rebuild active control mappings for local player subsystem
    if (ULocalPlayer* LocalPlayer = Cast<ULocalPlayer>(Player))
    {
        if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LocalPlayer))
        {
            Subsystem->RequestRebuildControlMappings();
        }
    }

    return true;
}

void ALabcraftPlayerController::UnmapAllKeysFromAction(const UInputAction* Action)
{
    if (!LabcraftInputMappingContext || !Action)
    {
        return;
    }

    LabcraftInputMappingContext->UnmapAllKeysFromAction(Action);

    if (ULocalPlayer* LocalPlayer = Cast<ULocalPlayer>(Player))
    {
        if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LocalPlayer))
        {
            Subsystem->RequestRebuildControlMappings();
        }
    }
}

TArray<FKey> ALabcraftPlayerController::GetMappedKeysForAction(const UInputAction* Action) const
{
    TArray<FKey> Result;
    if (!LabcraftInputMappingContext || !Action)
    {
        return Result;
    }

    const TArray<FEnhancedActionKeyMapping>& Mappings = LabcraftInputMappingContext->GetMappings();
    for (const FEnhancedActionKeyMapping& Mapping : Mappings)
    {
        if (Mapping.Action == Action)
        {
            Result.Add(Mapping.Key);
        }
    }

    return Result;
}

void ALabcraftPlayerController::TogglePauseMenu()
{
    if (IsPauseMenuOpen())
    {
        ClosePauseMenu();
    }
    else
    {
        OpenPauseMenu();
    }
}

void ALabcraftPlayerController::OpenPauseMenu()
{
    if (!PauseMenuWidgetInstance)
    {
        UClass* WidgetClassToUse = PauseMenuWidgetClass ? PauseMenuWidgetClass.Get() : ULabcraftPauseMenuWidget::StaticClass();
        if (WidgetClassToUse)
        {
            PauseMenuWidgetInstance = CreateWidget<ULabcraftPauseMenuWidget>(this, WidgetClassToUse);
        }
    }

    if (PauseMenuWidgetInstance)
    {
        PauseMenuWidgetInstance->OpenMenu();
    }
}

void ALabcraftPlayerController::ClosePauseMenu()
{
    if (PauseMenuWidgetInstance)
    {
        PauseMenuWidgetInstance->CloseMenu();
    }
}

bool ALabcraftPlayerController::IsPauseMenuOpen() const
{
    return PauseMenuWidgetInstance != nullptr && PauseMenuWidgetInstance->IsInViewport();
}

