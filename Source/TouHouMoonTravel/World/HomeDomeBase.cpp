// Copyright TouHou MoonTravel. All Rights Reserved.

#include "World/HomeDomeBase.h"
#include "Systems/TerminatorSubsystem.h"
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

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereFinder(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MatFinder(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	MainDomeMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MainDomeMesh"));
	MainDomeMesh->SetupAttachment(RootScene);
	MainDomeMesh->SetRelativeLocation(FVector(0.0f, -520.0f, 0.0f));
	MainDomeMesh->SetRelativeScale3D(FVector(6.5f, 6.5f, 4.2f));
	if (SphereFinder.Succeeded()) MainDomeMesh->SetStaticMesh(SphereFinder.Object);
	if (MatFinder.Succeeded()) MainDomeMesh->SetMaterial(0, MatFinder.Object);

	RabbitBedroomMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RabbitBedroomMesh"));
	RabbitBedroomMesh->SetupAttachment(RootScene);
	RabbitBedroomMesh->SetRelativeLocation(FVector(420.0f, -560.0f, 110.0f));
	RabbitBedroomMesh->SetRelativeScale3D(FVector(2.8f, 2.4f, 2.2f));
	if (CubeFinder.Succeeded()) RabbitBedroomMesh->SetStaticMesh(CubeFinder.Object);
	if (MatFinder.Succeeded()) RabbitBedroomMesh->SetMaterial(0, MatFinder.Object);

	GreenhouseMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GreenhouseMesh"));
	GreenhouseMesh->SetupAttachment(RootScene);
	GreenhouseMesh->SetRelativeLocation(FVector(-420.0f, -560.0f, 90.0f));
	GreenhouseMesh->SetRelativeScale3D(FVector(3.1f, 2.5f, 2.1f));
	if (SphereFinder.Succeeded()) GreenhouseMesh->SetStaticMesh(SphereFinder.Object);
	if (MatFinder.Succeeded()) GreenhouseMesh->SetMaterial(0, MatFinder.Object);

	TeaRoomMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TeaRoomMesh"));
	TeaRoomMesh->SetupAttachment(RootScene);
	TeaRoomMesh->SetRelativeLocation(FVector(0.0f, -940.0f, 130.0f));
	TeaRoomMesh->SetRelativeScale3D(FVector(4.2f, 2.4f, 2.5f));
	if (CubeFinder.Succeeded()) TeaRoomMesh->SetStaticMesh(CubeFinder.Object);
	if (MatFinder.Succeeded()) TeaRoomMesh->SetMaterial(0, MatFinder.Object);

	WarmHomeLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("WarmHomeLight"));
	WarmHomeLight->SetupAttachment(RootScene);
	WarmHomeLight->SetRelativeLocation(FVector(0.0f, -240.0f, 420.0f));
	WarmHomeLight->SetLightColor(FLinearColor(1.0f, 0.74f, 0.36f));
	WarmHomeLight->SetIntensity(36000.0f);
	WarmHomeLight->SetAttenuationRadius(2400.0f);
}

void AHomeDomeBase::BeginPlay()
{
	Super::BeginPlay();

	if (UMaterialInstanceDynamic* M1 = MainDomeMesh->CreateAndSetMaterialInstanceDynamic(0))
	{
		M1->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.95f, 0.88f, 0.72f, 1.0f));
	}
	if (UMaterialInstanceDynamic* M2 = RabbitBedroomMesh->CreateAndSetMaterialInstanceDynamic(0))
	{
		M2->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.98f, 0.76f, 0.86f, 1.0f)); // 温馨樱粉女儿卧室
	}
	if (UMaterialInstanceDynamic* M3 = GreenhouseMesh->CreateAndSetMaterialInstanceDynamic(0))
	{
		M3->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.45f, 0.92f, 0.58f, 1.0f)); // 发光月见草温室
	}
	if (UMaterialInstanceDynamic* M4 = TeaRoomMesh->CreateAndSetMaterialInstanceDynamic(0))
	{
		M4->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.86f, 0.68f, 0.42f, 1.0f)); // 暖木观景茶室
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
	switch (HomeLevel)
	{
	case 0: return FText::FromString(TEXT("[U] 建设 Lv.1 扩展恒温核心（消耗：合金x3 | 效果：扩大月球车恒温罩）"));
	case 1: return FText::FromString(TEXT("[U] 建设 Lv.2 女儿温馨卧室（消耗：合金x3 遗物x1 漂流物x1）"));
	case 2: return FText::FromString(TEXT("[U] 建设 Lv.3 月见草发光温室（消耗：合金x4 遗物x2）"));
	case 3: return FText::FromString(TEXT("[U] 建设 Lv.4 地球观景茶室（消耗：合金x5 遗物x2 漂流物x2）"));
	default: return FText::FromString(TEXT("家园已全部建设完成！随时可以和女儿在茶室看地球~"));
	}
}

FText AHomeDomeBase::TryUpgradeHome(AMoonTravelCharacter* Player)
{
	if (!Player)
	{
		return FText::GetEmpty();
	}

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

	UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>();
	AMoonRabbitCompanion* Rabbit = Sub ? Sub->GetCompanion() : nullptr;

	FText ResultMsg;
	switch (HomeLevel)
	{
	case 1:
		if (Sub && Sub->GetRover()) Sub->GetRover()->UpgradeThermalField(240.0f);
		ResultMsg = FText::FromString(TEXT("家园升级至 Lv.1！恒温核心扩建完成，月球车的恒温保护罩变得更大啦！"));
		break;
	case 2:
		ResultMsg = FText::FromString(TEXT("家园升级至 Lv.2！建好了女儿的专属小卧室，里面铺上了软毯和幻想乡布偶！"));
		if (Rabbit && Rabbit->GrowthStage != ERabbitGrowthStage::NotFound)
		{
			Rabbit->AffectionPoints += 25;
			Rabbit->SayBubble(FText::FromString(TEXT("这是…给我的房间吗？！还有软绵绵的小床！谢谢你…这是我最喜欢的家！")), 8.5f);
		}
		break;
	case 3:
		Player->Inventory.DangoCount += 5;
		ResultMsg = FText::FromString(TEXT("家园升级至 Lv.3！发光月见草温室落成，收获了 5 份新鲜月见团子！"));
		if (Rabbit && Rabbit->GrowthStage != ERabbitGrowthStage::NotFound)
		{
			Rabbit->AffectionPoints += 20;
			Rabbit->SayBubble(FText::FromString(TEXT("发光的小花在月球上开出来啦！以后每天我都帮你给它们浇水~")), 8.0f);
		}
		break;
	case 4:
		ResultMsg = FText::FromString(TEXT("家园满级 Lv.4！正对蓝色地球的观景茶室落成了，欢迎常回家喝茶！"));
		if (Rabbit && Rabbit->GrowthStage != ERabbitGrowthStage::NotFound)
		{
			Rabbit->AffectionPoints += 30;
			Rabbit->SayBubble(FText::FromString(TEXT("从荒凉的小避难所到有卧室、温室和茶室的家…谢谢你一直陪在我身边呀。")), 9.0f);
		}
		break;
	}

	return ResultMsg;
}

void AHomeDomeBase::RefreshHomeModules()
{
	RabbitBedroomMesh->SetVisibility(HomeLevel >= 2);
	GreenhouseMesh->SetVisibility(HomeLevel >= 3);
	TeaRoomMesh->SetVisibility(HomeLevel >= 4);
	WarmHomeLight->SetIntensity(36000.0f + HomeLevel * 9000.0f);
}
