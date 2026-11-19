#include "Character/PsychometricRadarComponent.h"

UPsychometricRadarComponent::UPsychometricRadarComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

void UPsychometricRadarComponent::BeginPlay()
{
    Super::BeginPlay();
}

void UPsychometricRadarComponent::AdjustTrait(FName TraitName, float Delta)
{
    const FString TraitStr = TraitName.ToString().ToLower();

    if (TraitStr == TEXT("empiricalrigor") || TraitStr == TEXT("empirical_rigor"))
    {
        CurrentRadar.EmpiricalRigor = FMath::Clamp(CurrentRadar.EmpiricalRigor + Delta, 0.0f, 100.0f);
    }
    else if (TraitStr == TEXT("safetydiscipline") || TraitStr == TEXT("safety_discipline"))
    {
        CurrentRadar.SafetyDiscipline = FMath::Clamp(CurrentRadar.SafetyDiscipline + Delta, 0.0f, 100.0f);
    }
    else if (TraitStr == TEXT("intellectualcuriosity") || TraitStr == TEXT("intellectual_curiosity"))
    {
        CurrentRadar.IntellectualCuriosity = FMath::Clamp(CurrentRadar.IntellectualCuriosity + Delta, 0.0f, 100.0f);
    }
    else if (TraitStr == TEXT("socialdiplomacy") || TraitStr == TEXT("social_diplomacy"))
    {
        CurrentRadar.SocialDiplomacy = FMath::Clamp(CurrentRadar.SocialDiplomacy + Delta, 0.0f, 100.0f);
    }
    else if (TraitStr == TEXT("stressresilience") || TraitStr == TEXT("stress_resilience"))
    {
        CurrentRadar.StressResilience = FMath::Clamp(CurrentRadar.StressResilience + Delta, 0.0f, 100.0f);
    }
    else if (TraitStr == TEXT("physicaldexterity") || TraitStr == TEXT("physical_dexterity"))
    {
        CurrentRadar.PhysicalDexterity = FMath::Clamp(CurrentRadar.PhysicalDexterity + Delta, 0.0f, 100.0f);
    }
    else if (TraitStr == TEXT("clandestinediscretion") || TraitStr == TEXT("clandestine_discretion"))
    {
        CurrentRadar.ClandestineDiscretion = FMath::Clamp(CurrentRadar.ClandestineDiscretion + Delta, 0.0f, 100.0f);
    }
    else if (TraitStr == TEXT("spagyricattunement") || TraitStr == TEXT("spagyric_attunement"))
    {
        CurrentRadar.SpagyricAttunement = FMath::Clamp(CurrentRadar.SpagyricAttunement + Delta, 0.0f, 100.0f);
    }

    OnRadarProfileShifted.Broadcast(CurrentRadar);
}

TArray<FVector2D> UPsychometricRadarComponent::CalculateRadarPolygonVertices(float MaxRadiusPixels) const
{
    TArray<FVector2D> Vertices;
    Vertices.Reserve(8);

    const float TraitValues[8] = {
        CurrentRadar.EmpiricalRigor,
        CurrentRadar.SafetyDiscipline,
        CurrentRadar.IntellectualCuriosity,
        CurrentRadar.SocialDiplomacy,
        CurrentRadar.StressResilience,
        CurrentRadar.PhysicalDexterity,
        CurrentRadar.ClandestineDiscretion,
        CurrentRadar.SpagyricAttunement
    };

    const float AngleStep = 2.0f * PI / 8.0f; // 45 degrees in radians

    for (int32 i = 0; i < 8; ++i)
    {
        const float Angle = (static_cast<float>(i) * AngleStep) - (PI / 2.0f); // Top-anchored
        const float NormalizedRadius = (TraitValues[i] / 100.0f) * MaxRadiusPixels;
        const float X = NormalizedRadius * FMath::Cos(Angle);
        const float Y = NormalizedRadius * FMath::Sin(Angle);
        Vertices.Add(FVector2D(X, Y));
    }

    return Vertices;
}

FString UPsychometricRadarComponent::ResolveDominantArchetype() const
{
    float MaxVal = -1.0f;
    int32 MaxIndex = 0;

    const float TraitValues[8] = {
        CurrentRadar.EmpiricalRigor,
        CurrentRadar.SafetyDiscipline,
        CurrentRadar.IntellectualCuriosity,
        CurrentRadar.SocialDiplomacy,
        CurrentRadar.StressResilience,
        CurrentRadar.PhysicalDexterity,
        CurrentRadar.ClandestineDiscretion,
        CurrentRadar.SpagyricAttunement
    };

    for (int32 i = 0; i < 8; ++i)
    {
        if (TraitValues[i] > MaxVal)
        {
            MaxVal = TraitValues[i];
            MaxIndex = i;
        }
    }

    switch (MaxIndex)
    {
    case 0: return TEXT("Rigorous Academic Scholar");
    case 1: return TEXT("Containment & Safety Inspector");
    case 2: return TEXT("Visionary ChemBox Inventor");
    case 3: return TEXT("Guild Ambassador & Diplomat");
    case 4: return TEXT("Crisis Triage Specialist");
    case 5: return TEXT("Master Glassware Artisan");
    case 6: return TEXT("Shadow Alchemist & Smuggler");
    case 7: return TEXT("Spagyric Arch-Mage");
    default: return TEXT("Natural Philosopher");
    }
}

TArray<FName> UPsychometricRadarComponent::GetRadarSpikes() const
{
    TArray<FName> Spikes;
    if (CurrentRadar.EmpiricalRigor >= 75.0f) Spikes.Add(TEXT("EmpiricalRigor"));
    if (CurrentRadar.SafetyDiscipline >= 75.0f) Spikes.Add(TEXT("SafetyDiscipline"));
    if (CurrentRadar.IntellectualCuriosity >= 75.0f) Spikes.Add(TEXT("IntellectualCuriosity"));
    if (CurrentRadar.SocialDiplomacy >= 75.0f) Spikes.Add(TEXT("SocialDiplomacy"));
    if (CurrentRadar.StressResilience >= 75.0f) Spikes.Add(TEXT("StressResilience"));
    if (CurrentRadar.PhysicalDexterity >= 75.0f) Spikes.Add(TEXT("PhysicalDexterity"));
    if (CurrentRadar.ClandestineDiscretion >= 75.0f) Spikes.Add(TEXT("ClandestineDiscretion"));
    if (CurrentRadar.SpagyricAttunement >= 75.0f) Spikes.Add(TEXT("SpagyricAttunement"));
    return Spikes;
}

TArray<FName> UPsychometricRadarComponent::GetRadarDeficits() const
{
    TArray<FName> Deficits;
    if (CurrentRadar.EmpiricalRigor <= 30.0f) Deficits.Add(TEXT("EmpiricalRigor"));
    if (CurrentRadar.SafetyDiscipline <= 30.0f) Deficits.Add(TEXT("SafetyDiscipline"));
    if (CurrentRadar.IntellectualCuriosity <= 30.0f) Deficits.Add(TEXT("IntellectualCuriosity"));
    if (CurrentRadar.SocialDiplomacy <= 30.0f) Deficits.Add(TEXT("SocialDiplomacy"));
    if (CurrentRadar.StressResilience <= 30.0f) Deficits.Add(TEXT("StressResilience"));
    if (CurrentRadar.PhysicalDexterity <= 30.0f) Deficits.Add(TEXT("PhysicalDexterity"));
    if (CurrentRadar.ClandestineDiscretion <= 30.0f) Deficits.Add(TEXT("ClandestineDiscretion"));
    if (CurrentRadar.SpagyricAttunement <= 30.0f) Deficits.Add(TEXT("SpagyricAttunement"));
    return Deficits;
}
