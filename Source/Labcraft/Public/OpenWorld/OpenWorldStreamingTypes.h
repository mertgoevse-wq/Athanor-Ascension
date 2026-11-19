// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "OpenWorldStreamingTypes.generated.h"

/**
 * 6 Canonical World Regions from GDD open-world.md §1.1.
 */
UENUM(BlueprintType)
enum class EOpenWorldCanonicalRegion : uint8
{
    University_District UMETA(DisplayName = "University District"),
    Industrial_Park     UMETA(DisplayName = "Industrial Park"),
    Underground_Network UMETA(DisplayName = "Underground Network"),
    Research_Campus     UMETA(DisplayName = "Research Campus"),
    Environmental_Zone  UMETA(DisplayName = "Environmental Zone"),
    Cosmetic_Valley     UMETA(DisplayName = "Cosmetic Valley")
};

/**
 * 3 Metropolitan Content Hubs nested within canonical regions (ADR-0009).
 */
UENUM(BlueprintType)
enum class EOpenWorldDistrictHub : uint8
{
    RoyalSanctuary  UMETA(DisplayName = "The Royal Sanctuary & University"),
    ArtisanHarbor   UMETA(DisplayName = "The Artisan Harbor & Guildworks"),
    UndercroftSlums UMETA(DisplayName = "The Undercroft Slums & Alchemical Black Market")
};

/**
 * Streaming source profile selection.
 */
UENUM(BlueprintType)
enum class EOpenWorldStreamingProfile : uint8
{
    OnFoot  UMETA(DisplayName = "On Foot (Spherical Source)"),
    Vehicle UMETA(DisplayName = "Occupied Vehicle (Directional Sector Cone)")
};

/**
 * 5-Point Composite Destination Readiness Bitmask Conditions.
 */
UENUM(BlueprintType, meta = (Bitflags, UseEnumValuesAsMaskValuesInEditor = "true"))
enum class EOpenWorldReadinessFlag : uint8
{
    None                = 0x00 UMETA(Hidden),
    WPCellsActivated    = 0x01 UMETA(DisplayName = "World Partition Cells Activated"),
    SublevelVisible     = 0x02 UMETA(DisplayName = "Interior Sublevel Visible"),
    ChaosCollisionReady = 0x04 UMETA(DisplayName = "Chaos Physics Collision Ready"),
    NavMeshValid        = 0x08 UMETA(DisplayName = "NavMesh Projection Valid"),
    SubsystemsRebound   = 0x10 UMETA(DisplayName = "Subsystem Persistent Proxies Rebound"),
    AllReady            = 0x1F UMETA(DisplayName = "All Conditions Fulfilled")
};
ENUM_CLASS_FLAGS(EOpenWorldReadinessFlag);

/**
 * Configuration tuning for predictive streaming calculations.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FOpenWorldStreamingTuning
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Streaming Tuning")
    float BaseDistance = 300.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Streaming Tuning")
    float MinDistance = 150.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Streaming Tuning")
    float MaxDistance = 600.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Streaming Tuning")
    float PreloadTimeSeconds = 4.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Streaming Tuning")
    float SectorAngleDegrees = 90.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Streaming Tuning")
    float UnloadHysteresisBuffer = 50.0f;

    FOpenWorldStreamingTuning()
        : BaseDistance(300.0f)
        , MinDistance(150.0f)
        , MaxDistance(600.0f)
        , PreloadTimeSeconds(4.0f)
        , SectorAngleDegrees(90.0f)
        , UnloadHysteresisBuffer(50.0f)
    {
    }

    static FOpenWorldStreamingTuning MakeOnFootTuning()
    {
        FOpenWorldStreamingTuning T;
        T.BaseDistance = 300.0f;
        T.MinDistance = 150.0f;
        T.MaxDistance = 600.0f;
        T.PreloadTimeSeconds = 4.0f;
        T.SectorAngleDegrees = 360.0f; // Spherical
        T.UnloadHysteresisBuffer = 50.0f;
        return T;
    }

    static FOpenWorldStreamingTuning MakeVehicleTuning()
    {
        FOpenWorldStreamingTuning T;
        T.BaseDistance = 600.0f;
        T.MinDistance = 300.0f;
        T.MaxDistance = 1500.0f;
        T.PreloadTimeSeconds = 8.0f;
        T.SectorAngleDegrees = 90.0f; // Directional Sector Cone
        T.UnloadHysteresisBuffer = 50.0f;
        return T;
    }
};

/**
 * State record for an active streaming transaction.
 */
USTRUCT(BlueprintType)
struct LABCRAFT_API FOpenWorldTransactionState
{
    GENERATED_BODY()

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Streaming Transaction")
    uint64 GenerationID = 0;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Streaming Transaction")
    uint8 ReadinessMask = 0;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Streaming Transaction")
    bool bIsCommitted = false;

    FOpenWorldTransactionState()
        : GenerationID(0)
        , ReadinessMask(0)
        , bIsCommitted(false)
    {
    }
};
