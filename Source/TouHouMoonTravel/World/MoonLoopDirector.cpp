// Copyright TouHou MoonTravel. All Rights Reserved.

#include "World/MoonLoopDirector.h"
#include "Systems/TerminatorSubsystem.h"
#include "Vehicle/LunarRover.h"
#include "Companion/MoonRabbitCompanion.h"
#include "World/HomeDomeBase.h"
#include "World/MoonScrapPickup.h"
#include "World/RoadFacility.h"
#include "Components/StaticMeshComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"
#include "Engine/World.h"

AMoonLoopDirector::AMoonLoopDirector()
{
	PrimaryActorTick.bCanEverTick = true;

	RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	SetRootComponent(RootScene);
}

void AMoonLoopDirector::BeginPlay()
{
	Super::BeginPlay();

	// 隐藏默认空模板自带的小块地板，避免与我们的 250m 月面跑道重叠闪烁
	for (TActorIterator<AStaticMeshActor> It(GetWorld()); It; ++It)
	{
		AStaticMeshActor* MeshActor = *It;
		if (MeshActor && MeshActor->GetName().Contains(TEXT("Floor")))
		{
			MeshActor->SetActorHiddenInGame(true);
			MeshActor->SetActorEnableCollision(false);
		}
	}

	BuildMoonSurfaceAndLines();
	SpawnCoreActors();
	SpawnSegmentScrapsAndLandmarks();

	if (UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>())
	{
		Sub->OnCycleCompleted.AddDynamic(this, &AMoonLoopDirector::HandleCycleCompleted);
	}
}

void AMoonLoopDirector::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>();
	if (!Sub)
	{
		return;
	}

	// 让遥远北天幕的蓝色地球缓慢跟着玩家水平视差移动，永远像挂在月球地平线上
	if (BlueEarthMesh && Sub->GetRover())
	{
		const float RoverX = Sub->GetRover()->GetActorLocation().X;
		BlueEarthMesh->SetWorldLocation(FVector(RoverX + 2600.0f, -9200.0f, 3400.0f));
		BlueEarthMesh->AddLocalRotation(FRotator(0.0f, 3.5f * DeltaTime, 0.0f));

		// 触发路段特色东方彩蛋电波
		const EMoonLoopSegment Seg = Sub->GetSegmentAtX(RoverX);
		if (!bTriggeredDangoStallEvent && Seg == EMoonLoopSegment::JadeRabbitRuins)
		{
			bTriggeredDangoStallEvent = true;
			Sub->BroadcastRadioMessage(
				FText::FromString(TEXT("【玉兔捣药场遗迹 · 铃瑚 & 清兰】")),
				FText::FromString(TEXT("嗨——那边开房车的旅人！前面是我们的月面团子补给站！顺手在路边建个【无人团子交换箱】，下圈路过给你留特大号团子哦~"))
			);
		}
		else if (!bTriggeredMaribelCliffEvent && Seg == EMoonLoopSegment::RainbowBayCliff)
		{
			bTriggeredMaribelCliffEvent = true;
			Sub->BroadcastRadioMessage(
				FText::FromString(TEXT("【虹湾观星崖 · 秘封俱乐部残影】")),
				FText::FromString(TEXT("莲子：“梅莉你看，晨昏线上的蓝地球和车灯连成了一条星河呢。” ——留下一盘旧观测站磁带，按 [R] 试试切歌吧！"))
			);
		}
	}
}

UStaticMeshComponent* AMoonLoopDirector::AddColoredBox(const FName& Name, const FVector& Loc, const FVector& Scale, const FLinearColor& Color, bool bEnableCollision)
{
	UStaticMesh* CubeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UMaterialInterface* BasicMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	UStaticMeshComponent* Comp = NewObject<UStaticMeshComponent>(this, Name);
	Comp->SetupAttachment(RootScene);
	Comp->SetStaticMesh(CubeMesh);
	Comp->SetMaterial(0, BasicMat);
	Comp->SetWorldLocation(Loc);
	Comp->SetWorldScale3D(Scale);
	Comp->SetCollisionEnabled(bEnableCollision ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
	Comp->SetCollisionResponseToAllChannels(bEnableCollision ? ECR_Block : ECR_Ignore);
	Comp->RegisterComponent();

	if (UMaterialInstanceDynamic* MID = Comp->CreateAndSetMaterialInstanceDynamic(0))
	{
		MID->SetVectorParameterValue(TEXT("Color"), Color);
	}
	return Comp;
}

void AMoonLoopDirector::BuildMoonSurfaceAndLines()
{
	UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>();
	const float LoopLen = Sub ? Sub->LoopLength : 25000.0f;
	const float HalfY = Sub ? Sub->MapHalfWidthY : 2600.0f;

	const float TotalLenX = LoopLen + 3600.0f;
	const float CenterX = LoopLen * 0.5f;

	// 1. 整条环月月面地表（顶面精确位于 Z = 0）
	AddColoredBox(TEXT("MoonSurfaceFloor"),
		FVector(CenterX, 0.0f, -50.0f),
		FVector(TotalLenX / 100.0f, (HalfY * 2.4f) / 100.0f, 1.0f),
		FLinearColor(0.24f, 0.25f, 0.29f, 1.0f),
		true);

	// 2. 中央深色公路路面
	AddColoredBox(TEXT("RoverRoadSurface"),
		FVector(CenterX, 0.0f, 1.0f),
		FVector(TotalLenX / 100.0f, 2.5f, 0.03f),
		FLinearColor(0.14f, 0.15f, 0.19f, 1.0f),
		false);

	// 3. 1:1 还原手绘概念图：两条红色“载具路线”平行轨道线！
	AddColoredBox(TEXT("RoadRedLineNorth"),
		FVector(CenterX, -125.0f, 2.5f),
		FVector(TotalLenX / 100.0f, 0.14f, 0.04f),
		FLinearColor(0.92f, 0.22f, 0.20f, 1.0f),
		false);
	AddColoredBox(TEXT("RoadRedLineSouth"),
		FVector(CenterX, 125.0f, 2.5f),
		FVector(TotalLenX / 100.0f, 0.14f, 0.04f),
		FLinearColor(0.92f, 0.22f, 0.20f, 1.0f),
		false);

	// 4. 1:1 还原手绘概念图：上下两条白色“地图范围”边界线！
	AddColoredBox(TEXT("MapBoundaryWhiteNorth"),
		FVector(CenterX, -HalfY, 4.0f),
		FVector(TotalLenX / 100.0f, 0.22f, 0.06f),
		FLinearColor(0.92f, 0.94f, 0.98f, 1.0f),
		false);
	AddColoredBox(TEXT("MapBoundaryWhiteSouth"),
		FVector(CenterX, HalfY, 4.0f),
		FVector(TotalLenX / 100.0f, 0.22f, 0.06f),
		FLinearColor(0.92f, 0.94f, 0.98f, 1.0f),
		false);

	// 5. 终点环月归家门拱标识（X = LoopLength）
	AddColoredBox(TEXT("FinishGateNorth"),
		FVector(LoopLen, -240.0f, 220.0f),
		FVector(0.6f, 0.6f, 4.4f),
		FLinearColor(1.0f, 0.78f, 0.32f, 1.0f),
		false);
	AddColoredBox(TEXT("FinishGateSouth"),
		FVector(LoopLen, 240.0f, 220.0f),
		FVector(0.6f, 0.6f, 4.4f),
		FLinearColor(1.0f, 0.78f, 0.32f, 1.0f),
		false);
	AddColoredBox(TEXT("FinishGateTop"),
		FVector(LoopLen, 0.0f, 430.0f),
		FVector(0.6f, 5.4f, 0.5f),
		FLinearColor(1.0f, 0.78f, 0.32f, 1.0f),
		false);

	// 6. 挂在远方漆黑宇宙天幕中的巨大蓝色地球！
	UStaticMesh* SphereMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	UMaterialInterface* BasicMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	BlueEarthMesh = NewObject<UStaticMeshComponent>(this, TEXT("BlueEarthBackdrop"));
	BlueEarthMesh->SetupAttachment(RootScene);
	BlueEarthMesh->SetStaticMesh(SphereMesh);
	BlueEarthMesh->SetMaterial(0, BasicMat);
	BlueEarthMesh->SetWorldLocation(FVector(3200.0f, -9200.0f, 3400.0f));
	BlueEarthMesh->SetWorldScale3D(FVector(26.0f, 26.0f, 26.0f));
	BlueEarthMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BlueEarthMesh->RegisterComponent();
	if (UMaterialInstanceDynamic* EarthMID = BlueEarthMesh->CreateAndSetMaterialInstanceDynamic(0))
	{
		EarthMID->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.18f, 0.52f, 0.96f, 1.0f));
	}

	// 7. 晨昏线斜阳柔和金紫色平行光
	TerminatorSunLight = NewObject<UDirectionalLightComponent>(this, TEXT("TerminatorSunLight"));
	TerminatorSunLight->SetupAttachment(RootScene);
	TerminatorSunLight->SetWorldRotation(FRotator(-24.0f, -155.0f, 0.0f));
	TerminatorSunLight->SetLightColor(FLinearColor(1.0f, 0.84f, 0.66f));
	TerminatorSunLight->SetIntensity(4.5f);
	TerminatorSunLight->RegisterComponent();
}

void AMoonLoopDirector::SpawnCoreActors()
{
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	// 1. 起点月面家园穹顶 (X = 0)
	GetWorld()->SpawnActor<AHomeDomeBase>(AHomeDomeBase::StaticClass(), FVector(0.0f, 0.0f, 0.0f), FRotator::ZeroRotator, Params);

	// 2. 月面恒温探索车（沿红线 Y=0 停在起点旁待命）
	GetWorld()->SpawnActor<ALunarRover>(ALunarRover::StaticClass(), FVector(780.0f, 0.0f, 0.0f), FRotator::ZeroRotator, Params);

	// 3. 第 1 圈在静海旧港废弃观察站旁瑟瑟发抖等待收养的小月兔女儿！
	GetWorld()->SpawnActor<AMoonRabbitCompanion>(AMoonRabbitCompanion::StaticClass(), FVector(2150.0f, 520.0f, 0.0f), FRotator::ZeroRotator, Params);

	// 4. 在小月兔身旁搭一处微型废弃捣药机残骸地标，方便玩家一眼发现她
	AddColoredBox(TEXT("RabbitFindRuinsPillar"),
		FVector(2260.0f, 640.0f, 75.0f),
		FVector(1.2f, 1.2f, 1.5f),
		FLinearColor(0.82f, 0.80f, 0.88f, 1.0f),
		false);

	// 5. 玉兔捣药场遗迹处的“铃瑚 & 清兰团子补给站”地标亭
	AddColoredBox(TEXT("RingoDangoStallBase"),
		FVector(8600.0f, -620.0f, 95.0f),
		FVector(2.8f, 1.8f, 1.9f),
		FLinearColor(0.95f, 0.56f, 0.25f, 1.0f),
		false);
	AddColoredBox(TEXT("RingoDangoStallRoof"),
		FVector(8600.0f, -620.0f, 220.0f),
		FVector(3.4f, 2.3f, 0.35f),
		FLinearColor(0.96f, 0.86f, 0.42f, 1.0f),
		false);
}

void AMoonLoopDirector::SpawnSegmentScrapsAndLandmarks()
{
	struct FScrapSeed
	{
		float X;
		float Y;
		EScrapCategory Cat;
		const TCHAR* Name;
		const TCHAR* Comment;
		int32 Qty;
	};

	const TArray<FScrapSeed> Seeds = {
		// 路段 1：静海旧港 (0 ~ 5000)
		{ 1400.0f,  480.0f, EScrapCategory::BasicAlloy,       TEXT("旧宇航舱钛板"),       TEXT("沉甸甸的金属板，拿去补房子肯定很结实！"), 2 },
		{ 1850.0f, -680.0f, EScrapCategory::BasicAlloy,       TEXT("太阳能板碎片"),       TEXT("擦干净的话还能在月昼里晒太阳蓄电呢~"), 2 },
		{ 2950.0f,  920.0f, EScrapCategory::MoonCapitalRelic, TEXT("破碎的玉兔捣药杵"),   TEXT("咦…总觉得以前在梦里见过好多兔兔一起拿着它捣药呢。"), 1 },
		{ 3850.0f, -1120.0f,EScrapCategory::BasicAlloy,       TEXT("失落的蓄电池外壳"),   TEXT("哇，你敢走这么深去捡宝贝，真厉害！"), 2 },
		{ 4500.0f,  720.0f, EScrapCategory::GensokyoDrift,    TEXT("博丽神社的褪色御札"), TEXT("红白配色的纸符？从地球飘上来的吗，贴在车里好不好看呀？"), 1 },

		// 路段 2：玉兔捣药场遗迹 (5000 ~ 10500)
		{ 5600.0f, -520.0f, EScrapCategory::MoonCapitalRelic, TEXT("月之都玉石轴承"),     TEXT("摸起来温温的，和外面的石头完全不一样！"), 1 },
		{ 6700.0f,  860.0f, EScrapCategory::BasicAlloy,       TEXT("旧式玉兔头盔零件"),   TEXT("以后我长大了，也要戴这种留出长耳朵孔的头盔！"), 2 },
		{ 7900.0f, -950.0f, EScrapCategory::MoonCapitalRelic, TEXT("月兔无线电线圈"),     TEXT("装到中继天线上，说不定能听见地球永远亭前辈的声音哦！"), 2 },
		{ 9200.0f,  640.0f, EScrapCategory::GensokyoDrift,    TEXT("铃瑚遗落的团子纸袋"), TEXT("上面还留着甜甜的桂花香气，嘿嘿，肚子有点饿啦~"), 1 },
		{ 10100.0f,-1320.0f,EScrapCategory::MoonCapitalRelic, TEXT("泛黄的月都星图"),     TEXT("这里画着好多亮晶晶的星座，晚上给我讲好不好？"), 2 },

		// 路段 3：隙间漂流带 (10500 ~ 16250)
		{ 11200.0f, 580.0f, EScrapCategory::GensokyoDrift,    TEXT("魔理沙炸飞的半截扫帚"), TEXT("上面还冒着一点点星星火花！地球上的魔法使好酷呀！"), 1 },
		{ 12300.0f,-760.0f, EScrapCategory::GensokyoDrift,    TEXT("《竹取物语》旧绘本"),   TEXT("绘本里说月亮上的公主回到了月亮，可我只想和你待在一起。"), 1 },
		{ 13450.0f, 1180.0f,EScrapCategory::BasicAlloy,       TEXT("河童重工防水齿轮"),     TEXT("刻着一只小河童图案的精致零件，能用来建超棒的设施！"), 3 },
		{ 14600.0f,-1020.0f,EScrapCategory::GensokyoDrift,    TEXT("八云紫掉落的复古磁带"), TEXT("好像是从紫色隙间里滑出来的，放进收音机听听看吧！"), 2 },
		{ 15600.0f, 740.0f, EScrapCategory::GensokyoDrift,    TEXT("人间之里布偶小兔子"),   TEXT("好软好可爱的布偶！等我有自己的小卧室，我要抱着它睡觉~"), 1 },

		// 路段 4：虹湾观星崖 (16250 ~ 21000)
		{ 17100.0f,-640.0f, EScrapCategory::MoonCapitalRelic, TEXT("观测站棱镜碎片"),       TEXT("对着蓝色地球看过去，折射出彩虹一样的光呢！"), 2 },
		{ 18400.0f, 920.0f, EScrapCategory::BasicAlloy,       TEXT("轻质月面导轨废料"),     TEXT("拿回去多建几座暖阳灯塔，下次就能探索更深的地方啦。"), 2 },
		{ 19600.0f,-1280.0f,EScrapCategory::GensokyoDrift,    TEXT("秘封俱乐部手写乐谱"),   TEXT("署名是莲子和梅莉…她们也在地球上仰望同一轮月亮吧。"), 2 },

		// 路段 5：寒霜归途 (21000 ~ 25000)
		{ 21600.0f, 560.0f, EScrapCategory::BasicAlloy,       TEXT("防冻隔热铝箔"),         TEXT("前面就是寒霜归途啦，快到家了，远远都能看见家里的暖光呢！"), 2 },
		{ 22900.0f,-720.0f, EScrapCategory::MoonCapitalRelic, TEXT("发光月见草休眠籽"),     TEXT("带回我们的家园温室种下去，一定会开出漂亮的小花！"), 2 },
		{ 23800.0f, 620.0f, EScrapCategory::BasicAlloy,       TEXT("归途路标残片"),         TEXT("穿过前面的金色拱门，我们就绕完月球一圈回到家啦！"), 2 }
	};

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	for (const FScrapSeed& S : Seeds)
	{
		if (AMoonScrapPickup* Pickup = GetWorld()->SpawnActor<AMoonScrapPickup>(AMoonScrapPickup::StaticClass(), FVector(S.X, S.Y, 35.0f), FRotator::ZeroRotator, Params))
		{
			Pickup->ConfigureScrap(S.Cat, FText::FromString(S.Name), FText::FromString(S.Comment), S.Qty);
		}
	}

	// 沿途点缀一些月面岩石柱，增加横版卷轴移动的速度参照感！
	for (int32 i = 0; i < 42; ++i)
	{
		const float RockX = 600.0f + i * 580.0f;
		const float SideSign = (i % 2 == 0) ? 1.0f : -1.0f;
		const float RockY = SideSign * FMath::FRandRange(380.0f, 2300.0f);
		const float RockScale = FMath::FRandRange(0.55f, 1.45f);
		const FName RockName = *FString::Printf(TEXT("MoonRock_%d"), i);
		AddColoredBox(RockName,
			FVector(RockX, RockY, 30.0f * RockScale),
			FVector(RockScale * 1.1f, RockScale * 0.9f, RockScale * 0.65f),
			FLinearColor(0.32f, 0.34f, 0.40f, 1.0f),
			false);
	}
}

void AMoonLoopDirector::HandleCycleCompleted(int32 NewCycleNumber)
{
	bTriggeredDangoStallEvent = false;
	bTriggeredMaribelCliffEvent = false;

	// 重新刷新沿途拾荒物，让下一圈环月旅途再次充满收获！
	for (TActorIterator<AMoonScrapPickup> It(GetWorld()); It; ++It)
	{
		if (AMoonScrapPickup* Scrap = *It)
		{
			Scrap->RespawnForNewCycle();
		}
	}
}
