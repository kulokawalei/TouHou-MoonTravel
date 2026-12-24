// Copyright TouHou MoonTravel. All Rights Reserved.

#include "World/CampTentActor.h"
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

	// 纯 2D 扁平暖黄帐篷 + 呼吸篝火圆炉占位美术
	TentCanopyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TentCanopyMesh"));
	TentCanopyMesh->SetupAttachment(RootScene);
	TentCanopyMesh->SetRelativeLocation(FVector(0.0f, -95.0f, 18.0f));
	TentCanopyMesh->SetRelativeScale3D(FVector(2.3f, 1.8f, 0.05f));
	TentCanopyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	TentCanopyMesh->SetCastShadow(false);
	if (CubeFinder.Succeeded()) TentCanopyMesh->SetStaticMesh(CubeFinder.Object);
	if (MatFinder.Succeeded()) TentCanopyMesh->SetMaterial(0, MatFinder.Object);

	StoveMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("StoveMesh"));
	StoveMesh->SetupAttachment(RootScene);
	StoveMesh->SetRelativeLocation(FVector(120.0f, 25.0f, 20.0f));
	StoveMesh->SetRelativeScale3D(FVector(0.95f, 0.95f, 0.05f));
	StoveMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	StoveMesh->SetCastShadow(false);
	if (CylFinder.Succeeded()) StoveMesh->SetStaticMesh(CylFinder.Object);
	if (MatFinder.Succeeded()) StoveMesh->SetMaterial(0, MatFinder.Object);

	CampfireLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("CampfireLight"));
	CampfireLight->SetupAttachment(RootScene);
	CampfireLight->SetVisibility(false);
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
}

void ACampTentActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	FlickerTime += DeltaTime * 5.0f;
	const float Pulse = 1.0f + 0.16f * FMath::Sin(FlickerTime);
	StoveMesh->SetRelativeScale3D(FVector(0.95f * Pulse, 0.95f * Pulse, 0.05f));
}
