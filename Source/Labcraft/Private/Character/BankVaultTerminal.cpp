// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#include "Character/BankVaultTerminal.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"

ABankVaultTerminal::ABankVaultTerminal()
{
    PrimaryActorTick.bCanEverTick = false;

    RootSceneComponent = CreateDefaultSubobject<USceneComponent>(TEXT("RootSceneComponent"));
    RootComponent = RootSceneComponent;

    TerminalMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TerminalMesh"));
    TerminalMesh->SetupAttachment(RootComponent);

    InteractionTrigger = CreateDefaultSubobject<UBoxComponent>(TEXT("InteractionTrigger"));
    InteractionTrigger->SetupAttachment(RootComponent);
    InteractionTrigger->SetBoxExtent(FVector(100.0f, 100.0f, 100.0f));

    InteractionPrompt = FText::FromString(TEXT("Access Municipal Vault"));
    TerminalId = TEXT("TERMINAL_SANCTUARY_01");
}

UOpenWorldBankingSubsystem* ABankVaultTerminal::ResolveBankingSubsystem(UOpenWorldBankingSubsystem* InSubsystem) const
{
    if (InSubsystem)
    {
        return InSubsystem;
    }

    UGameInstance* GameInstance = UGameplayStatics::GetGameInstance(this);
    if (GameInstance)
    {
        return GameInstance->GetSubsystem<UOpenWorldBankingSubsystem>();
    }

    return nullptr;
}

bool ABankVaultTerminal::TryDeposit(
    const FString& ItemId,
    int32 Quantity,
    float PurityPercentage,
    bool bIsSealedGlassware,
    FGuid& OutItemGuid,
    UOpenWorldBankingSubsystem* InSubsystem)
{
    UOpenWorldBankingSubsystem* BankingSub = ResolveBankingSubsystem(InSubsystem);
    if (!BankingSub)
    {
        return false;
    }

    if (BankingSub->GetOccupiedSlotCount() >= BankingSub->GetMaxVaultCapacity())
    {
        return false;
    }

    return BankingSub->DepositItem(ItemId, Quantity, PurityPercentage, bIsSealedGlassware, OutItemGuid);
}

bool ABankVaultTerminal::TryWithdraw(
    const FGuid& ItemGuid,
    int32 Quantity,
    FBankStorageSlot& OutWithdrawnSlot,
    UOpenWorldBankingSubsystem* InSubsystem)
{
    UOpenWorldBankingSubsystem* BankingSub = ResolveBankingSubsystem(InSubsystem);
    if (!BankingSub)
    {
        return false;
    }

    return BankingSub->WithdrawItem(ItemGuid, Quantity, OutWithdrawnSlot);
}

bool ABankVaultTerminal::IsVaultFull(UOpenWorldBankingSubsystem* InSubsystem) const
{
    UOpenWorldBankingSubsystem* BankingSub = ResolveBankingSubsystem(InSubsystem);
    if (!BankingSub)
    {
        return false;
    }

    return BankingSub->GetOccupiedSlotCount() >= BankingSub->GetMaxVaultCapacity();
}

int32 ABankVaultTerminal::GetVaultItemCount(UOpenWorldBankingSubsystem* InSubsystem) const
{
    UOpenWorldBankingSubsystem* BankingSub = ResolveBankingSubsystem(InSubsystem);
    if (!BankingSub)
    {
        return 0;
    }

    return BankingSub->GetOccupiedSlotCount();
}

TArray<FBankStorageSlot> ABankVaultTerminal::GetVaultContents(UOpenWorldBankingSubsystem* InSubsystem) const
{
    UOpenWorldBankingSubsystem* BankingSub = ResolveBankingSubsystem(InSubsystem);
    if (!BankingSub)
    {
        return TArray<FBankStorageSlot>();
    }

    return BankingSub->GetAllVaultSlots();
}
