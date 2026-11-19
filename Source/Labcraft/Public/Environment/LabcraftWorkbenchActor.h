// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Glassware/GlasswareItemActor.h"
#include "LabcraftWorkbenchActor.generated.h"

class UStaticMeshComponent;
class UBoxComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnGlasswarePlacedOnWorkbench, AGlasswareItemActor*, SpawnedGlassware);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnWorkbenchInteractionZoneChanged, bool, bIsInside, APawn*, PlayerPawn);

/**
 * ALabcraftWorkbenchActor
 * Interactive laboratory workbench actor placed in starter lab.
 * Features table mesh, interaction volume, glassware placement surface,
 * and Blueprint-first event hooks for UMG interaction dialogs (Story 004).
 */
UCLASS(Blueprintable, BlueprintType)
class LABCRAFT_API ALabcraftWorkbenchActor : public AActor
{
    GENERATED_BODY()

public:
    ALabcraftWorkbenchActor();

    virtual void BeginPlay() override;

    /** Static mesh component for the workbench table surface */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Workbench|Components")
    TObjectPtr<UStaticMeshComponent> TableMesh;

    /** Interaction volume trigger */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Workbench|Components")
    TObjectPtr<UBoxComponent> InteractionVolume;

    /** Default glassware class to spawn when user requests placement */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Workbench|Config")
    TSubclassOf<AGlasswareItemActor> DefaultGlasswareClass;

    /** Prompt displayed on HUD when player enters interaction volume */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Workbench|UI")
    FText InteractionPromptText;

    /** Vertical height offset above table surface for glassware placement */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Workbench|Placement", meta = (ClampMin = "0.0", ClampMax = "100.0"))
    float GlasswarePlacementHeightOffset;

    /** Chemical-resistant lab bench surface metallic factor (0.85 = passivated stainless/resin) */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Workbench|Material", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float SurfaceMetallic;

    /** Chemical-resistant lab bench surface roughness (0.25 = satin finish) */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Workbench|Material", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float SurfaceRoughness;

    /** Chemical-resistant lab bench albedo base color (dark charcoal chemical-resistant epoxy) */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Workbench|Material")
    FLinearColor SurfaceAlbedo;

    /** Applies PBR material parameters to the TableMesh dynamic material instance */
    UFUNCTION(BlueprintCallable, Category = "Workbench|Material")
    void ApplyWorkbenchMaterialParameters();

    /** Event fired when glassware is spawned/placed on the workbench */
    UPROPERTY(BlueprintAssignable, Category = "Workbench|Events")
    FOnGlasswarePlacedOnWorkbench OnGlasswarePlaced;

    /** Event fired when player enters or exits interaction volume */
    UPROPERTY(BlueprintAssignable, Category = "Workbench|Events")
    FOnWorkbenchInteractionZoneChanged OnInteractionZoneChanged;

    /** Checks whether a player is currently standing inside the interaction volume */
    UFUNCTION(BlueprintPure, Category = "Workbench|State")
    bool IsPlayerInInteractionZone() const { return bPlayerInInteractionZone; }

    /** Get the last player pawn that entered the interaction volume */
    UFUNCTION(BlueprintPure, Category = "Workbench|State")
    APawn* GetInteractingPlayerPawn() const { return CurrentInteractingPawn.Get(); }

    /** Calculate the center point on top of the workbench surface */
    UFUNCTION(BlueprintPure, Category = "Workbench|Placement")
    FVector CalculateSurfaceCenterLocation() const;

    /**
     * Spawn and place a glassware item (e.g. BP_Beaker) on the workbench table surface.
     * Enables physics simulation on the spawned glassware item.
     */
    UFUNCTION(BlueprintCallable, Category = "Workbench|Placement")
    AGlasswareItemActor* SpawnGlasswareOnSurface(TSubclassOf<AGlasswareItemActor> InGlasswareClass = nullptr);

    /** Called when the player presses the interact key (E) */
    UFUNCTION(BlueprintCallable, Category = "Workbench|Interaction")
    void TriggerInteraction(APawn* InteractingPawn);

    /** Blueprint hook for custom workbench interaction logic */
    UFUNCTION(BlueprintNativeEvent, Category = "Workbench|Interaction")
    void OnWorkbenchInteracted(APawn* InteractingPawn);

    /** Get the list of all glassware currently spawned on this workbench */
    UFUNCTION(BlueprintPure, Category = "Workbench|State")
    TArray<AGlasswareItemActor*> GetSpawnedGlassware() const;

protected:
    UFUNCTION()
    void OnInteractionOverlapBegin(
        UPrimitiveComponent* OverlappedComponent,
        AActor* OtherActor,
        UPrimitiveComponent* OtherComp,
        int32 OtherBodyIndex,
        bool bFromSweep,
        const FHitResult& SweepResult);

    UFUNCTION()
    void OnInteractionOverlapEnd(
        UPrimitiveComponent* OverlappedComponent,
        AActor* OtherActor,
        UPrimitiveComponent* OtherComp,
        int32 OtherBodyIndex);

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Workbench|State")
    bool bPlayerInInteractionZone = false;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Workbench|State")
    TWeakObjectPtr<APawn> CurrentInteractingPawn;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Workbench|State")
    TArray<TObjectPtr<AGlasswareItemActor>> SpawnedGlasswareItems;
};
