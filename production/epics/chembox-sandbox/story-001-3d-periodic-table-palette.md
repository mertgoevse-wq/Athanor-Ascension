# Story 006-1: Interactive 3D Periodic Table & Compound Palette Widget

> **Epic**: [chembox-sandbox](EPIC.md)  
> **Type**: UI  
> **Status**: Complete  
> **Estimate**: 2.0 days  
> **Requirement**: `TR-creative-002`, `TR-creative-003`, `TR-creative-005` (from `design/gdd/creative-mode.md` §3.2, §3.5)  
> **ADR Governing Implementation**: [ADR-0010](../../docs/architecture/adr-0010-chembox-sandbox-and-ai-grounding-architecture.md) (Accepted)  
> **ADR Decision Summary**: Slate-native `UChemBoxPaletteWidget` backed by `FChemSearchIndex` (compressed prefix trie + n-gram inverted index) achieves sub-millisecond filtering across 50,000+ compounds. Virtualized `SListView` prevents GC spikes. 3D periodic table element hover provides atomic data tooltips.  
> **ADR Version**: 2026-11-19  
> **Manifest Version**: 2026-11-19  
> **Control Manifest Rules**: Feature Layer Rules  
> **Engine**: Unreal Engine 5.4.4  
> **Risk**: LOW  
> **Engine Notes**: Non-ticking UMG Slate widget (`PrimaryActorTick.bCanEverTick = false` for any supporting actors). Slate `OnPaint` override for 3D periodic table. Search index built on GameInstance initialization.

---

## Context

Creative Mode demands instantaneous access to the entire chemical catalog without economic or progression gates. Players must be able to search by Name, SMILES, InChIKey, CAS number, or molecular formula and receive results in < 1ms. A standard UMG `UListView` with 50,000+ items causes GC pressure and frame stutters. The solution uses a custom Slate `SCompoundPaletteSlate` with virtualized rendering and a background-thread search index.

The widget includes a 3D interactive periodic table (`SPeriodicTableSlate`) where hovering any element displays atomic number, electronegativity, common oxidation states, and a list of compounds containing that element from the catalog.

---

## Acceptance Criteria

1. **Sub-Millisecond Search**: Typing any substring in the search box filters the 50,000+ catalog and updates the visible list in **< 1 ms** (measured by `FPlatformTime::Cycles64`).
2. **Virtualized List Rendering**: `SListView<TSharedPtr<FCompoundCatalogEntry>>` renders only visible rows; memory footprint of the visible widget tree is **< 50 MB**.
3. **3D Periodic Table Tooltips**: Hovering any element in the periodic table overlay displays a tooltip with atomic number, electronegativity, top 3 oxidation states, and count of catalog compounds containing that element.
4. **Multi-Modal Search**: Search accepts IUPAC Name, Common Name, SMILES, InChIKey, CAS Registry Number, and Molecular Formula (e.g., `C2H5OH`, `64-17-5`, `CCO`).
5. **Instant Dispensing**: Selecting a compound and pressing "Dispense" spawns a `UReagentContainerComponent` with the specified volume, concentration, temperature, and enantiomeric excess in the reaction chamber actor.
6. **Infinite Stock / Zero Cost**: No currency is deducted; dispenser reports `Infinite` stock for all compounds.
7. **Creative Mode Gate**: Widget is only accessible when `GameMode = CreativeMode`; attempting to open in Story Mode displays a modal dialog explaining the restriction.

---

## QA Test Cases

### Test 1: `FCompoundSearchIndexBenchmarkTest` (Automated Unit Test)
- **Given**: `FChemSearchIndex` populated with 50,000+ `FCompoundCatalogEntry` entries.
- **When**: `Filter("ethanol")`, `Filter("64-17-5")`, `Filter("C2H5OH")`, `Filter("CCO")` are executed sequentially.
- **Then**: Each filter operation completes in < 1 ms. Result counts are correct for each query type.

### Test 2: `FCompoundPaletteVirtualizationTest` (Automated Unit Test)
- **Given**: `SCompoundPaletteSlate` constructed with full catalog.
- **When**: Scrolling to index 49,000 via `SListView::RequestListRefresh`.
- **Then**: Only visible row widgets (typically < 30) are allocated. Total widget memory < 50 MB.

### Test 3: `FPeriodicTableElementTooltipTest` (Automated Integration Test)
- **Given**: `SPeriodicTableSlate` with element 6 (Carbon) hover.
- **When**: Mouse enters element 6 bounds.
- **Then**: Tooltip displays atomic number 6, electronegativity 2.55, oxidation states {-4, +2, +4}, and compound count ≥ 10,000.

### Test 4: `FCompoundDispensingZeroCostTest` (Automated Integration Test)
- **Given**: Creative Mode session, `UChemBoxPaletteWidget` open.
- **When**: Selecting "Sulfuric Acid" (CAS 7664-93-9), volume 500 mL, 18 M, 298 K, ee=0, clicking "Dispense".
- **Then**: `UReagentContainerComponent` spawned in chamber with exact parameters. Player currency unchanged. Dispenser reports `Infinite` stock.

---

## Test Evidence

- Automated unit and integration tests passing in headless `-nullrhi` mode (`Source/Labcraft/Private/Tests/ChemBoxPaletteTests.cpp`).
- Retained screenshot of compound palette and 3D periodic table in `production/qa/evidence/story-006-1-palette.png`.

---

## Dependencies

- Depends on: ADR-0010 (Accepted), ADR-0001 (Kinetic Solver for compound data), ADR-0003 (Inventory for dispensing)
- Blocks: Story 006-2 (Reaction chamber needs palette widget for reagent selection)

---

## Implementation Files

- `Source/Labcraft/Public/ChemBox/ChemBoxPaletteWidget.h` & `.cpp` (UMG Slate widget, `FChemSearchIndex`, `SCompoundPaletteSlate`, `SPeriodicTableSlate`)
- `Source/Labcraft/Private/Tests/ChemBoxPaletteTests.cpp` (Automation test suite)