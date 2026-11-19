// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#include "OpenWorld/OpenWorldStreamingMath.h"

float FOpenWorldStreamingMath::CalculateStreamingDistance(const FOpenWorldStreamingTuning& Tuning, float SpeedMetersPerSec)
{
    const float RawDistance = Tuning.BaseDistance + (SpeedMetersPerSec * Tuning.PreloadTimeSeconds);
    return FMath::Clamp(RawDistance, Tuning.MinDistance, Tuning.MaxDistance);
}

bool FOpenWorldStreamingMath::IsPositionInSector(
    const FVector& SourceLocation,
    const FVector& SourceForward,
    float SectorAngleDegrees,
    float MaxDistance,
    const FVector& TargetLocation)
{
    const FVector ToTarget = TargetLocation - SourceLocation;
    const float Distance = ToTarget.Size();

    // Out of range check
    if (Distance > MaxDistance)
    {
        return false;
    }

    // Positions directly at source are always considered inside
    if (Distance <= KINDA_SMALL_NUMBER)
    {
        return true;
    }

    // Full spherical cone check
    if (SectorAngleDegrees >= 360.0f)
    {
        return true;
    }

    const FVector NormalizedToTarget = ToTarget / Distance;
    const FVector NormalizedForward = SourceForward.GetSafeNormal();

    const float DotProduct = FVector::DotProduct(NormalizedForward, NormalizedToTarget);
    const float HalfAngleRadians = FMath::DegreesToRadians(SectorAngleDegrees * 0.5f);
    const float MinCos = FMath::Cos(HalfAngleRadians);

    return DotProduct >= MinCos;
}

FOpenWorldStreamingTuning FOpenWorldStreamingMath::GetTuningForProfile(EOpenWorldStreamingProfile Profile)
{
    switch (Profile)
    {
    case EOpenWorldStreamingProfile::Vehicle:
        return FOpenWorldStreamingTuning::MakeVehicleTuning();
    case EOpenWorldStreamingProfile::OnFoot:
    default:
        return FOpenWorldStreamingTuning::MakeOnFootTuning();
    }
}

FName FOpenWorldStreamingMath::GetHubDataLayerName(EOpenWorldDistrictHub Hub)
{
    switch (Hub)
    {
    case EOpenWorldDistrictHub::RoyalSanctuary:
        return FName(TEXT("DL_Sanctuary"));
    case EOpenWorldDistrictHub::ArtisanHarbor:
        return FName(TEXT("DL_Harbor"));
    case EOpenWorldDistrictHub::UndercroftSlums:
        return FName(TEXT("DL_Undercroft"));
    default:
        return FName(TEXT("DL_Default"));
    }
}

EOpenWorldCanonicalRegion FOpenWorldStreamingMath::GetParentRegionForHub(EOpenWorldDistrictHub Hub)
{
    switch (Hub)
    {
    case EOpenWorldDistrictHub::RoyalSanctuary:
        return EOpenWorldCanonicalRegion::University_District;
    case EOpenWorldDistrictHub::ArtisanHarbor:
        return EOpenWorldCanonicalRegion::Industrial_Park;
    case EOpenWorldDistrictHub::UndercroftSlums:
        return EOpenWorldCanonicalRegion::Underground_Network;
    default:
        return EOpenWorldCanonicalRegion::University_District;
    }
}

FString FOpenWorldStreamingMath::GetRegionDisplayName(EOpenWorldCanonicalRegion Region)
{
    switch (Region)
    {
    case EOpenWorldCanonicalRegion::University_District:
        return TEXT("University District");
    case EOpenWorldCanonicalRegion::Industrial_Park:
        return TEXT("Industrial Park");
    case EOpenWorldCanonicalRegion::Underground_Network:
        return TEXT("Underground Network");
    case EOpenWorldCanonicalRegion::Research_Campus:
        return TEXT("Research Campus");
    case EOpenWorldCanonicalRegion::Environmental_Zone:
        return TEXT("Environmental Zone");
    case EOpenWorldCanonicalRegion::Cosmetic_Valley:
        return TEXT("Cosmetic Valley");
    default:
        return TEXT("Unknown Region");
    }
}
