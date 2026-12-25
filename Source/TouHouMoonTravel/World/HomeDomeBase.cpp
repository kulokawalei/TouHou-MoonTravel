// Copyright TouHou MoonTravel. All Rights Reserved.

#include "World/HomeDomeBase.h"
#include "Core/MoonPixelArtSubsystem.h"
#include "ProceduralMeshComponent.h"
#include "Systems/TerminatorSubsystem.h"
#include "Systems/MoonAudioManager.h"
#include "Vehicle/LunarRover.h"
#include "Companion/MoonRabbitCompanion.h"
#include "Player/MoonTravelCharacter.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/World.h"

AHomeDomeBase::AHomeDomeBase()
{
	PrimaryActorTick.bCanEverTick = false;

	RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	SetRootComponent(RootScene);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MatFinder(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	// 48° 2D 纸片立牌温馨家园：暖黄弧形主穹顶 + 右侧樱粉女儿卧室 + 左侧翠绿发光温室 + 后方暖木观景茶室
	MainDomeMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MainDomeMesh"));
	MainDomeMesh->SetupAttachment(RootScene);
	MainDomeMesh->SetRelativeLocation(FVector(0.0f, -520.0f, 190.0f));
	MainDomeMesh->SetRelativeScale3D(FVector(6.4f, 0.16f, 3.8f));
	MainDomeMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	MainDomeMesh->SetCastShadow(false);
	if (CubeFinder.Succeeded()) MainDomeMesh->SetStaticMesh(CubeFinder.Object);
	if (MatFinder.Succeeded()) MainDomeMesh->SetMaterial(0, MatFinder.Object);

	RabbitBedroomMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RabbitBedroomMesh"));
	RabbitBedroomMesh->SetupAttachment(RootScene);
	RabbitBedroomMesh->SetRelativeLocation(FVector(490.0f, -500.0f, 145.0f));
	RabbitBedroomMesh->SetRelativeScale3D(FVector(3.0f, 0.14f, 2.9f));
	RabbitBedroomMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	RabbitBedroomMesh->SetCastShadow(false);
	if (CubeFinder.Succeeded()) RabbitBedroomMesh->SetStaticMesh(CubeFinder.Object);
	if (MatFinder.Succeeded()) RabbitBedroomMesh->SetMaterial(0, MatFinder.Object);

	GreenhouseMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GreenhouseMesh"));
	GreenhouseMesh->SetupAttachment(RootScene);
	GreenhouseMesh->SetRelativeLocation(FVector(-490.0f, -500.0f, 135.0f));
	GreenhouseMesh->SetRelativeScale3D(FVector(3.2f, 0.14f, 2.7f));
	GreenhouseMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GreenhouseMesh->SetCastShadow(false);
	if (CubeFinder.Succeeded()) GreenhouseMesh->SetStaticMesh(CubeFinder.Object);
	if (MatFinder.Succeeded()) GreenhouseMesh->SetMaterial(0, MatFinder.Object);

	TeaRoomMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TeaRoomMesh"));
	TeaRoomMesh->SetupAttachment(RootScene);
	TeaRoomMesh->SetRelativeLocation(FVector(0.0f, -740.0f, 260.0f));
	TeaRoomMesh->SetRelativeScale3D(FVector(4.6f, 0.14f, 2.6f));
	TeaRoomMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	TeaRoomMesh->SetCastShadow(false);
	if (CubeFinder.Succeeded()) TeaRoomMesh->SetStaticMesh(CubeFinder.Object);
	if (MatFinder.Succeeded()) TeaRoomMesh->SetMaterial(0, MatFinder.Object);

	WarmHomeLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("WarmHomeLight"));
	WarmHomeLight->SetupAttachment(RootScene);
	WarmHomeLight->SetRelativeLocation(FVector(0.0f, -340.0f, 340.0f));
	WarmHomeLight->bUseInverseSquaredFalloff = false;
	WarmHomeLight->LightFalloffExponent = 2.0f;
	WarmHomeLight->SetAttenuationRadius(1850.0f);
	WarmHomeLight->SetLightColor(FLinearColor(1.0f, 0.78f, 0.44f));
	WarmHomeLight->SetIntensity(7.5f);
	WarmHomeLight->SetCastShadows(false);
	WarmHomeLight->SetVisibility(true);
}

void AHomeDomeBase::BeginPlay()
{
	Super::BeginPlay();

	if (auto* M1 = MainDomeMesh->CreateAndSetMaterialInstanceDynamic(0))      M1->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.95f, 0.88f, 0.72f, 1.0f));
	if (auto* M2 = RabbitBedroomMesh->CreateAndSetMaterialInstanceDynamic(0)) M2->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.98f, 0.76f, 0.86f, 1.0f));
	if (auto* M3 = GreenhouseMesh->CreateAndSetMaterialInstanceDynamic(0))    M3->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.45f, 0.92f, 0.58f, 1.0f));
	if (auto* M4 = TeaRoomMesh->CreateAndSetMaterialInstanceDynamic(0))       M4->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.86f, 0.68f, 0.42f, 1.0f));

	if (UMoonPixelArtSubsystem* PixelSub = GetWorld()->GetSubsystem<UMoonPixelArtSubsystem>())
	{
		HomePixelSprite = PixelSub->CreatePixelSpriteQuad(
			this, RootScene, TEXT("HomePixelSprite"),
			TEXT("home_dome.png"), 1180.0f, 0.0f, true, false, FVector(0.0f, -540.0f, 10.0f));
	}

	RefreshHomeModules();

	if (UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>())
	{
		Sub->RegisterHomeDome(this);
	}
}

FText AHomeDomeBase::GetCurrentHomeTitle() const
{
	switch (HomeLevel)
	{
	case 0: return FText::FromString(TEXT("Lv.0 简陋月面避难所"));
	case 1: return FText::FromString(TEXT("Lv.1 扩展恒温月面小屋"));
	case 2: return FText::FromString(TEXT("Lv.2 附带女儿卧室的暖屋"));
	case 3: return FText::FromString(TEXT("Lv.3 月见草温室家园"));
	default: return FText::FromString(TEXT("Lv.4 晨昏线观星茶室之家（满级）"));
	}
}

FText AHomeDomeBase::GetNextUpgradePrompt() const
{
	const FString ExtraTea = (HomeLevel >= 3 && bGreenhouseHarvestReady) ? TEXT("  |  [E] 采收温室月见草 & 开家园茶会") : TEXT("  |  [E] 开家园小茶会");
	switch (HomeLevel)
	{
	case 0: return FText::FromString(TEXT("[U] 建设 Lv.1 车载恒温核心（消耗：合金x3 | 为月球车正式解锁移动温度保护带！）") + ExtraTea);
	case 1: return FText::FromString(TEXT("[U] 建设 Lv.2 女儿温馨卧室（消耗：合金x3 遗物x1 漂流物x1）") + ExtraTea);
	case 2: return FText::FromString(TEXT("[U] 建设 Lv.3 月见草发光温室（消耗：合金x4 遗物x2）") + ExtraTea);
	case 3: return FText::FromString(TEXT("[U] 建设 Lv.4 地球观景茶室（消耗：合金x5 遗物x2 漂流物x2）") + ExtraTea);
	default: return FText::FromString(TEXT("家园已满级！") + ExtraTea);
	}
}

FText AHomeDomeBase::TryUpgradeHome(AMoonTravelCharacter* Player)
{
	if (!Player) return FText::GetEmpty();

	int32 CostAlloy = 0, CostRelic = 0, CostDrift = 0;
	switch (HomeLevel)
	{
	case 0: CostAlloy = 3; CostRelic = 0; CostDrift = 0; break;
	case 1: CostAlloy = 3; CostRelic = 1; CostDrift = 1; break;
	case 2: CostAlloy = 4; CostRelic = 2; CostDrift = 0; break;
	case 3: CostAlloy = 5; CostRelic = 2; CostDrift = 2; break;
	default:
		return FText::FromString(TEXT("我们的月面家园已经非常温馨圆满啦！"));
	}

	if (!Player->Inventory.Spend(CostAlloy, CostRelic, CostDrift))
	{
		return FText::FromString(FString::Printf(TEXT("物资不足！需要 合金x%d、月都遗物x%d、幻想乡漂流物x%d，先开着车去晨昏线捡点宝贝吧~"), CostAlloy, CostRelic, CostDrift));
	}

	HomeLevel++;
	SafeRadius += 250.0f;
	RefreshHomeModules();

	if (UMoonAudioSubsystem* Audio = GetWorld()->GetSubsystem<UMoonAudioSubsystem>())
	{
		Audio->PlayBuildChord();
	}

	UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>();
	AMoonRabbitCompanion* Rabbit = Sub ? Sub->GetCompanion() : nullptr;

	FText ResultMsg;
	switch (HomeLevel)
	{
	case 1:
		if (Sub && Sub->GetRover()) Sub->GetRover()->UpgradeThermalField(680.0f);
		ResultMsg = FText::FromString(TEXT("家园升级至 Lv.1！正式为月球车加装了【移动恒温保护带 (6.8m)】，离开宜居带也不怕冷啦！"));
		break;
	case 2:
		if (Sub && Sub->GetRover()) Sub->GetRover()->UnlockLivingTrailer();
		ResultMsg = FText::FromString(TEXT("家园升级至 Lv.2！建好女儿卧室并同步点亮陆行舰 2F 中段【女儿樱粉卧室 & 照片墙】（随行油耗降至 ×1.25）！"));
		if (Rabbit && Rabbit->GrowthStage != ERabbitGrowthStage::NotFound)
		{
			Rabbit->AffectionPoints += 25;
			Rabbit->SayBubble(FText::FromString(TEXT("哇！不仅家里有房间，陆行舰二楼中间两扇蓝窗也亮成暖粉色啦！里面还有软软的小床~")), 8.5f);
		}
		break;
	case 3:
		bGreenhouseHarvestReady = true;
		Player->Inventory.DangoCount += 5;
		Player->Inventory.MoonHerbCount += 4;
		if (Sub && Sub->GetRover()) Sub->GetRover()->UnlockGreenhouseTrailer();
		ResultMsg = FText::FromString(TEXT("家园升级至 Lv.3！发光月见草温室落成，并同步改装陆行舰 2F 后段【车载微温室 & 扩容燃料舱】（上限 160%）！"));
		if (Rabbit && Rabbit->GrowthStage != ERabbitGrowthStage::NotFound)
		{
			Rabbit->AffectionPoints += 20;
			Rabbit->SayBubble(FText::FromString(TEXT("发光的小花在月球上开出来啦！以后每天我都帮你给它们浇水~")), 8.0f);
		}
		break;
	case 4:
		ResultMsg = FText::FromString(TEXT("家园满级 Lv.4！正对蓝色地球的观景茶室落成了，铃瑚和清兰也说以后会常来串门喝茶！"));
		if (Sub)
		{
			Sub->AddJournalEntry(
				FText::FromString(TEXT("满级家园 · 地球观景茶室落成")),
				FText::FromString(TEXT("从漏风的小月面避难所，到有女儿卧室、发光温室和地球观景茶室的家。今晚茶香四溢，地球在窗外蔚蓝得像梦一样。"))
			);
		}
		if (Rabbit && Rabbit->GrowthStage != ERabbitGrowthStage::NotFound)
		{
			Rabbit->AffectionPoints += 30;
			Rabbit->SayBubble(FText::FromString(TEXT("从荒凉的小避难所到有卧室、温室和茶室的家…谢谢你一直陪在我身边呀。")), 9.0f);
		}
		break;
	}

	if (Sub)
	{
		Sub->SaveJourneyToDisk(Player);
	}
	return ResultMsg;
}

FText AHomeDomeBase::InteractHomeTeaParty(AMoonTravelCharacter* Player)
{
	if (!Player) return FText::GetEmpty();

	UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>();
	AMoonRabbitCompanion* Rabbit = Sub ? Sub->GetCompanion() : nullptr;

	if (UMoonAudioSubsystem* Audio = GetWorld()->GetSubsystem<UMoonAudioSubsystem>())
	{
		Audio->PlayPetChime();
	}

	if (HomeLevel >= 3 && bGreenhouseHarvestReady)
	{
		bGreenhouseHarvestReady = false;
		Player->Inventory.MoonHerbCount += 3;
		Player->Inventory.DangoCount += 2;
		if (Rabbit && Rabbit->GrowthStage != ERabbitGrowthStage::NotFound)
		{
			Rabbit->AffectionPoints += 10;
			Rabbit->SayBubble(FText::FromString(TEXT("温室里的发光月见草又开花啦！我用它们泡了一壶热腾腾的月光花茶，快坐下来尝尝~")), 7.5f);
		}
		return FText::FromString(TEXT("在家园温室采收了月见草 x3、烤出月见团子 x2，并和女儿举办了温馨的家园茶会！"));
	}

	if (HomeLevel >= 4)
	{
		if (Sub)
		{
			Sub->BroadcastRadioMessage(
				FText::FromString(TEXT("【家园茶会访客 · 铃瑚 & 清兰】")),
				FText::FromString(TEXT("打扰啦！我们带了双份红豆团子来你们的新观景茶室串门！对着蓝色地球开茶会，连月之都的贵族都要羡慕死啦~"))
			);
		}
		if (Rabbit && Rabbit->GrowthStage != ERabbitGrowthStage::NotFound)
		{
			Rabbit->AffectionPoints += 8;
			Rabbit->SayBubble(FText::FromString(TEXT("家里越来越热闹啦，大家围着茶桌笑成一团的感觉真好呀~")), 7.0f);
		}
		return FText::FromString(TEXT("在地球观景茶室举办了满级家园小茶会！铃瑚与清兰也提着团子盒来串门了！"));
	}

	if (Rabbit && Rabbit->GrowthStage != ERabbitGrowthStage::NotFound)
	{
		Rabbit->AffectionPoints += 5;
		Rabbit->SayBubble(FText::FromString(TEXT("回到温暖的穹顶里泡杯热茶，比外面舒服多啦~ 等物资够了记得按 [U] 扩建我们的家哦！")), 6.5f);
	}
	return FText::FromString(TEXT("在家园穹顶里泡了杯热茶小憩片刻，宇航服热舒适度与月球车电量全满！"));
}

void AHomeDomeBase::OnNewCycleHomeRefresh(int32 NewCycleNumber)
{
	if (HomeLevel >= 3)
	{
		bGreenhouseHarvestReady = true;
	}
}

void AHomeDomeBase::ApplyLoadedHomeLevel(int32 LoadedLevel)
{
	HomeLevel = FMath::Clamp(LoadedLevel, 0, 4);
	SafeRadius = 1150.0f + HomeLevel * 250.0f;
	bGreenhouseHarvestReady = (HomeLevel >= 3);
	RefreshHomeModules();
}

void AHomeDomeBase::RefreshHomeModules()
{
	if (HomePixelSprite)
	{
		MainDomeMesh->SetVisibility(false);
		RabbitBedroomMesh->SetVisibility(false);
		GreenhouseMesh->SetVisibility(false);
		TeaRoomMesh->SetVisibility(false);

		const float ScaleFactor = 0.92f + HomeLevel * 0.08f;
		HomePixelSprite->SetRelativeScale3D(FVector(ScaleFactor, 1.0f, ScaleFactor));
	}
	else
	{
		RabbitBedroomMesh->SetVisibility(HomeLevel >= 2);
		GreenhouseMesh->SetVisibility(HomeLevel >= 3);
		TeaRoomMesh->SetVisibility(HomeLevel >= 4);
	}
	WarmHomeLight->SetAttenuationRadius(1850.0f + HomeLevel * 220.0f);
	WarmHomeLight->SetIntensity(7.2f + HomeLevel * 1.4f);
}
