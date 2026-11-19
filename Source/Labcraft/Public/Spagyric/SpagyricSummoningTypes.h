#pragma once

#include "CoreMinimal.h"
#include "SpagyricSummoningTypes.generated.h"

/**
 * The Five Philosophical Alchemical Primes (Hermetic Cosmology).
 */
UENUM(BlueprintType)
enum class EAlchemicalPrime : uint8
{
    VulkanischerAzurschwefel UMETA(DisplayName = "Vulkanischer Azurschwefel (Azurschwefel)"),
    RotesQuecksilber         UMETA(DisplayName = "Rotes Quecksilber (Red Mercury)"),
    AstralesVitriolsalz      UMETA(DisplayName = "Astrales Vitriolsalz der Weisen"),
    AetherischerAzoth        UMETA(DisplayName = "Ätherischer Azoth (Prima Materia)"),
    TerraDamnata             UMETA(DisplayName = "Terra Damnata (Nigredo-Schlacke)")
};

/**
 * The Eight Specialized Anima Construct Classes.
 */
UENUM(BlueprintType)
enum class EAnimaConstructClass : uint8
{
    VitreousGlasswareCarrier UMETA(DisplayName = "Vitreous Glassware Carrier"),
    CryoNixieCondenser       UMETA(DisplayName = "Cryo-Nixie Condenser"),
    PyrosolSalamander        UMETA(DisplayName = "Pyrosol Salamander"),
    GalvanicClockworkGolem   UMETA(DisplayName = "Galvanischer Uhrwerk-Golem"),
    AlkahestEtchSwarm        UMETA(DisplayName = "Alkahest-Ätzschwarm"),
    AstralSpectralSkryer     UMETA(DisplayName = "Astraler Spektral-Skryer"),
    FulminatingChimera       UMETA(DisplayName = "Fulminierende Chimäre"),
    QuintessenceTitan        UMETA(DisplayName = "Quintessenz-Titan")
};

/**
 * Tactical Command Orders issued via radial wheel.
 */
UENUM(BlueprintType)
enum class EConstructCommandOrder : uint8
{
    FollowAndGuard          UMETA(DisplayName = "Follow & Guard"),
    OffensivePerimeter      UMETA(DisplayName = "Offensive Perimeter"),
    AssistChemicalReaction  UMETA(DisplayName = "Assist Chemical Reaction"),
    TransportApparatus      UMETA(DisplayName = "Transport Apparatus"),
    DissolveAndCondense     UMETA(DisplayName = "Dissolve & Condense")
};

/**
 * Molar concentration and purity breakdown for the Five Primes.
 */
USTRUCT(BlueprintType)
struct FSpagyricPrimeConcentration
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric")
    float AzurschwefelMoles = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric")
    float RotesQuecksilberMoles = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric")
    float AstralesVitriolsalzMoles = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric")
    float AetherischerAzothMoles = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric")
    float TerraDamnataMoles = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric", meta = (ClampMin = "0.0", ClampMax = "100.0"))
    float AveragePurityPercentage = 100.0f;

    float GetTotalMoles() const
    {
        return AzurschwefelMoles + RotesQuecksilberMoles + AstralesVitriolsalzMoles + AetherischerAzothMoles + TerraDamnataMoles;
    }
};

/**
 * Physical sealed Anima Matrix Flask data.
 */
USTRUCT(BlueprintType)
struct FAnimaMatrixFlask
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric")
    FGuid MatrixGuid;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric")
    EAnimaConstructClass TargetClass = EAnimaConstructClass::VitreousGlasswareCarrier;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric")
    FSpagyricPrimeConcentration PrimeComposition;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric")
    float CurrentResonance = 1000.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric")
    float MaxResonance = 1000.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric")
    float BaseUpkeepPerSecond = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric")
    bool bIsSealed = true;
};

/**
 * Live runtime state of an active construct entity.
 */
USTRUCT(BlueprintType)
struct FConstructRuntimeState
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric")
    FGuid ConstructGuid;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric")
    EAnimaConstructClass ConstructClass = EAnimaConstructClass::VitreousGlasswareCarrier;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric")
    float CurrentResonance = 1000.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric")
    float MaxResonance = 1000.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric")
    float EffectiveDecayRatePerSecond = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric")
    EConstructCommandOrder CurrentOrder = EConstructCommandOrder::FollowAndGuard;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spagyric")
    bool bIsDissolving = false;
};
