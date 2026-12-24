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

	// 48° 俯斜镜头下竖立的 2D 发光菱形纸片拾荒物，上下轻轻悬浮呼吸！
	VisualMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("VisualMesh"));
	VisualMesh->SetupAttachment(RootScene);
	VisualMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	VisualMesh->SetCastShadow(false);
	VisualMesh->SetRelativeScale3D(FVector(0.68f, 0.08f, 0.68f));
	VisualMesh->SetRelativeRotation(FRotator(0.0f, 0.0f, 45.0f));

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
	BaseZ = 58.0f;
	FloatTime = FMath::FRandRange(0.0f, 6.28f);
	RefreshVisualColor();
}

void AMoonScrapPickup::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (bCollected) return;

	FloatTime += DeltaTime * 2.8f;
	FVector Loc = GetActorLocation();
	Loc.Z = BaseZ + FMath::Sin(FloatTime) * 14.0f;
	SetActorLocation(Loc);

	const float Pulse = 1.0f + 0.10f * FMath::Cos(FloatTime);
	const float BaseSize = (Category == EScrapCategory::BasicAlloy) ? 0.64f : 0.78f;
	VisualMesh->SetRelativeScale3D(FVector(BaseSize * Pulse, 0.08f, BaseSize * Pulse));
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
