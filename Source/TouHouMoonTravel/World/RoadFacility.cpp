// Copyright TouHou MoonTravel. All Rights Reserved.

#include "World/RoadFacility.h"
#include "Systems/TerminatorSubsystem.h"
#include "Vehicle/LunarRover.h"
#include "Companion/MoonRabbitCompanion.h"
#include "Player/MoonTravelCharacter.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/World.h"

ARoadFacility::ARoadFacility()
{
	PrimaryActorTick.bCanEverTick = false;

	RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	SetRootComponent(RootScene);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MatFinder(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	BaseMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BaseMesh"));
	BaseMesh->SetupAttachment(RootScene);
	BaseMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (CylFinder.Succeeded()) BaseMesh->SetStaticMesh(CylFinder.Object);
	if (MatFinder.Succeeded()) BaseMesh->SetMaterial(0, MatFinder.Object);

	TopAccentMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TopAccentMesh"));
	TopAccentMesh->SetupAttachment(RootScene);
	TopAccentMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (CubeFinder.Succeeded()) TopAccentMesh->SetStaticMesh(CubeFinder.Object);
	if (MatFinder.Succeeded()) TopAccentMesh->SetMaterial(0, MatFinder.Object);

	AreaRingMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("AreaRingMesh"));
	AreaRingMesh->SetupAttachment(RootScene);
	AreaRingMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 2.0f));
	AreaRingMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (CylFinder.Succeeded()) AreaRingMesh->SetStaticMesh(CylFinder.Object);
	if (MatFinder.Succeeded()) AreaRingMesh->SetMaterial(0, MatFinder.Object);

	FacilityLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("FacilityLight"));
	FacilityLight->SetupAttachment(RootScene);
	FacilityLight->SetRelativeLocation(FVector(0.0f, 0.0f, 210.0f));
	FacilityLight->SetIntensity(8500.0f);
	FacilityLight->SetAttenuationRadius(900.0f);
}

void ARoadFacility::BeginPlay()
{
	Super::BeginPlay();
	RebuildVisualForType();

	if (UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>())
	{
		Sub->RegisterFacility(this);
	}
}

void ARoadFacility::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		if (UTerminatorSubsystem* Sub = World->GetSubsystem<UTerminatorSubsystem>())
		{
			Sub->UnregisterFacility(this);
		}
	}
	Super::EndPlay(EndPlayReason);
}

void ARoadFacility::InitializeFacility(EFacilityType InType, int32 InBuiltCycle)
{
	FacilityType = InType;
	BuiltAtCycle = InBuiltCycle;
	bHasPendingReward = (InType == EFacilityType::SolarCharger);
	RebuildVisualForType();
}

void ARoadFacility::OnNewCyclePassed(int32 NewCycleNumber)
{
	switch (FacilityType)
	{
	case EFacilityType::SolarCharger:
	case EFacilityType::MagneticBin:
	case EFacilityType::MiniTorii:
	case EFacilityType::DangoExchangeBox:
		bHasPendingReward = true;
		break;
	default:
		break;
	}
}

FText ARoadFacility::InteractWithFacility(AMoonTravelCharacter* Player)
{
	if (!Player)
	{
		return FText::GetEmpty();
	}

	UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>();
	AMoonRabbitCompanion* Rabbit = Sub ? Sub->GetCompanion() : nullptr;

	switch (FacilityType)
	{
	case EFacilityType::ThermalBeacon:
		return FText::FromString(TEXT("暖阳恒温灯塔正散发着安心的橙光，帮你驱散了月面严寒。"));

	case EFacilityType::SolarCharger:
		if (Sub && Sub->GetRover())
		{
			Sub->GetRover()->RechargeBattery(100.0f);
			bHasPendingReward = false;
			return FText::FromString(TEXT("月昼蓄能桩将满满的太阳能量注入了月球车！电量已恢复 100%！"));
		}
		break;

	case EFacilityType::MagneticBin:
		if (bHasPendingReward)
		{
			bHasPendingReward = false;
			Player->Inventory.BasicAlloy += 3;
			Player->Inventory.MoonCapitalRelic += 1;
			if (Rabbit) Rabbit->NotifyCoopAction(TEXT("开启磁力拾荒箱收菜"));
			return FText::FromString(TEXT("从磁力拾荒箱收获：月面合金废料 x3、月之都旧遗物 x1！"));
		}
		return FText::FromString(TEXT("磁力箱正在安静吸附周围的零件，等下一圈路过就装满啦~"));

	case EFacilityType::PhotoStand:
		PhotoCount++;
		Player->TakePolaroidPhoto(true);
		return FText::FromString(FString::Printf(TEXT("咔嚓！在这个固定机位拍下了第 %d 张成长合影！"), PhotoCount));

	case EFacilityType::StargazeBench:
		if (Rabbit && Rabbit->GrowthStage != ERabbitGrowthStage::NotFound)
		{
			const FText BenchLine = (Rabbit->GrowthStage == ERabbitGrowthStage::BabyRabbit)
				? FText::FromString(TEXT("坐在观星长椅上晃着够不到地的小脚丫：“地球真像一颗发光的蓝玻璃珠呀~”"))
				: FText::FromString(TEXT("再次并肩坐在观星长椅上，她笑着说：“脚终于稳稳踩到地面啦，时间过得真温柔呢。”"));
			Rabbit->SayBubble(BenchLine, 7.5f);
			Rabbit->AffectionPoints += 8;
			return BenchLine;
		}
		return FText::FromString(TEXT("在观星长椅上坐了一会儿，静静眺望悬在漆黑天幕中的蓝色地球。"));

	case EFacilityType::MiniTorii:
		if (bHasPendingReward)
		{
			bHasPendingReward = false;
			Player->Inventory.GensokyoDrift += 2;
			Player->Inventory.DangoCount += 1;
			return FText::FromString(TEXT("微型月面鸟居稳固了隙间！在鸟居下捡到：幻想乡漂流物 x2，还有一颗不知谁放的供品团子！"));
		}
		return FText::FromString(TEXT("红白小鸟居安静伫立在月尘中，下一圈回来会吸引来新的幻想乡漂流物哦。"));

	case EFacilityType::RadioRelay:
		if (Sub)
		{
			Sub->BroadcastRadioMessage(
				FText::FromString(TEXT("【月兔中继电波 · 铃仙】")),
				FText::FromString(TEXT("信号好清晰呀！永琳师父让我转告你，月面温差大，别忘了常给小月兔煮点热茶喝哦~"))
			);
		}
		return FText::FromString(TEXT("校准了月兔波动中继天线，收到来自地球永远亭的清晰电波！"));

	case EFacilityType::DangoExchangeBox:
		if (bHasPendingReward)
		{
			bHasPendingReward = false;
			Player->Inventory.DangoCount += 3;
			Player->Inventory.GensokyoDrift += 1;
			if (Sub)
			{
				Sub->BroadcastRadioMessage(
					FText::FromString(TEXT("【手写便签 · 铃瑚 & 清兰】")),
					FText::FromString(TEXT("废品我们收下啦！给你家小可爱留了 3 串刚烤好的特制月见团子和一份小礼物~"))
				);
			}
			return FText::FromString(TEXT("打开兔耳信箱：收到铃瑚与清兰留下的月见团子 x3、神秘小礼物 x1！"));
		}
		if (Player->Inventory.BasicAlloy >= 1)
		{
			Player->Inventory.BasicAlloy -= 1;
			return FText::FromString(TEXT("往交换箱放入了 1 份合金废料，下一圈路过时就能收到玉兔前辈的回礼啦！"));
		}
		return FText::FromString(TEXT("无人团子交换箱空空的，放点废料进去，下圈铃瑚和清兰会来交换哦~"));
	}

	return FText::GetEmpty();
}

FText ARoadFacility::GetInteractPrompt() const
{
	const FFacilityRecipe Recipe = MoonTravelText::GetFacilityRecipe(FacilityType);
	if (bHasPendingReward)
	{
		return FText::FromString(FString::Printf(TEXT("[E] 收获 · %s（有跨圈新成果！）"), *Recipe.DisplayName.ToString()));
	}
	return FText::FromString(FString::Printf(TEXT("[E] 交互 · %s"), *Recipe.DisplayName.ToString()));
}

void ARoadFacility::RebuildVisualForType()
{
	const FFacilityRecipe Recipe = MoonTravelText::GetFacilityRecipe(FacilityType);

	// 根据设施类型定制清晰可辨的白模造型
	AreaRingMesh->SetVisibility(false);

	switch (FacilityType)
	{
	case EFacilityType::ThermalBeacon:
		EffectRadius = 760.0f;
		BaseMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 110.0f));
		BaseMesh->SetRelativeScale3D(FVector(0.45f, 0.45f, 2.2f));
		TopAccentMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 235.0f));
		TopAccentMesh->SetRelativeScale3D(FVector(0.75f, 0.75f, 0.55f));
		AreaRingMesh->SetVisibility(true);
		AreaRingMesh->SetRelativeScale3D(FVector(EffectRadius / 50.0f, EffectRadius / 50.0f, 0.012f));
		break;

	case EFacilityType::MiniTorii:
		BaseMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 105.0f));
		BaseMesh->SetRelativeScale3D(FVector(0.26f, 1.55f, 2.1f));
		TopAccentMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 225.0f));
		TopAccentMesh->SetRelativeScale3D(FVector(0.35f, 2.35f, 0.28f));
		break;

	case EFacilityType::StargazeBench:
		BaseMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 38.0f));
		BaseMesh->SetRelativeScale3D(FVector(1.85f, 0.72f, 0.35f));
		TopAccentMesh->SetRelativeLocation(FVector(0.0f, -32.0f, 75.0f));
		TopAccentMesh->SetRelativeScale3D(FVector(1.85f, 0.14f, 0.52f));
		break;

	case EFacilityType::RadioRelay:
		BaseMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 150.0f));
		BaseMesh->SetRelativeScale3D(FVector(0.24f, 0.24f, 3.0f));
		TopAccentMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 305.0f));
		TopAccentMesh->SetRelativeScale3D(FVector(1.2f, 0.22f, 0.65f));
		break;

	default:
		BaseMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 75.0f));
		BaseMesh->SetRelativeScale3D(FVector(0.85f, 0.85f, 1.45f));
		TopAccentMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 165.0f));
		TopAccentMesh->SetRelativeScale3D(FVector(0.95f, 0.95f, 0.35f));
		break;
	}

	if (UMaterialInstanceDynamic* BaseMID = BaseMesh->CreateAndSetMaterialInstanceDynamic(0))
	{
		BaseMID->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.32f, 0.35f, 0.42f, 1.0f));
	}
	if (UMaterialInstanceDynamic* TopMID = TopAccentMesh->CreateAndSetMaterialInstanceDynamic(0))
	{
		TopMID->SetVectorParameterValue(TEXT("Color"), Recipe.AccentColor);
	}
	if (UMaterialInstanceDynamic* RingMID = AreaRingMesh->CreateAndSetMaterialInstanceDynamic(0))
	{
		RingMID->SetVectorParameterValue(TEXT("Color"), Recipe.AccentColor);
	}
	if (FacilityLight)
	{
		FacilityLight->SetLightColor(Recipe.AccentColor);
	}
}
