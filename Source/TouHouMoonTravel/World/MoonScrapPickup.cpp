// Copyright TouHou MoonTravel. All Rights Reserved.

#include "World/MoonScrapPickup.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Materials/MaterialInstanceDynamic.h"

AMoonScrapPickup::AMoonScrapPickup()
{
	PrimaryActorTick.bCanEverTick = true;

	RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	SetRootComponent(RootScene);

	VisualMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("VisualMesh"));
	VisualMesh->SetupAttachment(RootScene);
	VisualMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	VisualMesh->SetRelativeScale3D(FVector(0.55f, 0.55f, 0.55f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		VisualMesh->SetStaticMesh(CubeMesh.Object);
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BasicMat(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (BasicMat.Succeeded())
	{
		VisualMesh->SetMaterial(0, BasicMat.Object);
	}

	GlowLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("GlowLight"));
	GlowLight->SetupAttachment(VisualMesh);
	GlowLight->SetIntensity(2200.0f);
	GlowLight->SetAttenuationRadius(320.0f);
}

void AMoonScrapPickup::BeginPlay()
{
	Super::BeginPlay();
	BaseZ = GetActorLocation().Z;
	FloatTime = FMath::FRandRange(0.0f, 6.28f);
	RefreshVisualColor();
}

void AMoonScrapPickup::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (bCollected)
	{
		return;
	}

	FloatTime += DeltaTime * 2.2f;
	FVector Loc = GetActorLocation();
	Loc.Z = BaseZ + FMath::Sin(FloatTime) * 10.0f;
	SetActorLocation(Loc);

	VisualMesh->AddLocalRotation(FRotator(0.0f, 45.0f * DeltaTime, 15.0f * DeltaTime));
}

void AMoonScrapPickup::ConfigureScrap(EScrapCategory InCategory, const FText& InName, const FText& InComment, int32 InQuantity)
{
	Category = InCategory;
	ItemName = InName;
	RabbitComment = InComment;
	Quantity = InQuantity;
	RefreshVisualColor();
}

void AMoonScrapPickup::Collect()
{
	bCollected = true;
	SetActorHiddenInGame(true);
	SetActorTickEnabled(false);
}

void AMoonScrapPickup::RespawnForNewCycle()
{
	bCollected = false;
	SetActorHiddenInGame(false);
	SetActorTickEnabled(true);
}

void AMoonScrapPickup::RefreshVisualColor()
{
	FLinearColor Color(0.68f, 0.74f, 0.80f, 1.0f);
	FVector Scale(0.55f, 0.55f, 0.45f);

	switch (Category)
	{
	case EScrapCategory::BasicAlloy:
		Color = FLinearColor(0.55f, 0.72f, 0.88f, 1.0f);
		break;
	case EScrapCategory::MoonCapitalRelic:
		Color = FLinearColor(0.95f, 0.85f, 0.42f, 1.0f); // 月都金玉色
		Scale = FVector(0.62f, 0.62f, 0.62f);
		break;
	case EScrapCategory::GensokyoDrift:
		Color = FLinearColor(0.96f, 0.35f, 0.62f, 1.0f); // 隙间樱紫色
		Scale = FVector(0.66f, 0.45f, 0.66f);
		break;
	}

	VisualMesh->SetRelativeScale3D(Scale);
	if (UMaterialInstanceDynamic* MID = VisualMesh->CreateAndSetMaterialInstanceDynamic(0))
	{
		MID->SetVectorParameterValue(TEXT("Color"), Color);
	}
	if (GlowLight)
	{
		GlowLight->SetLightColor(Color);
	}
}
