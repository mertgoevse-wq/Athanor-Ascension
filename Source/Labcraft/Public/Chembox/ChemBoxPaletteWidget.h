// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Containers/Array.h"
#include "Containers/Map.h"
#include "Containers/UnrealString.h"
#include "Templates/SharedPointer.h"
#include "Templates/UniquePtr.h"
#include "Misc/Optional.h"
#include "Async/Async.h"
#include "Async/Future.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Views/SListView.h"
#include "Widgets/Views/STableRow.h"
#include "Widgets/Views/STableViewBase.h"
#include "Layout/Geometry.h"
#include "Styling/SlateColor.h"
#include "Styling/SlateTypes.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/SWidget.h"
#include "ChemBoxPaletteWidget.generated.h"

// Forward declarations
class SCompoundPaletteSlate;
class SPeriodicTableSlate;
struct FCompoundCatalogEntry;
class FChemSearchIndex;
class UReagentContainerComponent;
class AChemBoxReactionChamberActor;

/**
 * Compound catalog entry representing a single chemical compound in the sandbox palette.
 * Contains all searchable identifiers and dispensing parameters.
 */
USTRUCT(BlueprintType)
struct FCompoundCatalogEntry
{
    GENERATED_BODY()

    /** IUPAC systematic name */
    UPROPERTY(BlueprintReadWrite, Category = "ChemBox")
    FString IUPACName;

    /** Common/trivial name */
    UPROPERTY(BlueprintReadWrite, Category = "ChemBox")
    FString CommonName;

    /** SMILES notation */
    UPROPERTY(BlueprintReadWrite, Category = "ChemBox")
    FString SMILES;

    /** InChIKey (27 chars) */
    UPROPERTY(BlueprintReadWrite, Category = "ChemBox")
    FString InChIKey;

    /** CAS Registry Number */
    UPROPERTY(BlueprintReadWrite, Category = "ChemBox")
    FString CASNumber;

    /** Molecular formula (e.g., C2H5OH) */
    UPROPERTY(BlueprintReadWrite, Category = "ChemBox")
    FString MolecularFormula;

    /** Molecular weight (g/mol) */
    UPROPERTY(BlueprintReadWrite, Category = "ChemBox")
    float MolecularWeight = 0.0f;

    /** Default concentration for dispensing (mol/L) */
    UPROPERTY(BlueprintReadWrite, Category = "ChemBox")
    float DefaultConcentration = 1.0f;

    /** Default temperature for dispensing (K) */
    UPROPERTY(BlueprintReadWrite, Category = "ChemBox")
    float DefaultTemperature = 298.15f;

    /** Elements contained in this compound (atomic numbers) */
    UPROPERTY(BlueprintReadWrite, Category = "ChemBox")
    TArray<int32> ContainedElements;

    /** Whether this compound is available in Creative Mode (always true for sandbox) */
    UPROPERTY(BlueprintReadWrite, Category = "ChemBox")
    bool bAvailableInCreativeMode = true;

    FCompoundCatalogEntry() = default;

    /** Check if this entry matches a search query across all searchable fields */
    bool MatchesQuery(const FString& Query) const;
};

/**
 * Search result containing a compound entry and its relevance score.
 */
USTRUCT(BlueprintType)
struct FCompoundSearchResult
{
    GENERATED_BODY()

    /** The matched compound entry */
    UPROPERTY(BlueprintReadWrite, Category = "ChemBox")
    FCompoundCatalogEntry Entry;

    /** Relevance score (higher = more relevant) */
    UPROPERTY(BlueprintReadWrite, Category = "ChemBox")
    float RelevanceScore = 0.0f;

    /** Which field matched the query */
    UPROPERTY(BlueprintReadWrite, Category = "ChemBox")
    FString MatchedField;

    FCompoundSearchResult() = default;
    FCompoundSearchResult(const FCompoundCatalogEntry& InEntry, float InScore, const FString& InField)
        : Entry(InEntry), RelevanceScore(InScore), MatchedField(InField) {}
};

/**
 * High-performance search index for 50,000+ chemical compounds.
 * Uses compressed prefix trie + n-gram inverted index for sub-millisecond lookups.
 * Built asynchronously on GameInstance initialization.
 */
class FChemSearchIndex
{
public:
    FChemSearchIndex();
    ~FChemSearchIndex();

    /** Initialize the index with the full compound catalog (called on GameInstance init) */
    void BuildIndex(const TArray<FCompoundCatalogEntry>& Catalog);

    /** Async index build for large catalogs */
    TFuture<void> BuildIndexAsync(const TArray<FCompoundCatalogEntry>& Catalog);

    /** Filter catalog by query string - returns results in < 1ms */
    TArray<FCompoundSearchResult> Filter(const FString& Query) const;

    /** Get all compounds containing a specific element (for periodic table tooltips) */
    TArray<FCompoundCatalogEntry> GetCompoundsContainingElement(int32 AtomicNumber) const;

    /** Get total number of indexed compounds */
    int32 GetNumIndexedCompounds() const { return NumIndexedCompounds; }

    /** Check if index is ready for queries */
    bool IsReady() const { return bIndexReady; }

private:
    /** Compressed prefix trie node */
    struct FTrieNode
    {
        TMap<TCHAR, int32> Children;  // char -> node index
        TArray<int32> EntryIndices;   // indices into CatalogEntries
        bool bIsTerminal = false;
    };

    /** N-gram inverted index: n-gram -> entry indices */
    using FNgramIndex = TMap<FString, TArray<int32>>;

    /** Element to compound index: atomic number -> entry indices */
    using FElementIndex = TMap<int32, TArray<int32>>;

    TArray<FCompoundCatalogEntry> CatalogEntries;
    TArray<FTrieNode> TrieNodes;
    FNgramIndex NgramIndex;
    FElementIndex ElementIndex;
    int32 NumIndexedCompounds = 0;
    bool bIndexReady = false;
    mutable FCriticalSection IndexLock;

    /** Insert entry into prefix trie */
    void InsertIntoTrie(int32 EntryIndex, const FString& Key);

    /** Insert entry into n-gram index (trigrams) */
    void InsertIntoNgramIndex(int32 EntryIndex, const FString& Key);

    /** Insert entry into element index */
    void InsertIntoElementIndex(int32 EntryIndex);

    /** Search trie for prefix matches */
    void SearchTrie(const FString& Query, TArray<int32>& OutIndices) const;

    /** Search n-gram index for substring matches */
    void SearchNgrams(const FString& Query, TArray<int32>& OutIndices) const;

    /** Calculate relevance score for a match */
    float CalculateRelevance(const FCompoundCatalogEntry& Entry, const FString& Query, const FString& MatchedField) const;
};

/**
 * Delegate for compound dispensing events
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnCompoundDispensed, UReagentContainerComponent*, Container, const FCompoundCatalogEntry&, Compound, AChemBoxReactionChamberActor*, Chamber);

/**
 * Main ChemBox Palette Widget - UMG wrapper for Slate compound palette.
 * Provides sub-millisecond search across 50,000+ compounds with virtualized rendering.
 * Includes 3D interactive periodic table with element tooltips.
 * Only accessible in Creative Mode.
 */
UCLASS()
class LABCRAFT_API UChemBoxPaletteWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    UChemBoxPaletteWidget(const FObjectInitializer& ObjectInitializer);

    /** Initialize the widget with compound catalog and reaction chamber reference */
    UFUNCTION(BlueprintCallable, Category = "ChemBox|Palette")
    void InitializePalette(const TArray<FCompoundCatalogEntry>& InCatalog, AChemBoxReactionChamberActor* InReactionChamber);

    /** Open the palette (checks Creative Mode gate) */
    UFUNCTION(BlueprintCallable, Category = "ChemBox|Palette")
    void OpenPalette();

    /** Close the palette */
    UFUNCTION(BlueprintCallable, Category = "ChemBox|Palette")
    void ClosePalette();

    /** Set search query and filter results */
    UFUNCTION(BlueprintCallable, Category = "ChemBox|Palette")
    void SetSearchQuery(const FString& Query);

    /** Get current filtered results for UI binding */
    UFUNCTION(BlueprintCallable, Category = "ChemBox|Palette")
    TArray<FCompoundSearchResult> GetFilteredResults() const;

    /** Dispense selected compound into reaction chamber */
    UFUNCTION(BlueprintCallable, Category = "ChemBox|Palette")
    void DispenseCompound(const FCompoundCatalogEntry& Compound, float Volume, float Concentration, float Temperature, float EnantiomericExcess);

    /** Check if widget is in Creative Mode */
    UFUNCTION(BlueprintPure, Category = "ChemBox|Palette")
    bool IsCreativeMode() const;

    /** Broadcast when a compound is successfully dispensed */
    UPROPERTY(BlueprintAssignable, Category = "ChemBox|Palette")
    FOnCompoundDispensed OnCompoundDispensed;

    /** Current search query text */
    UPROPERTY(BlueprintReadWrite, Category = "ChemBox|Palette")
    FString SearchQuery;

    /** Currently selected compound index in filtered results */
    UPROPERTY(BlueprintReadWrite, Category = "ChemBox|Palette")
    int32 SelectedIndex = -1;

    /** Dispensing parameters */
    UPROPERTY(BlueprintReadWrite, Category = "ChemBox|Palette|Dispensing")
    float DispenseVolume = 100.0f;  // mL

    UPROPERTY(BlueprintReadWrite, Category = "ChemBox|Palette|Dispensing")
    float DispenseConcentration = 1.0f;  // mol/L

    UPROPERTY(BlueprintReadWrite, Category = "ChemBox|Palette|Dispensing")
    float DispenseTemperature = 298.15f;  // K

    UPROPERTY(BlueprintReadWrite, Category = "ChemBox|Palette|Dispensing")
    float DispenseEnantiomericExcess = 0.0f;  // 0.0 - 1.0

protected:
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;
    virtual TSharedRef<SWidget> RebuildWidget() override;

private:
    /** Build the compound catalog from data assets / config */
    void BuildCompoundCatalog();

    /** Filter results asynchronously */
    void FilterResultsAsync(const FString& Query);

    /** Update the Slate widget's filtered results */
    void UpdateSlateResults(const TArray<FCompoundSearchResult>& Results);

    /** Show Creative Mode restriction dialog */
    void ShowCreativeModeDialog();

    /** Search index for fast filtering */
    TUniquePtr<FChemSearchIndex> SearchIndex;

    /** Full compound catalog */
    TArray<FCompoundCatalogEntry> FullCatalog;

    /** Currently filtered results */
    TArray<FCompoundSearchResult> FilteredResults;

    /** Reference to reaction chamber for dispensing */
    TWeakObjectPtr<AChemBoxReactionChamberActor> ReactionChamber;

    /** Slate compound palette widget */
    TSharedPtr<SCompoundPaletteSlate> CompoundPaletteSlate;

    /** Slate periodic table widget */
    TSharedPtr<SPeriodicTableSlate> PeriodicTableSlate;

    /** Whether index is built and ready */
    bool bIndexReady = false;

    /** Creative Mode gate check */
    bool CheckCreativeModeAccess() const;
};

/**
 * Slate widget for the virtualized compound palette list.
 * Renders only visible rows to maintain < 50 MB memory footprint.
 */
class SCompoundPaletteSlate : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SCompoundPaletteSlate) {}
        SLATE_ARGUMENT(TWeakObjectPtr<UChemBoxPaletteWidget>, OwnerWidget)
        SLATE_ARGUMENT(TArray<FCompoundSearchResult>, InitialResults)
    SLATE_END_ARGS()

    void Construct(const FArguments& InArgs);

    /** Update the displayed results */
    void SetResults(const TArray<FCompoundSearchResult>& InResults);

    /** Get currently visible row count */
    int32 GetVisibleRowCount() const;

private:
    TWeakObjectPtr<UChemBoxPaletteWidget> OwnerWidget;
    TArray<FCompoundSearchResult> CurrentResults;
    TSharedPtr<SListView<TSharedPtr<FCompoundSearchResult>>> ListView;

    /** Generate row widget for list view */
    TSharedRef<ITableRow> OnGenerateRow(TSharedPtr<FCompoundSearchResult> Item, const TSharedRef<STableViewBase>& OwnerTable);

    /** Get item height for list view */
    float OnGetItemHeight(TSharedPtr<FCompoundSearchResult> Item) const;
};

/**
 * Slate widget for the 3D interactive periodic table.
 * Renders periodic table with hover tooltips showing atomic data.
 */
class SPeriodicTableSlate : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SPeriodicTableSlate) {}
        SLATE_ARGUMENT(TWeakObjectPtr<UChemBoxPaletteWidget>, OwnerWidget)
        SLATE_ARGUMENT(FChemSearchIndex*, SearchIndex)
    SLATE_END_ARGS()

    void Construct(const FArguments& InArgs);

    /** Set the search index for element compound counts */
    void SetSearchIndex(FChemSearchIndex* InSearchIndex);

protected:
    virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

private:
    TWeakObjectPtr<UChemBoxPaletteWidget> OwnerWidget;
    FChemSearchIndex* SearchIndex = nullptr;

    /** Periodic table layout data */
    struct FElementPosition
    {
        int32 AtomicNumber;
        FVector2D Position;
        FVector2D Size;
    };

    TArray<FElementPosition> ElementPositions;

    /** Build element positions for standard periodic table layout */
    void BuildElementPositions();

    /** Get element tooltip data */
    FString GetElementTooltip(int32 AtomicNumber) const;

    /** Check if mouse is over an element */
    TOptional<int32> GetHoveredElement(const FGeometry& Geometry, const FVector2D& MousePosition) const;
};