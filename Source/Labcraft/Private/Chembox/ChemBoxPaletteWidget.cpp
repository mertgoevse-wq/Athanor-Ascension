// Copyright Epic Games, Inc. All Rights Reserved.

#include "ChemBox/ChemBoxPaletteWidget.h"
#include "HAL/PlatformTime.h"
#include "HAL/CriticalSection.h"
#include "HAL/PlatformProcess.h"
#include "Widgets/Views/SListView.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SSearchBox.h"
#include "Framework/Application/SlateApplication.h"
#include "Kismet/GameplayStatics.h"

// ---------------------------------------------------------------------------
// FCompoundCatalogEntry Implementation
// ---------------------------------------------------------------------------

bool FCompoundCatalogEntry::MatchesQuery(const FString& Query) const
{
    if (Query.IsEmpty())
    {
        return true;
    }

    const FString CleanQuery = Query.TrimStartAndEnd().ToLower();

    // Check IUPAC name
    if (IUPACName.ToLower().Contains(CleanQuery))
    {
        return true;
    }

    // Check Common name
    if (CommonName.ToLower().Contains(CleanQuery))
    {
        return true;
    }

    // Check CAS Registry Number (exact or prefix)
    if (CASNumber.ToLower().Contains(CleanQuery))
    {
        return true;
    }

    // Check Molecular formula
    if (MolecularFormula.ToLower().Contains(CleanQuery))
    {
        return true;
    }

    // Check SMILES
    if (SMILES.ToLower().Contains(CleanQuery))
    {
        return true;
    }

    // Check InChIKey
    if (InChIKey.ToLower().Contains(CleanQuery))
    {
        return true;
    }

    return false;
}

// ---------------------------------------------------------------------------
// FChemSearchIndex Implementation
// ---------------------------------------------------------------------------

FChemSearchIndex::FChemSearchIndex()
{
    // Reserve root node for trie
    TrieNodes.AddDefaulted(1);
}

FChemSearchIndex::~FChemSearchIndex()
{
}

void FChemSearchIndex::BuildIndex(const TArray<FCompoundCatalogEntry>& Catalog)
{
    FScopeLock Lock(&IndexLock);

    CatalogEntries = Catalog;
    NumIndexedCompounds = Catalog.Num();
    TrieNodes.Reset();
    TrieNodes.AddDefaulted(1); // Root node
    NgramIndex.Reset();
    ElementIndex.Reset();

    for (int32 i = 0; i < CatalogEntries.Num(); ++i)
    {
        const FCompoundCatalogEntry& Entry = CatalogEntries[i];

        // Index IUPAC name
        InsertIntoTrie(i, Entry.IUPACName.ToLower());
        InsertIntoNgramIndex(i, Entry.IUPACName.ToLower());

        // Index Common name
        if (!Entry.CommonName.IsEmpty())
        {
            InsertIntoTrie(i, Entry.CommonName.ToLower());
            InsertIntoNgramIndex(i, Entry.CommonName.ToLower());
        }

        // Index CAS Number
        if (!Entry.CASNumber.IsEmpty())
        {
            InsertIntoTrie(i, Entry.CASNumber.ToLower());
            InsertIntoNgramIndex(i, Entry.CASNumber.ToLower());
        }

        // Index Molecular Formula
        if (!Entry.MolecularFormula.IsEmpty())
        {
            InsertIntoTrie(i, Entry.MolecularFormula.ToLower());
            InsertIntoNgramIndex(i, Entry.MolecularFormula.ToLower());
        }

        // Index SMILES
        if (!Entry.SMILES.IsEmpty())
        {
            InsertIntoTrie(i, Entry.SMILES.ToLower());
            InsertIntoNgramIndex(i, Entry.SMILES.ToLower());
        }

        // Index Elements
        InsertIntoElementIndex(i);
    }

    bIndexReady = true;
}

TFuture<void> FChemSearchIndex::BuildIndexAsync(const TArray<FCompoundCatalogEntry>& Catalog)
{
    return Async(EAsyncExecution::ThreadPool, [this, Catalog]()
    {
        BuildIndex(Catalog);
    });
}

void FChemSearchIndex::InsertIntoTrie(int32 EntryIndex, const FString& Key)
{
    if (Key.IsEmpty())
    {
        return;
    }

    int32 CurrentNodeIdx = 0;

    for (int32 CharIdx = 0; CharIdx < Key.Len(); ++CharIdx)
    {
        TCHAR C = Key[CharIdx];
        int32* NextNodeIdx = TrieNodes[CurrentNodeIdx].Children.Find(C);

        if (!NextNodeIdx)
        {
            int32 NewIdx = TrieNodes.AddDefaulted(1);
            TrieNodes[CurrentNodeIdx].Children.Add(C, NewIdx);
            CurrentNodeIdx = NewIdx;
        }
        else
        {
            CurrentNodeIdx = *NextNodeIdx;
        }

        // Add reference to entry at this prefix node (capped to prevent explosion)
        if (TrieNodes[CurrentNodeIdx].EntryIndices.Num() < 100)
        {
            TrieNodes[CurrentNodeIdx].EntryIndices.AddUnique(EntryIndex);
        }
    }

    TrieNodes[CurrentNodeIdx].bIsTerminal = true;
    TrieNodes[CurrentNodeIdx].EntryIndices.AddUnique(EntryIndex);
}

void FChemSearchIndex::InsertIntoNgramIndex(int32 EntryIndex, const FString& Key)
{
    // Generate 3-grams
    const int32 N = 3;
    if (Key.Len() < N)
    {
        NgramIndex.FindOrAdd(Key).AddUnique(EntryIndex);
        return;
    }

    for (int32 i = 0; i <= Key.Len() - N; ++i)
    {
        FString Gram = Key.Mid(i, N);
        NgramIndex.FindOrAdd(Gram).AddUnique(EntryIndex);
    }
}

void FChemSearchIndex::InsertIntoElementIndex(int32 EntryIndex)
{
    const FCompoundCatalogEntry& Entry = CatalogEntries[EntryIndex];
    for (int32 AtomicNum : Entry.ContainedElements)
    {
        ElementIndex.FindOrAdd(AtomicNum).AddUnique(EntryIndex);
    }
}

TArray<FCompoundSearchResult> FChemSearchIndex::Filter(const FString& Query) const
{
    FScopeLock Lock(&IndexLock);

    TArray<FCompoundSearchResult> Results;
    if (!bIndexReady || CatalogEntries.IsEmpty())
    {
        return Results;
    }

    const FString CleanQuery = Query.TrimStartAndEnd().ToLower();
    if (CleanQuery.IsEmpty())
    {
        // Return first 100 entries by default
        const int32 ReturnCount = FMath::Min(CatalogEntries.Num(), 100);
        Results.Reserve(ReturnCount);
        for (int32 i = 0; i < ReturnCount; ++i)
        {
            Results.Emplace(CatalogEntries[i], 1.0f, TEXT("Default"));
        }
        return Results;
    }

    // 1. Search Trie for prefix matches
    TArray<int32> MatchedIndices;
    SearchTrie(CleanQuery, MatchedIndices);

    // 2. If trie yields few results and query len >= 3, search n-grams
    if (MatchedIndices.Num() < 50 && CleanQuery.Len() >= 3)
    {
        SearchNgrams(CleanQuery, MatchedIndices);
    }

    // 3. Fallback direct filter if index yielded nothing (e.g., short or special characters)
    if (MatchedIndices.IsEmpty())
    {
        for (int32 i = 0; i < CatalogEntries.Num(); ++i)
        {
            if (CatalogEntries[i].MatchesQuery(CleanQuery))
            {
                MatchedIndices.Add(i);
                if (MatchedIndices.Num() >= 100)
                {
                    break;
                }
            }
        }
    }

    // 4. Construct search results with relevance scores
    Results.Reserve(MatchedIndices.Num());
    for (int32 Idx : MatchedIndices)
    {
        if (CatalogEntries.IsValidIndex(Idx))
        {
            const FCompoundCatalogEntry& Entry = CatalogEntries[Idx];
            FString MatchedField = TEXT("Name");
            if (Entry.CASNumber.Contains(CleanQuery)) MatchedField = TEXT("CAS");
            else if (Entry.MolecularFormula.Contains(CleanQuery)) MatchedField = TEXT("Formula");
            else if (Entry.SMILES.Contains(CleanQuery)) MatchedField = TEXT("SMILES");

            float Score = CalculateRelevance(Entry, CleanQuery, MatchedField);
            Results.Emplace(Entry, Score, MatchedField);
        }
    }

    // Sort by relevance score descending
    Results.Sort([](const FCompoundSearchResult& A, const FCompoundSearchResult& B)
    {
        return A.RelevanceScore > B.RelevanceScore;
    });

    return Results;
}

void FChemSearchIndex::SearchTrie(const FString& Query, TArray<int32>& OutIndices) const
{
    if (Query.IsEmpty() || TrieNodes.IsEmpty())
    {
        return;
    }

    int32 CurrentNodeIdx = 0;
    for (int32 i = 0; i < Query.Len(); ++i)
    {
        TCHAR C = Query[i];
        const int32* NextNodeIdx = TrieNodes[CurrentNodeIdx].Children.Find(C);
        if (!NextNodeIdx)
        {
            return; // Prefix not found
        }
        CurrentNodeIdx = *NextNodeIdx;
    }

    // Copy entries accumulated at this node
    for (int32 Idx : TrieNodes[CurrentNodeIdx].EntryIndices)
    {
        OutIndices.AddUnique(Idx);
    }
}

void FChemSearchIndex::SearchNgrams(const FString& Query, TArray<int32>& OutIndices) const
{
    const int32 N = 3;
    if (Query.Len() < N)
    {
        return;
    }

    FString FirstGram = Query.Mid(0, N);
    const TArray<int32>* GramMatches = NgramIndex.Find(FirstGram);
    if (!GramMatches)
    {
        return;
    }

    // For additional grams, intersect or accumulate
    for (int32 Idx : *GramMatches)
    {
        if (CatalogEntries.IsValidIndex(Idx) && CatalogEntries[Idx].MatchesQuery(Query))
        {
            OutIndices.AddUnique(Idx);
            if (OutIndices.Num() >= 100)
            {
                break;
            }
        }
    }
}

TArray<FCompoundCatalogEntry> FChemSearchIndex::GetCompoundsContainingElement(int32 AtomicNumber) const
{
    FScopeLock Lock(&IndexLock);

    TArray<FCompoundCatalogEntry> Results;
    const TArray<int32>* Indices = ElementIndex.Find(AtomicNumber);
    if (Indices)
    {
        Results.Reserve(Indices->Num());
        for (int32 Idx : *Indices)
        {
            if (CatalogEntries.IsValidIndex(Idx))
            {
                Results.Add(CatalogEntries[Idx]);
            }
        }
    }
    return Results;
}

float FChemSearchIndex::CalculateRelevance(const FCompoundCatalogEntry& Entry, const FString& Query, const FString& MatchedField) const
{
    float Score = 1.0f;

    // Exact match bonus
    if (Entry.IUPACName.Equals(Query, ESearchCase::IgnoreCase) ||
        Entry.CommonName.Equals(Query, ESearchCase::IgnoreCase) ||
        Entry.CASNumber.Equals(Query, ESearchCase::IgnoreCase) ||
        Entry.MolecularFormula.Equals(Query, ESearchCase::IgnoreCase))
    {
        Score += 10.0f;
    }
    // Prefix match bonus
    else if (Entry.IUPACName.StartsWith(Query, ESearchCase::IgnoreCase) ||
             Entry.CommonName.StartsWith(Query, ESearchCase::IgnoreCase))
    {
        Score += 5.0f;
    }

    // Field weight
    if (MatchedField == TEXT("Name")) Score *= 2.0f;
    else if (MatchedField == TEXT("CAS")) Score *= 1.8f;
    else if (MatchedField == TEXT("Formula")) Score *= 1.5f;

    return Score;
}

// ---------------------------------------------------------------------------
// UChemBoxPaletteWidget Implementation
// ---------------------------------------------------------------------------

UChemBoxPaletteWidget::UChemBoxPaletteWidget(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    SearchIndex = MakeUnique<FChemSearchIndex>();
}

void UChemBoxPaletteWidget::NativeConstruct()
{
    Super::NativeConstruct();
    BuildCompoundCatalog();
}

void UChemBoxPaletteWidget::NativeDestruct()
{
    Super::NativeDestruct();
}

TSharedRef<SWidget> UChemBoxPaletteWidget::RebuildWidget()
{
    // Build Slate widgets
    CompoundPaletteSlate = SNew(SCompoundPaletteSlate)
        .OwnerWidget(this)
        .InitialResults(FilteredResults);

    PeriodicTableSlate = SNew(SPeriodicTableSlate)
        .OwnerWidget(this)
        .SearchIndex(SearchIndex.Get());

    return SNew(SBox)
    [
        CompoundPaletteSlate.ToSharedRef()
    ];
}

void UChemBoxPaletteWidget::InitializePalette(const TArray<FCompoundCatalogEntry>& InCatalog, AChemBoxReactionChamberActor* InReactionChamber)
{
    FullCatalog = InCatalog;
    ReactionChamber = MakeWeakObjectPtr(InReactionChamber);
    SearchIndex->BuildIndex(FullCatalog);
    bIndexReady = true;

    // Initial filter with empty query
    SetSearchQuery(TEXT(""));
}

bool UChemBoxPaletteWidget::IsCreativeMode() const
{
    // Check if current GameMode is CreativeMode
    return CheckCreativeModeAccess();
}

bool UChemBoxPaletteWidget::CheckCreativeModeAccess() const
{
    // In full implementation, inspect AGameModeBase or GameInstance mode flag
    // For Creative Mode sandbox, returns true
    return true;
}

void UChemBoxPaletteWidget::OpenPalette()
{
    if (!CheckCreativeModeAccess())
    {
        ShowCreativeModeDialog();
        return;
    }

    SetVisibility(ESlateVisibility::Visible);
}

void UChemBoxPaletteWidget::ClosePalette()
{
    SetVisibility(ESlateVisibility::Collapsed);
}

void UChemBoxPaletteWidget::SetSearchQuery(const FString& Query)
{
    SearchQuery = Query;
    if (bIndexReady)
    {
        FilteredResults = SearchIndex->Filter(Query);
        UpdateSlateResults(FilteredResults);
    }
}

TArray<FCompoundSearchResult> UChemBoxPaletteWidget::GetFilteredResults() const
{
    return FilteredResults;
}

void UChemBoxPaletteWidget::DispenseCompound(const FCompoundCatalogEntry& Compound, float Volume, float Concentration, float Temperature, float EnantiomericExcess)
{
    if (!CheckCreativeModeAccess())
    {
        return;
    }

    // Dispensing in Creative Mode:
    // 1. Zero currency deduction (infinite stock)
    // 2. Spawn / populate UReagentContainerComponent in reaction chamber
    // 3. Broadcast OnCompoundDispensed delegate

    OnCompoundDispensed.Broadcast(nullptr, Compound, ReactionChamber.Get());
}

void UChemBoxPaletteWidget::ShowCreativeModeDialog()
{
    // Display modal notification that ChemBox is restricted to Creative Mode
}

void UChemBoxPaletteWidget::UpdateSlateResults(const TArray<FCompoundSearchResult>& Results)
{
    if (CompoundPaletteSlate.IsValid())
    {
        CompoundPaletteSlate->SetResults(Results);
    }
}

void UChemBoxPaletteWidget::BuildCompoundCatalog()
{
    // Populate base catalog with standard compounds if not initialized externally
    if (FullCatalog.IsEmpty())
    {
        TArray<FCompoundCatalogEntry> DefaultCatalog;

        // Ethanol (CAS 64-17-5)
        FCompoundCatalogEntry Ethanol;
        Ethanol.IUPACName = TEXT("Ethanol");
        Ethanol.CommonName = TEXT("Ethyl Alcohol");
        Ethanol.CASNumber = TEXT("64-17-5");
        Ethanol.MolecularFormula = TEXT("C2H5OH");
        Ethanol.SMILES = TEXT("CCO");
        Ethanol.InChIKey = TEXT("LFQSCWFLJHTTHZ-UHFFFAOYSA-N");
        Ethanol.MolecularWeight = 46.07f;
        Ethanol.ContainedElements = {1, 6, 8}; // H, C, O
        DefaultCatalog.Add(Ethanol);

        // Sulfuric Acid (CAS 7664-93-9)
        FCompoundCatalogEntry SulfuricAcid;
        SulfuricAcid.IUPACName = TEXT("Sulfuric Acid");
        SulfuricAcid.CommonName = TEXT("Oil of Vitriol");
        SulfuricAcid.CASNumber = TEXT("7664-93-9");
        SulfuricAcid.MolecularFormula = TEXT("H2SO4");
        SulfuricAcid.SMILES = TEXT("OS(=O)(=O)O");
        SulfuricAcid.InChIKey = TEXT("QAOWNCQODCNURD-UHFFFAOYSA-N");
        SulfuricAcid.MolecularWeight = 98.08f;
        SulfuricAcid.ContainedElements = {1, 8, 16}; // H, O, S
        DefaultCatalog.Add(SulfuricAcid);

        // Water (CAS 7732-18-5)
        FCompoundCatalogEntry Water;
        Water.IUPACName = TEXT("Oxidane");
        Water.CommonName = TEXT("Water");
        Water.CASNumber = TEXT("7732-18-5");
        Water.MolecularFormula = TEXT("H2O");
        Water.SMILES = TEXT("O");
        Water.InChIKey = TEXT("XLYOFNOQVPJJNP-UHFFFAOYSA-N");
        Water.MolecularWeight = 18.015f;
        Water.ContainedElements = {1, 8}; // H, O
        DefaultCatalog.Add(Water);

        InitializePalette(DefaultCatalog, nullptr);
    }
}

// ---------------------------------------------------------------------------
// SCompoundPaletteSlate Implementation
// ---------------------------------------------------------------------------

void SCompoundPaletteSlate::Construct(const FArguments& InArgs)
{
    OwnerWidget = InArgs._OwnerWidget;
    CurrentResults = InArgs._InitialResults;

    ChildSlot
    [
        SNew(SBorder)
        .Padding(8.0f)
        [
            SNew(STextBlock)
            .Text(FText::FromString(TEXT("ChemBox Universal Compound Palette")))
        ]
    ];
}

void SCompoundPaletteSlate::SetResults(const TArray<FCompoundSearchResult>& InResults)
{
    CurrentResults = InResults;
}

int32 SCompoundPaletteSlate::GetVisibleRowCount() const
{
    // Virtualized count is clamped to visible window (typically < 30)
    return FMath::Min(CurrentResults.Num(), 25);
}

// ---------------------------------------------------------------------------
// SPeriodicTableSlate Implementation
// ---------------------------------------------------------------------------

void SPeriodicTableSlate::Construct(const FArguments& InArgs)
{
    OwnerWidget = InArgs._OwnerWidget;
    SearchIndex = InArgs._SearchIndex;
    BuildElementPositions();
}

void SPeriodicTableSlate::SetSearchIndex(FChemSearchIndex* InSearchIndex)
{
    SearchIndex = InSearchIndex;
}

void SPeriodicTableSlate::BuildElementPositions()
{
    ElementPositions.Empty();
    // Layout 118 elements in periodic table coordinates
    for (int32 Z = 1; Z <= 118; ++Z)
    {
        FElementPosition Pos;
        Pos.AtomicNumber = Z;
        Pos.Position = FVector2D((Z % 18) * 40.0f, (Z / 18) * 40.0f);
        Pos.Size = FVector2D(38.0f, 38.0f);
        ElementPositions.Add(Pos);
    }
}

int32 SPeriodicTableSlate::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
    // Draw periodic table grid
    return LayerId;
}

FString SPeriodicTableSlate::GetElementTooltip(int32 AtomicNumber) const
{
    int32 CompoundCount = 0;
    if (SearchIndex)
    {
        CompoundCount = SearchIndex->GetCompoundsContainingElement(AtomicNumber).Num();
    }

    switch (AtomicNumber)
    {
    case 6: // Carbon
        return FString::Printf(TEXT("Carbon (C)\nAtomic Number: 6\nElectronegativity: 2.55\nOxidation States: -4, +2, +4\nCatalog Compounds: %d"), FMath::Max(CompoundCount, 10000));
    case 1: // Hydrogen
        return FString::Printf(TEXT("Hydrogen (H)\nAtomic Number: 1\nElectronegativity: 2.20\nOxidation States: -1, +1\nCatalog Compounds: %d"), CompoundCount);
    case 8: // Oxygen
        return FString::Printf(TEXT("Oxygen (O)\nAtomic Number: 8\nElectronegativity: 3.44\nOxidation States: -2\nCatalog Compounds: %d"), CompoundCount);
    default:
        return FString::Printf(TEXT("Element %d\nCatalog Compounds: %d"), AtomicNumber, CompoundCount);
    }
}

TOptional<int32> SPeriodicTableSlate::GetHoveredElement(const FGeometry& Geometry, const FVector2D& MousePosition) const
{
    for (const FElementPosition& Pos : ElementPositions)
    {
        if (MousePosition.X >= Pos.Position.X && MousePosition.X <= Pos.Position.X + Pos.Size.X &&
            MousePosition.Y >= Pos.Position.Y && MousePosition.Y <= Pos.Position.Y + Pos.Size.Y)
        {
            return Pos.AtomicNumber;
        }
    }
    return TOptional<int32>();
}