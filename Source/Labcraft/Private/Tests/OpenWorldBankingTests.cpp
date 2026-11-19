// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Character/OpenWorldProgressionTypes.h"
#include "Character/OpenWorldBankingSubsystem.h"
#include "Character/BankVaultTerminal.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * Story 005-2 Test 1: Banking deposit and withdrawal mechanics with purity preservation.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FOpenWorldBankingDepositWithdrawTest,
    "Labcraft.OpenWorld.Banking.DepositWithdraw",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FOpenWorldBankingDepositWithdrawTest::RunTest(const FString& Parameters)
{
    UOpenWorldBankingSubsystem* BankingSub = NewObject<UOpenWorldBankingSubsystem>();
    BankingSub->Initialize(FSubsystemCollectionBase());

    ABankVaultTerminal* Terminal = NewObject<ABankVaultTerminal>();
    TestNotNull(TEXT("Bank vault terminal created"), Terminal);

    TestEqual(TEXT("Initial vault empty"), Terminal->GetVaultItemCount(BankingSub), 0);

    // Deposit 10 units of Reagent_Vitriol at 98.5% purity and sealed glassware = true
    FGuid VitriolGuid;
    bool bDeposited = Terminal->TryDeposit(
        TEXT("Reagent_Vitriol"), 10, 98.5f, true, VitriolGuid, BankingSub);

    TestTrue(TEXT("Vitriol deposit succeeded"), bDeposited);
    TestTrue(TEXT("Valid GUID generated"), VitriolGuid.IsValid());
    TestEqual(TEXT("Vault item count is 1"), Terminal->GetVaultItemCount(BankingSub), 1);

    // Withdraw 5 units
    FBankStorageSlot WithdrawnSlot;
    bool bWithdrawn = Terminal->TryWithdraw(VitriolGuid, 5, WithdrawnSlot, BankingSub);

    TestTrue(TEXT("Withdraw succeeded"), bWithdrawn);
    TestEqual(TEXT("Withdrawn quantity is 5"), WithdrawnSlot.StackQuantity, 5);
    TestNearlyEqual(TEXT("Purity preserved at 98.5%"), WithdrawnSlot.PurityPercentage, 98.5f, 0.01f);

    // Check remaining in slot
    FBankStorageSlot RemainingSlot;
    TestTrue(TEXT("Slot still found"), BankingSub->FindVaultSlot(VitriolGuid, RemainingSlot));
    TestEqual(TEXT("Remaining quantity is 5"), RemainingSlot.StackQuantity, 5);

    return true;
}

/**
 * Story 005-2 Test 2: Actor cell unload and reload persistence test.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FOpenWorldBankingCellUnloadPersistenceTest,
    "Labcraft.OpenWorld.Banking.CellUnloadPersistence",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FOpenWorldBankingCellUnloadPersistenceTest::RunTest(const FString& Parameters)
{
    UOpenWorldBankingSubsystem* BankingSub = NewObject<UOpenWorldBankingSubsystem>();
    BankingSub->Initialize(FSubsystemCollectionBase());

    // Terminal 1 exists in cell before unload
    ABankVaultTerminal* Terminal1 = NewObject<ABankVaultTerminal>();
    FGuid GuidA, GuidB, GuidC;

    Terminal1->TryDeposit(TEXT("REAGENT_SULFUR"), 20, 99.0f, false, GuidA, BankingSub);
    Terminal1->TryDeposit(TEXT("REAGENT_MERCURY"), 15, 95.5f, true, GuidB, BankingSub);
    Terminal1->TryDeposit(TEXT("GLASSWARE_RETORT"), 1, 100.0f, true, GuidC, BankingSub);

    TestEqual(TEXT("Terminal 1 sees 3 items"), Terminal1->GetVaultItemCount(BankingSub), 3);

    // Simulate cell unload: Terminal 1 is discarded/marked for destruction
    Terminal1 = nullptr;

    // Simulate cell load: Fresh Terminal 2 spawns in the same district interior
    ABankVaultTerminal* Terminal2 = NewObject<ABankVaultTerminal>();
    TestNotNull(TEXT("Terminal 2 spawned"), Terminal2);

    TestEqual(TEXT("Terminal 2 sees all 3 items intact"), Terminal2->GetVaultItemCount(BankingSub), 3);

    TArray<FBankStorageSlot> Contents = Terminal2->GetVaultContents(BankingSub);
    TestEqual(TEXT("Retrieved 3 vault slots"), Contents.Num(), 3);

    bool bFoundSulfur = false;
    for (const FBankStorageSlot& Slot : Contents)
    {
        if (Slot.ItemId == TEXT("REAGENT_SULFUR"))
        {
            bFoundSulfur = true;
            TestEqual(TEXT("Sulfur quantity intact"), Slot.StackQuantity, 20);
            TestNearlyEqual(TEXT("Sulfur purity intact"), Slot.PurityPercentage, 99.0f, 0.01f);
        }
    }
    TestTrue(TEXT("Sulfur verified in Terminal 2"), bFoundSulfur);

    return true;
}

/**
 * Story 005-2 Test 3: Bank vault capacity limits.
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FOpenWorldBankingCapacityLimitTest,
    "Labcraft.OpenWorld.Banking.CapacityLimit",
    EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FOpenWorldBankingCapacityLimitTest::RunTest(const FString& Parameters)
{
    UOpenWorldBankingSubsystem* BankingSub = NewObject<UOpenWorldBankingSubsystem>();
    BankingSub->Initialize(FSubsystemCollectionBase());

    ABankVaultTerminal* Terminal = NewObject<ABankVaultTerminal>();

    const int32 MaxCap = BankingSub->GetMaxVaultCapacity();
    TestTrue(TEXT("Max capacity is positive"), MaxCap > 0);

    // Fill all slots
    for (int32 i = 0; i < MaxCap; ++i)
    {
        FGuid DummyGuid;
        const FString ItemId = FString::Printf(TEXT("ITEM_SAMPLE_%d"), i);
        bool bOk = Terminal->TryDeposit(ItemId, 1, 90.0f, true, DummyGuid, BankingSub);
        TestTrue(TEXT("Initial fill deposit succeeds"), bOk);
    }

    TestEqual(TEXT("Vault is at max capacity"), Terminal->GetVaultItemCount(BankingSub), MaxCap);
    TestTrue(TEXT("Terminal reports vault is full"), Terminal->IsVaultFull(BankingSub));

    // Attempt to deposit one more distinct item -> Should fail
    FGuid OverflowGuid;
    bool bOverflow = Terminal->TryDeposit(TEXT("ITEM_OVERFLOW"), 1, 90.0f, true, OverflowGuid, BankingSub);
    TestFalse(TEXT("Overflow deposit rejected"), bOverflow);
    TestEqual(TEXT("Vault slot count remains clamped"), Terminal->GetVaultItemCount(BankingSub), MaxCap);

    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
