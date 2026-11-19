// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#include "Character/OpenWorldBankingSubsystem.h"

void UOpenWorldBankingSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    VaultSlots.Empty();
    MaxVaultCapacity = 100;
}

void UOpenWorldBankingSubsystem::Deinitialize()
{
    VaultSlots.Empty();
    Super::Deinitialize();
}

bool UOpenWorldBankingSubsystem::DepositItem(
    const FString& ItemId,
    int32 Quantity,
    float PurityPercentage,
    bool bIsSealedGlassware,
    FGuid& OutItemGuid)
{
    if (ItemId.IsEmpty() || Quantity <= 0)
    {
        return false;
    }

    // Check if stacking with an existing unsealed item of identical purity is possible
    if (!bIsSealedGlassware)
    {
        for (FBankStorageSlot& Slot : VaultSlots)
        {
            if (Slot.ItemID == ItemId && !Slot.bIsSealedGlassware &&
                FMath::IsNearlyEqual(Slot.PurityPercentage, PurityPercentage, 0.05f))
            {
                Slot.StackQuantity += Quantity;
                OutItemGuid = Slot.ItemGuid;
                OnBankDeposit.Broadcast(OutItemGuid, Quantity);
                return true;
            }
        }
    }

    // Check capacity limit for new discrete slot
    if (VaultSlots.Num() >= MaxVaultCapacity)
    {
        return false;
    }

    FBankStorageSlot NewSlot;
    NewSlot.ItemGuid = FGuid::NewGuid();
    NewSlot.ItemID = ItemId;
    NewSlot.StackQuantity = Quantity;
    NewSlot.PurityPercentage = PurityPercentage;
    NewSlot.bIsSealedGlassware = bIsSealedGlassware;

    VaultSlots.Add(NewSlot);
    OutItemGuid = NewSlot.ItemGuid;

    OnBankDeposit.Broadcast(OutItemGuid, Quantity);
    return true;
}

bool UOpenWorldBankingSubsystem::WithdrawItem(const FGuid& ItemGuid, int32 Quantity, FBankStorageSlot& OutWithdrawnSlot)
{
    if (!ItemGuid.IsValid() || Quantity <= 0)
    {
        return false;
    }

    for (int32 i = 0; i < VaultSlots.Num(); ++i)
    {
        if (VaultSlots[i].ItemGuid == ItemGuid)
        {
            if (VaultSlots[i].StackQuantity < Quantity)
            {
                return false;
            }

            OutWithdrawnSlot = VaultSlots[i];
            OutWithdrawnSlot.StackQuantity = Quantity;

            VaultSlots[i].StackQuantity -= Quantity;
            if (VaultSlots[i].StackQuantity == 0)
            {
                VaultSlots.RemoveAt(i);
            }

            OnBankWithdraw.Broadcast(ItemGuid, Quantity);
            return true;
        }
    }

    return false;
}

void UOpenWorldBankingSubsystem::ExpandVaultCapacity(int32 AdditionalSlots)
{
    if (AdditionalSlots > 0)
    {
        MaxVaultCapacity += AdditionalSlots;
    }
}

bool UOpenWorldBankingSubsystem::FindVaultSlot(const FGuid& ItemGuid, FBankStorageSlot& OutSlot) const
{
    for (const FBankStorageSlot& Slot : VaultSlots)
    {
        if (Slot.ItemGuid == ItemGuid)
        {
            OutSlot = Slot;
            return true;
        }
    }
    return false;
}
