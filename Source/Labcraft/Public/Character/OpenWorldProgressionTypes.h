#pragma once

#include "CoreMinimal.h"
#include "OpenWorldProgressionTypes.generated.h"

/**
 * Origin background / starting specialization for initial human character creation.
 */
UENUM(BlueprintType)
enum class ECharacterOriginArchetype : uint8
{
    AcademicScholar      UMETA(DisplayName = "Royal Academic Scholar"),
    GuildArtisan         UMETA(DisplayName = "Guild Glassblower & Artisan"),
    FieldNaturalist      UMETA(DisplayName = "Field Naturalist & Hunter"),
    IndustrialForeman    UMETA(DisplayName = "Industrial Plant Foreman"),
    ClandestineApothecary UMETA(DisplayName = "Clandestine Undercroft Apothecary")
};

/**
 * Morphological and cosmetic appearance settings.
 */
USTRUCT(BlueprintType)
struct FCharacterCosmeticData
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Appearance")
    FString CharacterName = TEXT("Master Alchemist");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Appearance")
    ECharacterOriginArchetype OriginArchetype = ECharacterOriginArchetype::AcademicScholar;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Appearance")
    int32 HairstyleIndex = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Appearance")
    FLinearColor HairColor = FLinearColor(0.2f, 0.15f, 0.1f, 1.0f);

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Appearance")
    FLinearColor EyeColor = FLinearColor(0.1f, 0.4f, 0.6f, 1.0f);

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Appearance")
    FLinearColor SkinTone = FLinearColor(0.85f, 0.7f, 0.6f, 1.0f);

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Appearance")
    int32 LabCoatStyleIndex = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Appearance")
    float HeightScale = 1.0f;
};

/**
 * 8-Axis Psychometric Radar data structure.
 */
USTRUCT(BlueprintType)
struct FPsychometricRadarData
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Radar", meta = (ClampMin = "0.0", ClampMax = "100.0"))
    float EmpiricalRigor = 50.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Radar", meta = (ClampMin = "0.0", ClampMax = "100.0"))
    float SafetyDiscipline = 50.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Radar", meta = (ClampMin = "0.0", ClampMax = "100.0"))
    float IntellectualCuriosity = 50.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Radar", meta = (ClampMin = "0.0", ClampMax = "100.0"))
    float SocialDiplomacy = 50.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Radar", meta = (ClampMin = "0.0", ClampMax = "100.0"))
    float StressResilience = 50.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Radar", meta = (ClampMin = "0.0", ClampMax = "100.0"))
    float PhysicalDexterity = 50.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Radar", meta = (ClampMin = "0.0", ClampMax = "100.0"))
    float ClandestineDiscretion = 50.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Radar", meta = (ClampMin = "0.0", ClampMax = "100.0"))
    float SpagyricAttunement = 50.0f;
};

/**
 * Bank Vault Storage Item record.
 */
USTRUCT(BlueprintType)
struct FBankStorageSlot
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Banking")
    FGuid ItemGuid;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Banking")
    FString ItemID;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Banking")
    int32 StackQuantity = 1;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Banking")
    float PurityPercentage = 100.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Banking")
    bool bIsSealedGlassware = false;
};

/**
 * Open-world market trade listing for commodities, apparatus, and elixirs.
 */
USTRUCT(BlueprintType)
struct FMarketplaceTradeListing
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Market")
    FString ListingID;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Market")
    FString SellerName;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Market")
    FString ReagentOrApparatusID;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Market")
    int32 Quantity = 1;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Market")
    int32 PriceInGoldFlorins = 100;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Market")
    float RequiredReputationDiscount = 0.0f;
};
