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

	static ConstructorHelpers::FObjectFinder<UStaticMesh> ConeFinder(TEXT("/Engine/BasicShapes/Cone.Cone"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MatFinder(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	TentCanopyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TentCanopyMesh"));
	TentCanopyMesh->SetupAttachment(RootScene);
	TentCanopyMesh->SetRelativeLocation(FVector(0.0f, -110.0f, 95.0f));
	TentCanopyMesh->SetRelativeScale3D(FVector(2.2f, 2.2f, 1.9f));
	TentCanopyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (ConeFinder.Succeeded()) TentCanopyMesh->SetStaticMesh(ConeFinder.Object);
	if (MatFinder.Succeeded()) TentCanopyMesh->SetMaterial(0, MatFinder.Object);

	StoveMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("StoveMesh"));
	StoveMesh->SetupAttachment(RootScene);
	StoveMesh->SetRelativeLocation(FVector(110.0f, 30.0f, 28.0f));
	StoveMesh->SetRelativeScale3D(FVector(0.65f, 0.65f, 0.55f));
	StoveMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (CylFinder.Succeeded()) StoveMesh->SetStaticMesh(CylFinder.Object);
	if (MatFinder.Succeeded()) StoveMesh->SetMaterial(0, MatFinder.Object);

	CampfireLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("CampfireLight"));
	CampfireLight->SetupAttachment(RootScene);
	CampfireLight->SetRelativeLocation(FVector(110.0f, 30.0f, 110.0f));
	CampfireLight->SetLightColor(FLinearColor(1.0f, 0.62f, 0.24f));
	CampfireLight->SetIntensity(16000.0f);
	CampfireLight->SetAttenuationRadius(1100.0f);
}

void ACampTentActor::BeginPlay()
{
	Super::BeginPlay();

	if (auto* M1 = TentCanopyMesh->CreateAndSetMaterialInstanceDynamic(0))
	{
		M1->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.96f, 0.78f, 0.44f, 1.0f));
	}
	if (auto* M2 = StoveMesh->CreateAndSetMaterialInstanceDynamic(0))
	{
		M2->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.95f, 0.36f, 0.14f, 1.0f));
	}
}

void ACampTentActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	FlickerTime += DeltaTime * 5.2f;
	if (CampfireLight)
	{
		CampfireLight->SetIntensity(15000.0f + FMath::Sin(FlickerTime) * 2600.0f + FMath::Cos(FlickerTime * 1.7f) * 1400.0f);
	}
}
