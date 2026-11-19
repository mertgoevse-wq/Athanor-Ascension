// Copyright Epic Games, Inc. All Rights Reserved.

#include "Commandlets/LabcraftCreateStarterLabCommandlet.h"
#include "Editor.h"
#include "EditorLevelLibrary.h"
#include "EditorAssetLibrary.h"
#include "EditorAssetSubsystem.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "LevelEditorSubsystem.h"
#include "Engine/Level.h"
#include "Engine/LevelStreaming.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/DirectionalLight.h"
#include "Engine/PointLight.h"
#include "Engine/RectLight.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/Engine.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceConstant.h"
#include "UObject/Package.h"
#include "UObject/UObjectIterator.h"
#include "GameFramework/WorldSettings.h"
#include "Environment/LabcraftWorkbenchActor.h"
#include "Glassware/GlasswareItemActor.h"
#include "Glassware/GlasswarePhysicsComponent.h"
#include "PhysicsEngine/BodySetup.h"
#include "Components/StaticMeshComponent.h"
#include "Misc/FeedbackContext.h"

DEFINE_LOG_CATEGORY_STATIC(LogLabcraftStarterLab, Log, All);

ULabcraftCreateStarterLabCommandlet::ULabcraftCreateStarterLabCommandlet()
{
	IsClient = false;
	IsEditor = true;
	IsServer = false;
	LogToConsole = true;
}

int32 ULabcraftCreateStarterLabCommandlet::Main(const FString& Params)
{
	UE_LOG(LogLabcraftStarterLab, Display, TEXT("=== Creating Starter Lab Level ==="));

	// 1. Create Maps folder if it doesn't exist
	FString MapsFolder = TEXT("/Game/Maps");
	if (!UEditorAssetLibrary::DoesDirectoryExist(MapsFolder))
	{
		UEditorAssetLibrary::MakeDirectory(MapsFolder);
		UE_LOG(LogLabcraftStarterLab, Display, TEXT("Created Maps folder: %s"), *MapsFolder);
	}

	// 2. Create the level asset
	FString LevelPath = TEXT("/Game/Maps/Lab_StarterLab");
	ULevel* NewLevel = UEditorLevelLibrary::NewLevel(LevelPath);
	if (!NewLevel)
	{
		UE_LOG(LogLabcraftStarterLab, Error, TEXT("Failed to create level at: %s"), *LevelPath);
		return 1;
	}

	UE_LOG(LogLabcraftStarterLab, Display, TEXT("Created level: %s"), *LevelPath);

	// 3. Create basic lab interior using primitive shapes
	// We'll use basic primitives since we don't have custom meshes yet
	// Floor
	UStaticMesh* FloorMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (FloorMesh)
	{
		AStaticMeshActor* FloorActor = NewLevel->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(), FVector(0.0f, 0.0f, -50.0f), FRotator::ZeroRotator);
		if (FloorActor)
		{
			FloorActor->GetStaticMeshComponent()->SetStaticMesh(FloorMesh);
			FloorActor->GetStaticMeshComponent()->SetWorldScale3D(FVector(20.0f, 20.0f, 0.1f)); // 20x20m floor, 10cm thick
			FloorActor->SetActorLabel(TEXT("LabFloor"));
			FloorActor->GetStaticMeshComponent()->SetMobility(EComponentMobility::Static);
			FloorActor->GetStaticMeshComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
			FloorActor->GetStaticMeshComponent()->SetCollisionObjectType(ECC_WorldStatic);
			FloorActor->GetStaticMeshComponent()->SetCollisionResponseToAllChannels(ECR_Block);
			UE_LOG(LogLabcraftStarterLab, Display, TEXT("Created floor"));
		}
	}

	// Walls (4 walls around the lab)
	UStaticMesh* WallMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (WallMesh)
	{
		// Back wall
		AStaticMeshActor* BackWall = NewLevel->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(), FVector(0.0f, -1000.0f, 200.0f), FRotator::ZeroRotator);
		if (BackWall)
		{
			BackWall->GetStaticMeshComponent()->SetStaticMesh(WallMesh);
			BackWall->GetStaticMeshComponent()->SetWorldScale3D(FVector(20.0f, 0.1f, 4.0f));
			BackWall->SetActorLabel(TEXT("LabWall_Back"));
			BackWall->GetStaticMeshComponent()->SetMobility(EComponentMobility::Static);
			BackWall->GetStaticMeshComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
			BackWall->GetStaticMeshComponent()->SetCollisionObjectType(ECC_WorldStatic);
		}

		// Front wall (with gap for "door")
		AStaticMeshActor* FrontWall = NewLevel->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(), FVector(0.0f, 1000.0f, 200.0f), FRotator::ZeroRotator);
		if (FrontWall)
		{
			FrontWall->GetStaticMeshComponent()->SetStaticMesh(WallMesh);
			FrontWall->GetStaticMeshComponent()->SetWorldScale3D(FVector(20.0f, 0.1f, 4.0f));
			FrontWall->SetActorLabel(TEXT("LabWall_Front"));
			FrontWall->GetStaticMeshComponent()->SetMobility(EComponentMobility::Static);
			FrontWall->GetStaticMeshComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
			FrontWall->GetStaticMeshComponent()->SetCollisionObjectType(ECC_WorldStatic);
		}

		// Left wall
		AStaticMeshActor* LeftWall = NewLevel->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(), FVector(-1000.0f, 0.0f, 200.0f), FRotator(0.0f, 90.0f, 0.0f));
		if (LeftWall)
		{
			LeftWall->GetStaticMeshComponent()->SetStaticMesh(WallMesh);
			LeftWall->GetStaticMeshComponent()->SetWorldScale3D(FVector(20.0f, 0.1f, 4.0f));
			LeftWall->SetActorLabel(TEXT("LabWall_Left"));
			LeftWall->GetStaticMeshComponent()->SetMobility(EComponentMobility::Static);
			LeftWall->GetStaticMeshComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
			LeftWall->GetStaticMeshComponent()->SetCollisionObjectType(ECC_WorldStatic);
		}

		// Right wall
		AStaticMeshActor* RightWall = NewLevel->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(), FVector(1000.0f, 0.0f, 200.0f), FRotator(0.0f, 90.0f, 0.0f));
		if (RightWall)
		{
			RightWall->GetStaticMeshComponent()->SetStaticMesh(WallMesh);
			RightWall->GetStaticMeshComponent()->SetWorldScale3D(FVector(20.0f, 0.1f, 4.0f));
			RightWall->SetActorLabel(TEXT("LabWall_Right"));
			RightWall->GetStaticMeshComponent()->SetMobility(EComponentMobility::Static);
			RightWall->GetStaticMeshComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
			RightWall->GetStaticMeshComponent()->SetCollisionObjectType(ECC_WorldStatic);
		}

		UE_LOG(LogLabcraftStarterLab, Display, TEXT("Created 4 walls"));
	}

	// 4. Create workbench surface (table in center)
	UStaticMesh* TableMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	ALabcraftWorkbenchActor* Workbench = nullptr;
	if (TableMesh)
	{
		Workbench = NewLevel->SpawnActor<ALabcraftWorkbenchActor>(ALabcraftWorkbenchActor::StaticClass(), FVector(0.0f, 0.0f, 90.0f), FRotator::ZeroRotator);
		if (Workbench)
		{
			Workbench->TableMesh->SetStaticMesh(TableMesh);
			Workbench->TableMesh->SetWorldScale3D(FVector(4.0f, 2.0f, 0.1f)); // 4x2m table, 10cm thick
			Workbench->SetActorLabel(TEXT("LabWorkbench"));
			Workbench->TableMesh->SetMobility(EComponentMobility::Static);
			Workbench->TableMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
			Workbench->TableMesh->SetCollisionObjectType(ECC_WorldStatic);
			Workbench->TableMesh->SetCollisionResponseToAllChannels(ECR_Block);
			Workbench->SurfaceMetallic = 0.85f;
			Workbench->SurfaceRoughness = 0.25f;
			Workbench->SurfaceAlbedo = FLinearColor(0.18f, 0.20f, 0.22f, 1.0f);
			Workbench->ApplyWorkbenchMaterialParameters();
			UE_LOG(LogLabcraftStarterLab, Display, TEXT("Created ALabcraftWorkbenchActor with chemical-resistant PBR surface"));
		}
	}

	// 5. Lighting for Lumen GI (ADR-0004)
	// Rect lights over workbench
	ARectLight* RectLight1 = NewLevel->SpawnActor<ARectLight>(ARectLight::StaticClass(), FVector(-100.0f, -100.0f, 350.0f), FRotator(-90.0f, 0.0f, 0.0f));
	if (RectLight1)
	{
		RectLight1->GetLightComponent()->SetIntensity(5000.0f);
		RectLight1->GetLightComponent()->SetLightColor(FLinearColor(1.0f, 0.95f, 0.85f));
		RectLight1->GetLightComponent()->SetSourceWidth(200.0f);
		RectLight1->GetLightComponent()->SetSourceHeight(100.0f);
		RectLight1->GetLightComponent()->SetMobility(EComponentMobility::Movable); // For Lumen GI
		RectLight1->SetActorLabel(TEXT("WorkbenchLight_1"));
		UE_LOG(LogLabcraftStarterLab, Display, TEXT("Created rect light 1"));
	}

	ARectLight* RectLight2 = NewLevel->SpawnActor<ARectLight>(ARectLight::StaticClass(), FVector(100.0f, 100.0f, 350.0f), FRotator(-90.0f, 0.0f, 0.0f));
	if (RectLight2)
	{
		RectLight2->GetLightComponent()->SetIntensity(5000.0f);
		RectLight2->GetLightComponent()->SetLightColor(FLinearColor(1.0f, 0.95f, 0.85f));
		RectLight2->GetLightComponent()->SetSourceWidth(200.0f);
		RectLight2->GetLightComponent()->SetSourceHeight(100.0f);
		RectLight2->GetLightComponent()->SetMobility(EComponentMobility::Movable);
		RectLight2->SetActorLabel(TEXT("WorkbenchLight_2"));
		UE_LOG(LogLabcraftStarterLab, Display, TEXT("Created rect light 2"));
	}

	// Sky light for ambient
	ASkyLight* SkyLight = NewLevel->SpawnActor<ASkyLight>(ASkyLight::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);
	if (SkyLight)
	{
		SkyLight->GetLightComponent()->SetIntensity(1.0f);
		SkyLight->GetLightComponent()->SetMobility(EComponentMobility::Movable);
		SkyLight->GetLightComponent()->SetLightColor(FLinearColor(0.8f, 0.9f, 1.0f));
		SkyLight->SetActorLabel(TEXT("SkyLight"));
		UE_LOG(LogLabcraftStarterLab, Display, TEXT("Created sky light"));
	}

	// 6. Post-process volume for lab aesthetic (ADR-0004, Story 006)
	APostProcessVolume* PostProcess = NewLevel->SpawnActor<APostProcessVolume>(APostProcessVolume::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);
	if (PostProcess)
	{
		PostProcess->SetActorLabel(TEXT("LabPostProcess"));
		PostProcess->Settings.bOverride_BloomIntensity = true;
		PostProcess->Settings.BloomIntensity = 0.15f;
		PostProcess->Settings.bOverride_AutoExposureMinBrightness = true;
		PostProcess->Settings.AutoExposureMinBrightness = 0.03f;
		PostProcess->Settings.bOverride_AutoExposureMaxBrightness = true;
		PostProcess->Settings.AutoExposureMaxBrightness = 10.0f;
		PostProcess->Settings.bOverride_WhiteTemp = true;
		PostProcess->Settings.WhiteTemp = 6200.0f; // Cool clean lab illumination
		PostProcess->Settings.bOverride_ColorSaturation = true;
		PostProcess->Settings.ColorSaturation = FVector4(1.05f, 1.05f, 1.05f, 1.0f);
		PostProcess->Settings.bOverride_ColorContrast = true;
		PostProcess->Settings.ColorContrast = FVector4(1.02f, 1.02f, 1.02f, 1.0f);
		PostProcess->Settings.bOverride_VignetteIntensity = true;
		PostProcess->Settings.VignetteIntensity = 0.15f;
		PostProcess->Settings.bUnbound = true;
		PostProcess->Settings.Priority = 10.0f;
		UE_LOG(LogLabcraftStarterLab, Display, TEXT("Created post-process volume with 6200K lab white balance and 0.15 bloom"));
	}

	// 7. Place glassware actor on workbench (Center-of-Mass terrain placement - TR-glassware-003, ADR-0004)
	UStaticMesh* BeakerMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (BeakerMesh)
	{
		AGlasswareItemActor* Glassware = NewLevel->SpawnActor<AGlasswareItemActor>(AGlasswareItemActor::StaticClass(), FVector(0.0f, 0.0f, 150.0f), FRotator::ZeroRotator);
		if (Glassware)
		{
			Glassware->GlasswareMesh->SetStaticMesh(BeakerMesh);
			Glassware->GlasswareMesh->SetWorldScale3D(FVector(0.15f, 0.15f, 0.3f)); // Approximate beaker size
			Glassware->GlasswareMesh->SetMobility(EComponentMobility::Movable);
			Glassware->GlasswareMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
			Glassware->GlasswareMesh->SetCollisionObjectType(ECC_PhysicsBody);
			Glassware->GlasswareMesh->SetSimulatePhysics(true);
			Glassware->GlasswareMesh->SetEnableGravity(true);
			Glassware->GlasswareMesh->SetMassOverrideInKg(NAME_None, 0.5f, true);

			// TranslucencySortPriority: liquid mesh = 10, glassware = 5 (ADR-0004)
			Glassware->GlasswareMesh->SetTranslucentSortPriority(5);
			if (Glassware->LiquidMesh)
			{
				Glassware->LiquidMesh->SetStaticMesh(BeakerMesh);
				Glassware->LiquidMesh->SetWorldScale3D(FVector(0.14f, 0.14f, 0.20f));
				Glassware->LiquidMesh->SetTranslucentSortPriority(10);
			}
			Glassware->ApplyGlassOptics();

			Glassware->GlasswareType = EGlasswareType::Beaker;
			Glassware->MainJointSize = EJointTaperSize::Joint_24_40;
			Glassware->TareMassKg = 0.5;
			Glassware->TareCoMLocalUU = FVector(0.0f, 0.0f, 15.0f); // CoM at ~15cm up from base
			Glassware->LiquidDensityKg_L = 1.0; // Water
			Glassware->VesselHeightM = 0.15; // 15cm
			Glassware->bIsCorkRingSupported = false;
			Glassware->CoMUpdateIntervalS = 0.1f;
			Glassware->FlatBottomMaxSlopeDeg = 15.0f;
			Glassware->StaticFrictionMaxSlopeDeg = 18.0f;
			Glassware->StaticFrictionCoeff = 0.325f;
			Glassware->KineticFrictionCoeff = 0.22f;

			Glassware->SetActorLabel(TEXT("StarterBeaker"));

			// Deploy to surface (workbench)
			FHitResult HitResult;
			FVector Start = Glassware->GetActorLocation();
			FVector End = Start - FVector(0.0f, 0.0f, 100.0f);
			FCollisionQueryParams QueryParams;
			QueryParams.AddIgnoredActor(Glassware);
			if (NewLevel->GetWorld()->LineTraceSingleByChannel(HitResult, Start, End, ECC_Visibility, QueryParams))
			{
				Glassware->DeployToSurface(HitResult.Location, HitResult.Normal, HitResult.GetActor());
			}

			UE_LOG(LogLabcraftStarterLab, Display, TEXT("Created and placed glassware (beaker) on workbench"));
		}
	}

	// 8. Set up WorldSettings for the level
	AWorldSettings* WorldSettings = NewLevel->GetWorldSettings();
	if (WorldSettings)
	{
		WorldSettings->bEnableWorldComposition = false;
		WorldSettings->KillZ = -1000.0f;
	}

	// 9. Save the level
	UEditorAssetLibrary::SaveAsset(LevelPath, true);
	UE_LOG(LogLabcraftStarterLab, Display, TEXT("Saved level: %s"), *LevelPath);

	// 10. Verify GameDefaultMap in DefaultGame.ini
	FString GameDefaultMapValue;
	GConfig->GetString(TEXT("/Script/EngineSettings.GeneralProjectSettings"), TEXT("GameDefaultMap"), GameDefaultMapValue, GGameIni);
	if (GameDefaultMapValue == TEXT("/Game/Maps/Lab_StarterLab"))
	{
		UE_LOG(LogLabcraftStarterLab, Display, TEXT("GameDefaultMap correctly set to /Game/Maps/Lab_StarterLab"));
	}
	else
	{
		UE_LOG(LogLabcraftStarterLab, Warning, TEXT("GameDefaultMap is: %s (expected /Game/Maps/Lab_StarterLab)"), *GameDefaultMapValue);
	}

	UE_LOG(LogLabcraftStarterLab, Display, TEXT("=== Starter Lab Level Creation Complete ==="));
	return 0;
}