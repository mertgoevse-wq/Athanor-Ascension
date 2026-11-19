// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "OpenWorld/OpenWorldStreamingTypes.h"

/**
 * Pure C++ spatial and predictive streaming calculation library.
 */
class LABCRAFT_API FOpenWorldStreamingMath
{
public:
    /**
     * Calculates predictive streaming distance based on velocity and lookahead time.
     * Formula: clamp(BaseDistance + Speed * PreloadTimeSeconds, MinDistance, MaxDistance)
     */
    static float CalculateStreamingDistance(const FOpenWorldStreamingTuning& Tuning, float SpeedMetersPerSec);

    /**
     * Checks if a target location falls within a 2D/3D directional sector cone.
     */
    static bool IsPositionInSector(
        const FVector& SourceLocation,
        const FVector& SourceForward,
        float SectorAngleDegrees,
        float MaxDistance,
        const FVector& TargetLocation);

    /**
     * Resolves default tuning configuration for a given streaming profile.
     */
    static FOpenWorldStreamingTuning GetTuningForProfile(EOpenWorldStreamingProfile Profile);

    /**
     * Returns canonical Data Layer FName for a metropolitan content hub.
     */
    static FName GetHubDataLayerName(EOpenWorldDistrictHub Hub);

    /**
     * Returns the parent canonical region governing a content hub.
     */
    static EOpenWorldCanonicalRegion GetParentRegionForHub(EOpenWorldDistrictHub Hub);

    /**
     * Returns user-facing display string for a canonical region.
     */
    static FString GetRegionDisplayName(EOpenWorldCanonicalRegion Region);
};
