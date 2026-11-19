// Copyright Epic Games, Inc. All Rights Reserved.

#include "UI/LabcraftPauseMenuWidget.h"
#include "GameMode/LabcraftGameMode.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"

#define LOCTEXT_NAMESPACE "LabcraftUI"

ULabcraftPauseMenuWidget::ULabcraftPauseMenuWidget(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    SetIsFocusable(true);
}

void ULabcraftPauseMenuWidget::NativeConstruct()
{
    Super::NativeConstruct();

    // Hook up visual button events if bound in Blueprint
    if (ResumeButton)
    {
        ResumeButton->OnClicked.AddDynamic(this, &ULabcraftPauseMenuWidget::OnResumeClicked);
    }

    if (CreativeModeButton)
    {
        CreativeModeButton->OnClicked.AddDynamic(this, &ULabcraftPauseMenuWidget::OnToggleCreativeModeClicked);
    }

    if (QuitButton)
    {
        QuitButton->OnClicked.AddDynamic(this, &ULabcraftPauseMenuWidget::OnQuitClicked);
    }

    RefreshCreativeModeUI();
}

void ULabcraftPauseMenuWidget::NativeDestruct()
{
    if (ResumeButton)
    {
        ResumeButton->OnClicked.RemoveAll(this);
    }

    if (CreativeModeButton)
    {
        CreativeModeButton->OnClicked.RemoveAll(this);
    }

    if (QuitButton)
    {
        QuitButton->OnClicked.RemoveAll(this);
    }

    Super::NativeDestruct();
}

void ULabcraftPauseMenuWidget::OpenMenu()
{
    UWorld* World = GetWorld();
    if (!World)
    {
        return;
    }

    // 1. Pause gameplay simulation
    UGameplayStatics::SetGamePaused(World, true);

    // 2. Set input mode to UI and Game, make cursor visible
    APlayerController* PC = GetOwningPlayer();
    if (!PC)
    {
        PC = UGameplayStatics::GetPlayerController(World, 0);
    }

    if (PC)
    {
        FInputModeGameAndUI InputMode;
        InputMode.SetWidgetToFocus(TakeWidget());
        InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
        PC->SetInputMode(InputMode);
        PC->bShowMouseCursor = true;
    }

    // 3. Add to screen viewport if not already added
    if (!IsInViewport())
    {
        AddToViewport(100); // High Z-Order for pause overlay
    }

    RefreshCreativeModeUI();
    BP_OnMenuOpened();
}

void ULabcraftPauseMenuWidget::CloseMenu()
{
    UWorld* World = GetWorld();
    if (!World)
    {
        return;
    }

    // 1. Unpause gameplay simulation
    UGameplayStatics::SetGamePaused(World, false);

    // 2. Restore game-only input mode, hide cursor
    APlayerController* PC = GetOwningPlayer();
    if (!PC)
    {
        PC = UGameplayStatics::GetPlayerController(World, 0);
    }

    if (PC)
    {
        FInputModeGameOnly InputMode;
        PC->SetInputMode(InputMode);
        PC->bShowMouseCursor = false;
    }

    // 3. Remove from viewport
    RemoveFromParent();

    BP_OnMenuClosed();
}

void ULabcraftPauseMenuWidget::OnResumeClicked()
{
    CloseMenu();
}

void ULabcraftPauseMenuWidget::OnToggleCreativeModeClicked()
{
    ToggleCreativeMode();
}

void ULabcraftPauseMenuWidget::OnQuitClicked()
{
    UWorld* World = GetWorld();
    if (!World)
    {
        return;
    }

    APlayerController* PC = GetOwningPlayer();
    if (!PC)
    {
        PC = UGameplayStatics::GetPlayerController(World, 0);
    }

    UKismetSystemLibrary::QuitGame(World, PC, EQuitPreference::Quit, false);
}

bool ULabcraftPauseMenuWidget::IsCreativeModeActive() const
{
    return ALabcraftGameMode::IsCreativeModeActive(this);
}

bool ULabcraftPauseMenuWidget::ToggleCreativeMode()
{
    UWorld* World = GetWorld();
    if (!World)
    {
        return false;
    }

    ALabcraftGameMode* GameMode = World->GetAuthGameMode<ALabcraftGameMode>();
    if (GameMode)
    {
        GameMode->ToggleCreativeMode();
        const bool bNewState = GameMode->IsCreativeMode();
        RefreshCreativeModeUI();
        OnCreativeModeStateChanged.Broadcast(bNewState);
        BP_OnCreativeModeChanged(bNewState);
        return true;
    }

    return false;
}

FText ULabcraftPauseMenuWidget::GetCreativeModeButtonText() const
{
    const bool bActive = IsCreativeModeActive();
    if (bActive)
    {
        return NSLOCTEXT("LabcraftUI", "CreativeModeOn", "Creative Mode: ON");
    }
    else
    {
        return NSLOCTEXT("LabcraftUI", "CreativeModeOff", "Creative Mode: OFF");
    }
}

void ULabcraftPauseMenuWidget::RefreshCreativeModeUI()
{
    if (CreativeModeText)
    {
        CreativeModeText->SetText(GetCreativeModeButtonText());
    }
}

#undef LOCTEXT_NAMESPACE
