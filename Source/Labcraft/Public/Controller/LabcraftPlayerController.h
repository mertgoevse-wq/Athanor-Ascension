// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "InputActionValue.h"
#include "LabcraftPlayerController.generated.h"

class UInputMappingContext;
class UInputAction;
class ULabcraftPauseMenuWidget;

/**
 * ALabcraftPlayerController - Player controller for Labcraft
 * Uses Enhanced Input system for WASD movement, mouse look, gamepad support,
 * pause menu management, and runtime accessibility input remapping (TR-webcam-003, ADR-0005).
 */
UCLASS()
class LABCRAFT_API ALabcraftPlayerController : public APlayerController
{
    GENERATED_BODY()

public:
    ALabcraftPlayerController();

    /** Remap a key binding for an action at runtime (accessibility / customization) */
    UFUNCTION(BlueprintCallable, Category = "Input|Remapping")
    bool RemapKey(const UInputAction* Action, FKey OldKey, FKey NewKey);

    /** Clear all key mappings for a given action */
    UFUNCTION(BlueprintCallable, Category = "Input|Remapping")
    void UnmapAllKeysFromAction(const UInputAction* Action);

    /** Get all keys currently mapped to a given action */
    UFUNCTION(BlueprintPure, Category = "Input|Remapping")
    TArray<FKey> GetMappedKeysForAction(const UInputAction* Action) const;

    /** Toggle the in-game pause menu (Story 007) */
    UFUNCTION(BlueprintCallable, Category = "UI|PauseMenu")
    void TogglePauseMenu();

    /** Open the pause menu */
    UFUNCTION(BlueprintCallable, Category = "UI|PauseMenu")
    void OpenPauseMenu();

    /** Close the pause menu */
    UFUNCTION(BlueprintCallable, Category = "UI|PauseMenu")
    void ClosePauseMenu();

    /** Check if the pause menu is currently open */
    UFUNCTION(BlueprintPure, Category = "UI|PauseMenu")
    bool IsPauseMenuOpen() const;

    /** Get the pause input action */
    UFUNCTION(BlueprintPure, Category = "Input")
    UInputAction* GetPauseAction() const { return PauseAction; }

    /** Set the pause input action */
    UFUNCTION(BlueprintCallable, Category = "Input")
    void SetPauseAction(UInputAction* Action) { PauseAction = Action; }

    /** Get the pause menu widget class */
    UFUNCTION(BlueprintPure, Category = "UI|PauseMenu")
    TSubclassOf<ULabcraftPauseMenuWidget> GetPauseMenuWidgetClass() const { return PauseMenuWidgetClass; }

    /** Set the pause menu widget class */
    UFUNCTION(BlueprintCallable, Category = "UI|PauseMenu")
    void SetPauseMenuWidgetClass(TSubclassOf<ULabcraftPauseMenuWidget> InClass) { PauseMenuWidgetClass = InClass; }

    /** Get the active pause menu widget instance */
    UFUNCTION(BlueprintPure, Category = "UI|PauseMenu")
    ULabcraftPauseMenuWidget* GetPauseMenuWidgetInstance() const { return PauseMenuWidgetInstance; }

    /** Get the primary Input Mapping Context */
    UFUNCTION(BlueprintPure, Category = "Input")
    UInputMappingContext* GetInputMappingContext() const { return LabcraftInputMappingContext; }

    /** Set the primary Input Mapping Context */
    UFUNCTION(BlueprintCallable, Category = "Input")
    void SetInputMappingContext(UInputMappingContext* Context) { LabcraftInputMappingContext = Context; }

    /** Get the 2D movement action */
    UFUNCTION(BlueprintPure, Category = "Input")
    UInputAction* GetMoveAction() const { return MoveAction; }

    /** Set the 2D movement action */
    UFUNCTION(BlueprintCallable, Category = "Input")
    void SetMoveAction(UInputAction* Action) { MoveAction = Action; }

    /** Get the forward movement action */
    UFUNCTION(BlueprintPure, Category = "Input")
    UInputAction* GetMoveForwardAction() const { return MoveForwardAction; }

    /** Set the forward movement action */
    UFUNCTION(BlueprintCallable, Category = "Input")
    void SetMoveForwardAction(UInputAction* Action) { MoveForwardAction = Action; }

    /** Get the rightward movement action */
    UFUNCTION(BlueprintPure, Category = "Input")
    UInputAction* GetMoveRightAction() const { return MoveRightAction; }

    /** Set the rightward movement action */
    UFUNCTION(BlueprintCallable, Category = "Input")
    void SetMoveRightAction(UInputAction* Action) { MoveRightAction = Action; }

    /** Get the pitch look action */
    UFUNCTION(BlueprintPure, Category = "Input")
    UInputAction* GetLookUpAction() const { return LookUpAction; }

    /** Set the pitch look action */
    UFUNCTION(BlueprintCallable, Category = "Input")
    void SetLookUpAction(UInputAction* Action) { LookUpAction = Action; }

    /** Get the yaw look action */
    UFUNCTION(BlueprintPure, Category = "Input")
    UInputAction* GetLookRightAction() const { return LookRightAction; }

    /** Set the yaw look action */
    UFUNCTION(BlueprintCallable, Category = "Input")
    void SetLookRightAction(UInputAction* Action) { LookRightAction = Action; }

    /** Get the 2D look action */
    UFUNCTION(BlueprintPure, Category = "Input")
    UInputAction* GetLookAction() const { return LookAction; }

    /** Set the 2D look action */
    UFUNCTION(BlueprintCallable, Category = "Input")
    void SetLookAction(UInputAction* Action) { LookAction = Action; }

protected:
    virtual void SetupInputComponent() override;
    virtual void BeginPlay() override;

    /** Input Mapping Context for Labcraft */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input", meta = (AllowPrivateAccess = "true"))
    TObjectPtr<UInputMappingContext> LabcraftInputMappingContext = nullptr;

    /** Move 2D input action (WASD / Left Stick - 2D Vector) */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input", meta = (AllowPrivateAccess = "true"))
    TObjectPtr<UInputAction> MoveAction = nullptr;

    /** Move forward/backward input action (1D Axis / Digital) */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input", meta = (AllowPrivateAccess = "true"))
    TObjectPtr<UInputAction> MoveForwardAction = nullptr;

    /** Move left/right input action (1D Axis / Digital) */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input", meta = (AllowPrivateAccess = "true"))
    TObjectPtr<UInputAction> MoveRightAction = nullptr;

    /** Look up/down input action (1D Pitch) */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input", meta = (AllowPrivateAccess = "true"))
    TObjectPtr<UInputAction> LookUpAction = nullptr;

    /** Look left/right input action (1D Yaw) */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input", meta = (AllowPrivateAccess = "true"))
    TObjectPtr<UInputAction> LookRightAction = nullptr;

    /** Look 2D input action (Mouse / Right Stick - 2D Vector) */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input", meta = (AllowPrivateAccess = "true"))
    TObjectPtr<UInputAction> LookAction = nullptr;

    /** Pause Menu toggle input action (Escape / Joy-Con Plus/Minus / Gamepad Start) */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input", meta = (AllowPrivateAccess = "true"))
    TObjectPtr<UInputAction> PauseAction = nullptr;

    /** Widget Blueprint class to instantiate for the pause menu */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UI|PauseMenu", meta = (AllowPrivateAccess = "true"))
    TSubclassOf<ULabcraftPauseMenuWidget> PauseMenuWidgetClass = nullptr;

    /** Active instance of the pause menu widget */
    UPROPERTY(Transient, BlueprintReadOnly, Category = "UI|PauseMenu", meta = (AllowPrivateAccess = "true"))
    TObjectPtr<ULabcraftPauseMenuWidget> PauseMenuWidgetInstance = nullptr;

private:
    /** Called to move using 2D vector (WASD / Gamepad Left Stick) */
    void Move(const FInputActionValue& Value);

    /** Called to move forward/backward (1D axis) */
    void MoveForward(const FInputActionValue& Value);

    /** Called to move left/right (1D axis) */
    void MoveRight(const FInputActionValue& Value);

    /** Called to look up/down (Pitch) */
    void LookUp(const FInputActionValue& Value);

    /** Called to look left/right (Yaw) */
    void LookRight(const FInputActionValue& Value);

    /** Called to look using 2D vector (Mouse / Gamepad Right Stick) */
    void Look2D(const FInputActionValue& Value);
};
