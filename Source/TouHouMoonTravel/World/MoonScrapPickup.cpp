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

	// 纯 2D 扁平菱形拾荒物占位图块（无 3D 阴影，旋转呼吸极醒目！）
	VisualMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("VisualMesh"));
	VisualMesh->SetupAttachment(RootScene);
	VisualMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	VisualMesh->SetCastShadow(false);
	VisualMesh->SetRelativeScale3D(FVector(0.75f, 0.75f, 0.05f));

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
	GlowLight->SetVisibility(false);
}

void AMoonScrapPickup::BeginPlay()
{
	Super::BeginPlay();
	BaseZ = 18.0f;
	FloatTime = FMath::FRandRange(0.0f, 6.28f);
	RefreshVisualColor();
}

void AMoonScrapPickup::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (bCollected) return;

	FloatTime += DeltaTime * 3.0f;
	const float Pulse = 1.0f + 0.14f * FMath::Sin(FloatTime);
	const float BaseSize = (Category == EScrapCategory::BasicAlloy) ? 0.72f : 0.88f;
	VisualMesh->SetRelativeScale3D(FVector(BaseSize * Pulse, BaseSize * Pulse, 0.05f));
	VisualMesh->AddLocalRotation(FRotator(0.0f, 55.0f * DeltaTime, 0.0f));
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
	FLinearColor Color(0.55f, 0.78f, 0.96f, 1.0f);
	switch (Category)
	{
	case EScrapCategory::BasicAlloy:       Color = FLinearColor(0.50f, 0.80f, 0.98f, 1.0f); break; // 淡蓝菱形合金
	case EScrapCategory::MoonCapitalRelic: Color = FLinearColor(1.0f, 0.86f, 0.32f, 1.0f); break;  // 金黄月都遗物
	case EScrapCategory::GensokyoDrift:    Color = FLinearColor(1.0f, 0.38f, 0.68f, 1.0f); break;  // 樱紫幻想乡漂流物
	}

	if (UMaterialInstanceDynamic* MID = VisualMesh->CreateAndSetMaterialInstanceDynamic(0))
	{
		MID->SetVectorParameterValue(TEXT("Color"), Color);
	}
}
