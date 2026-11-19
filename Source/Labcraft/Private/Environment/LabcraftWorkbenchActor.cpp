// Copyright Epic Games, Inc. All Rights Reserved.

#include "Environment/LabcraftWorkbenchActor.h"
#include "Components/StaticMeshComponent.h"
#include "Components/BoxComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"

ALabcraftWorkbenchActor::ALabcraftWorkbenchActor()
{
    PrimaryActorTick.bCanEverTick = false;

    // Create Table Mesh as Root Component
    TableMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TableMesh"));
    RootComponent = TableMesh;
    TableMesh->SetMobility(EComponentMobility::Static);
    TableMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    TableMesh->SetCollisionObjectType(ECC_WorldStatic);
    TableMesh->SetCollisionResponseToAllChannels(ECR_Block);

    // Create Interaction Box Volume
    InteractionVolume = CreateDefaultSubobject<UBoxComponent>(TEXT("InteractionVolume"));
    InteractionVolume->SetupAttachment(RootComponent);
    InteractionVolume->SetBoxExtent(FVector(150.0f, 150.0f, 100.0f));
    InteractionVolume->SetRelativeLocation(FVector(0.0f, -80.0f, 50.0f));
    InteractionVolume->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    InteractionVolume->SetCollisionObjectType(ECC_WorldDynamic);
    InteractionVolume->SetCollisionResponseToAllChannels(ECR_Ignore);
    InteractionVolume->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
    InteractionVolume->SetGenerateOverlapEvents(true);

    // Default configuration values
    DefaultGlasswareClass = AGlasswareItemActor::StaticClass();
    InteractionPromptText = FText::FromString(TEXT("Press E to Place Glassware"));
    GlasswarePlacementHeightOffset = 5.0f;
    SurfaceMetallic = 0.85f;
    SurfaceRoughness = 0.25f;
    SurfaceAlbedo = FLinearColor(0.18f, 0.20f, 0.22f, 1.0f);
    bPlayerInInteractionZone = false;
}

void ALabcraftWorkbenchActor::BeginPlay()
{
    Super::BeginPlay();

    // Apply chemical-resistant workbench surface material parameters
    ApplyWorkbenchMaterialParameters();

    // Bind overlap events
    if (InteractionVolume)
    {
        InteractionVolume->OnComponentBeginOverlap.AddDynamic(this, &ALabcraftWorkbenchActor::OnInteractionOverlapBegin);
        InteractionVolume->OnComponentEndOverlap.AddDynamic(this, &ALabcraftWorkbenchActor::OnInteractionOverlapEnd);
    }
}

void ALabcraftWorkbenchActor::ApplyWorkbenchMaterialParameters()
{
    if (TableMesh)
    {
        UMaterialInstanceDynamic* DynMat = TableMesh->CreateAndSetMaterialInstanceDynamic(0);
        if (DynMat)
        {
            DynMat->SetScalarParameterValue(TEXT("Metallic"), SurfaceMetallic);
            DynMat->SetScalarParameterValue(TEXT("Roughness"), SurfaceRoughness);
            DynMat->SetVectorParameterValue(TEXT("BaseColor"), SurfaceAlbedo);
        }
    }
}

void ALabcraftWorkbenchActor::OnInteractionOverlapBegin(
    UPrimitiveComponent* OverlappedComponent,
    AActor* OtherActor,
    UPrimitiveComponent* OtherComp,
    int32 OtherBodyIndex,
    bool bFromSweep,
    const FHitResult& SweepResult)
{
    if (APawn* PlayerPawn = Cast<APawn>(OtherActor))
    {
        bPlayerInInteractionZone = true;
        CurrentInteractingPawn = PlayerPawn;
        OnInteractionZoneChanged.Broadcast(true, PlayerPawn);
    }
}

void ALabcraftWorkbenchActor::OnInteractionOverlapEnd(
    UPrimitiveComponent* OverlappedComponent,
    AActor* OtherActor,
    UPrimitiveComponent* OtherComp,
    int32 OtherBodyIndex)
{
    if (APawn* PlayerPawn = Cast<APawn>(OtherActor))
    {
        if (CurrentInteractingPawn.Get() == PlayerPawn)
        {
            bPlayerInInteractionZone = false;
            CurrentInteractingPawn = nullptr;
            OnInteractionZoneChanged.Broadcast(false, PlayerPawn);
        }
    }
}

FVector ALabcraftWorkbenchActor::CalculateSurfaceCenterLocation() const
{
    FVector SurfaceCenter = GetActorLocation();

    if (TableMesh)
    {
        const FBoxSphereBounds Bounds = TableMesh->CalcBounds(TableMesh->GetComponentTransform());
        SurfaceCenter.X = Bounds.Origin.X;
        SurfaceCenter.Y = Bounds.Origin.Y;
        SurfaceCenter.Z = Bounds.Origin.Z + Bounds.BoxExtent.Z + GlasswarePlacementHeightOffset;
    }
    else
    {
        SurfaceCenter.Z += GlasswarePlacementHeightOffset;
    }

    return SurfaceCenter;
}

AGlasswareItemActor* ALabcraftWorkbenchActor::SpawnGlasswareOnSurface(TSubclassOf<AGlasswareItemActor> InGlasswareClass)
{
    UWorld* World = GetWorld();
    if (!World)
    {
        return nullptr;
    }

    TSubclassOf<AGlasswareItemActor> ClassToSpawn = InGlasswareClass ? InGlasswareClass : DefaultGlasswareClass;
    if (!ClassToSpawn)
    {
        ClassToSpawn = AGlasswareItemActor::StaticClass();
    }

    const FVector SpawnLocation = CalculateSurfaceCenterLocation();
    const FRotator SpawnRotation = FRotator::ZeroRotator;

    FActorSpawnParameters SpawnParams;
    SpawnParams.Owner = this;
    SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

    AGlasswareItemActor* NewGlassware = World->SpawnActor<AGlasswareItemActor>(ClassToSpawn, SpawnLocation, SpawnRotation, SpawnParams);
    if (NewGlassware)
    {
        // Enable physics simulation so the glassware rests naturally on the table
        if (UPrimitiveComponent* RootPrim = Cast<UPrimitiveComponent>(NewGlassware->GetRootComponent()))
        {
            RootPrim->SetSimulatePhysics(true);
            RootPrim->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
        }

        SpawnedGlasswareItems.Add(NewGlassware);
        OnGlasswarePlaced.Broadcast(NewGlassware);
    }

    return NewGlassware;
}

void ALabcraftWorkbenchActor::TriggerInteraction(APawn* InteractingPawn)
{
    if (InteractingPawn)
    {
        CurrentInteractingPawn = InteractingPawn;
    }

    OnWorkbenchInteracted(CurrentInteractingPawn.Get());
}

void ALabcraftWorkbenchActor::OnWorkbenchInteracted_Implementation(APawn* InteractingPawn)
{
    // Default implementation: spawn glassware on surface
    SpawnGlasswareOnSurface();
}

TArray<AGlasswareItemActor*> ALabcraftWorkbenchActor::GetSpawnedGlassware() const
{
    TArray<AGlasswareItemActor*> Result;
    for (const TObjectPtr<AGlasswareItemActor>& Item : SpawnedGlasswareItems)
    {
        if (Item.Get())
        {
            Result.Add(Item.Get());
        }
    }
    return Result;
}
