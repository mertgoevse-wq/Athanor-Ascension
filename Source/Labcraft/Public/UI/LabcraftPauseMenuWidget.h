// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "LabcraftPauseMenuWidget.generated.h"

class UButton;
class UTextBlock;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPauseMenuCreativeModeChanged, bool, bIsCreativeMode);

/**
 * ULabcraftPauseMenuWidget - C++ Base class for the Labcraft In-Game Pause Menu (Story 007).
 * Provides buttons for Resuming the game, Toggling Creative Mode, and Quitting.
 * Designed to be easily subclassed in Unreal Editor as WBP_PauseMenu (Blueprint-first).
 */
UCLASS(Blueprintable, Abstract)
class LABCRAFT_API ULabcraftPauseMenuWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    ULabcraftPauseMenuWidget(const FObjectInitializer& ObjectInitializer);

    /** Opens and initializes the pause menu (pauses world, shows cursor, sets UI input) */
    UFUNCTION(BlueprintCallable, Category = "PauseMenu")
    virtual void OpenMenu();

    /** Closes the pause menu and resumes gameplay (unpauses world, hides cursor, restores game input) */
    UFUNCTION(BlueprintCallable, Category = "PauseMenu")
    virtual void CloseMenu();

    /** Called when the player clicks Resume or presses Escape/Start while paused */
    UFUNCTION(BlueprintCallable, Category = "PauseMenu")
    void OnResumeClicked();

    /** Called when the player clicks the Creative Mode toggle button */
    UFUNCTION(BlueprintCallable, Category = "PauseMenu")
    void OnToggleCreativeModeClicked();

    /** Called when the player clicks Quit */
    UFUNCTION(BlueprintCallable, Category = "PauseMenu")
    void OnQuitClicked();

    /** Check if Creative Mode is currently active in the current world */
    UFUNCTION(BlueprintPure, Category = "PauseMenu|CreativeMode")
    bool IsCreativeModeActive() const;

    /** Toggles Creative Mode in the game mode */
    UFUNCTION(BlueprintCallable, Category = "PauseMenu|CreativeMode")
    bool ToggleCreativeMode();

    /** Returns display text for the Creative Mode button (e.g. "Creative Mode: ON" / "Creative Mode: OFF") */
    UFUNCTION(BlueprintPure, Category = "PauseMenu|CreativeMode")
    FText GetCreativeModeButtonText() const;

    /** Event broadcast when Creative Mode is changed from this menu */
    UPROPERTY(BlueprintAssignable, Category = "PauseMenu|CreativeMode")
    FOnPauseMenuCreativeModeChanged OnCreativeModeStateChanged;

    /** Blueprint hook called when the pause menu opens */
    UFUNCTION(BlueprintImplementableEvent, Category = "PauseMenu")
    void BP_OnMenuOpened();

    /** Blueprint hook called when the pause menu closes */
    UFUNCTION(BlueprintImplementableEvent, Category = "PauseMenu")
    void BP_OnMenuClosed();

    /** Blueprint hook called when creative mode status changes */
    UFUNCTION(BlueprintImplementableEvent, Category = "PauseMenu")
    void BP_OnCreativeModeChanged(bool bNewCreativeMode);

protected:
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;

    /** Optional widget bindings for visual UMG designers */
    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "PauseMenu|Widgets")
    TObjectPtr<UButton> ResumeButton;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "PauseMenu|Widgets")
    TObjectPtr<UButton> CreativeModeButton;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "PauseMenu|Widgets")
    TObjectPtr<UTextBlock> CreativeModeText;

    UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "PauseMenu|Widgets")
    TObjectPtr<UButton> QuitButton;

private:
    /** Synchronize UI button labels with current GameMode state */
    void RefreshCreativeModeUI();
};
