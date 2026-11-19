// Copyright (c) 2026 Athanor Ascension. All Rights Reserved.

#include "UI/PsychometricRadarWidget.h"

#define LOCTEXT_NAMESPACE "LabcraftRadarUI"

UPsychometricRadarWidget::UPsychometricRadarWidget(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
    , MaxRadiusPixels(150.0f)
    , PolygonFillColor(0.1f, 0.6f, 0.95f, 0.35f)
    , PolygonOutlineColor(0.2f, 0.8f, 1.0f, 1.0f)
    , ReferenceGridColor(0.3f, 0.35f, 0.45f, 0.5f)
{
}

void UPsychometricRadarWidget::BindToRadarComponent(UPsychometricRadarComponent* InRadarComponent)
{
    BoundRadarComponent = InRadarComponent;
}

TArray<FVector2D> UPsychometricRadarWidget::GetPlayerPolygonVertices() const
{
    if (BoundRadarComponent.IsValid())
    {
        return BoundRadarComponent->CalculateRadarPolygonVertices(MaxRadiusPixels);
    }

    // Default neutral polygon if unbound
    TArray<FVector2D> DefaultVertices;
    DefaultVertices.Reserve(8);
    const float AngleStep = 2.0f * PI / 8.0f;
    for (int32 i = 0; i < 8; ++i)
    {
        const float Angle = (static_cast<float>(i) * AngleStep) - (PI / 2.0f);
        const float R = 0.5f * MaxRadiusPixels;
        DefaultVertices.Add(FVector2D(R * FMath::Cos(Angle), R * FMath::Sin(Angle)));
    }
    return DefaultVertices;
}

TArray<FVector2D> UPsychometricRadarWidget::GetReferencePolygonVertices(float RadiusFraction) const
{
    TArray<FVector2D> Vertices;
    Vertices.Reserve(8);
    const float ClampedFraction = FMath::Clamp(RadiusFraction, 0.05f, 1.0f);
    const float R = ClampedFraction * MaxRadiusPixels;
    const float AngleStep = 2.0f * PI / 8.0f;

    for (int32 i = 0; i < 8; ++i)
    {
        const float Angle = (static_cast<float>(i) * AngleStep) - (PI / 2.0f);
        Vertices.Add(FVector2D(R * FMath::Cos(Angle), R * FMath::Sin(Angle)));
    }

    return Vertices;
}

void UPsychometricRadarWidget::GetAxisInfo(int32 AxisIndex, FText& OutAxisName, float& OutScore) const
{
    OutScore = 50.0f;

    if (BoundRadarComponent.IsValid())
    {
        const FPsychometricRadarData& Data = BoundRadarComponent->GetRadarData();
        switch (AxisIndex)
        {
        case 0: OutScore = Data.EmpiricalRigor; break;
        case 1: OutScore = Data.SafetyDiscipline; break;
        case 2: OutScore = Data.IntellectualCuriosity; break;
        case 3: OutScore = Data.SocialDiplomacy; break;
        case 4: OutScore = Data.StressResilience; break;
        case 5: OutScore = Data.PhysicalDexterity; break;
        case 6: OutScore = Data.ClandestineDiscretion; break;
        case 7: OutScore = Data.SpagyricAttunement; break;
        default: break;
        }
    }

    switch (AxisIndex)
    {
    case 0:
        OutAxisName = LOCTEXT("AxisRigor", "Empirical Rigor");
        break;
    case 1:
        OutAxisName = LOCTEXT("AxisSafety", "Safety Discipline");
        break;
    case 2:
        OutAxisName = LOCTEXT("AxisCuriosity", "Intellectual Curiosity");
        break;
    case 3:
        OutAxisName = LOCTEXT("AxisDiplomacy", "Social Diplomacy");
        break;
    case 4:
        OutAxisName = LOCTEXT("AxisResilience", "Stress Resilience");
        break;
    case 5:
        OutAxisName = LOCTEXT("AxisDexterity", "Physical Dexterity");
        break;
    case 6:
        OutAxisName = LOCTEXT("AxisDiscretion", "Clandestine Discretion");
        break;
    case 7:
        OutAxisName = LOCTEXT("AxisSpagyric", "Spagyric Attunement");
        break;
    default:
        OutAxisName = LOCTEXT("AxisUnknown", "Unknown Axis");
        break;
    }
}

FText UPsychometricRadarWidget::GetDominantArchetypeTitle() const
{
    if (!BoundRadarComponent.IsValid())
    {
        return LOCTEXT("ArchetypeNeutral", "Balanced Practitioner");
    }

    const FString ArchetypeName = BoundRadarComponent->GetDominantArchetype();
    return FText::FromString(ArchetypeName);
}

void UPsychometricRadarWidget::GetSpikesAndDeficits(TArray<FString>& OutSpikes, TArray<FString>& OutDeficits) const
{
    if (BoundRadarComponent.IsValid())
    {
        BoundRadarComponent->IdentifySpikesAndDeficits(OutSpikes, OutDeficits);
    }
}

#undef LOCTEXT_NAMESPACE
