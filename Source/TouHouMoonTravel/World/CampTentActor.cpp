// Copyright TouHou MoonTravel. All Rights Reserved.

#include "World/CampTentActor.h"
#include "Core/MoonPixelArtSubsystem.h"
#include "ProceduralMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Materials/MaterialInstanceDynamic.h"

ACampTentActor::ACampTentActor()
{
	PrimaryActorTick.bCanEverTick = true;

	RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	SetRootComponent(RootScene);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MatFinder(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	// 48° 2D 立牌暖黄三角帐篷 + 跳动篝火炉
	TentCanopyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TentCanopyMesh"));
	TentCanopyMesh->SetupAttachment(RootScene);
	TentCanopyMesh->SetRelativeLocation(FVector(0.0f, -85.0f, 95.0f));
	TentCanopyMesh->SetRelativeScale3D(FVector(2.3f, 0.14f, 1.9f));
	TentCanopyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	TentCanopyMesh->SetCastShadow(false);
	if (CubeFinder.Succeeded()) TentCanopyMesh->SetStaticMesh(CubeFinder.Object);
	if (MatFinder.Succeeded()) TentCanopyMesh->SetMaterial(0, MatFinder.Object);

	StoveMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("StoveMesh"));
	StoveMesh->SetupAttachment(RootScene);
	StoveMesh->SetRelativeLocation(FVector(120.0f, 20.0f, 38.0f));
	StoveMesh->SetRelativeScale3D(FVector(0.75f, 0.12f, 0.75f));
	StoveMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	StoveMesh->SetCastShadow(false);
	if (CubeFinder.Succeeded()) StoveMesh->SetStaticMesh(CubeFinder.Object);
	if (MatFinder.Succeeded()) StoveMesh->SetMaterial(0, MatFinder.Object);

	CampfireLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("CampfireLight"));
	CampfireLight->SetupAttachment(RootScene);
	CampfireLight->SetRelativeLocation(FVector(120.0f, 115.0f, 120.0f));
	CampfireLight->bUseInverseSquaredFalloff = false;
	CampfireLight->LightFalloffExponent = 2.2f;
	CampfireLight->SetAttenuationRadius(960.0f);
	CampfireLight->SetLightColor(FLinearColor(1.0f, 0.56f, 0.22f));
	CampfireLight->SetIntensity(8.2f);
	CampfireLight->SetCastShadows(false);
	CampfireLight->SetVisibility(true);
}

void ACampTentActor::BeginPlay()
{
	Super::BeginPlay();

	if (auto* M1 = TentCanopyMesh->CreateAndSetMaterialInstanceDynamic(0))
	{
		M1->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.98f, 0.80f, 0.42f, 1.0f));
	}
	if (auto* M2 = StoveMesh->CreateAndSetMaterialInstanceDynamic(0))
	{
		M2->SetVectorParameterValue(TEXT("Color"), FLinearColor(1.0f, 0.40f, 0.14f, 1.0f));
	}

	if (UMoonPixelArtSubsystem* PixelSub = GetWorld()->GetSubsystem<UMoonPixelArtSubsystem>())
	{
		CampPixelSprite = PixelSub->CreatePixelSpriteQuad(
			this, RootScene, TEXT("CampPixelSprite"),
			TEXT("camp_tent.png"), 450.0f, 0.0f, true, false, FVector(20.0f, -45.0f, 10.0f));
		if (CampPixelSprite)
		{
			TentCanopyMesh->SetVisibility(false);
			StoveMesh->SetVisibility(false);
		}
	}
}

void ACampTentActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	FlickerTime += DeltaTime * 5.0f;
	if (CampfireLight)
	{
		// 烤团子炭火实时明暗跳动，照亮旁边玩家与小月兔的像素法线！
		const float Flicker = 8.2f + 1.8f * FMath::Sin(FlickerTime * 1.7f) + 0.9f * FMath::Cos(FlickerTime * 3.1f);
		CampfireLight->SetIntensity(Flicker);
	}
	if (CampPixelSprite)
	{
		const float CozyBreath = 1.0f + 0.015f * FMath::Sin(FlickerTime * 0.7f);
		CampPixelSprite->SetRelativeScale3D(FVector(1.0f, 1.0f, CozyBreath));
	}
	else
	{
		const float Pulse = 1.0f + 0.16f * FMath::Sin(FlickerTime);
		StoveMesh->SetRelativeScale3D(FVector(0.75f * Pulse, 0.12f, 0.75f * Pulse));
	}
}
