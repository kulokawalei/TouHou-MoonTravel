// Copyright TouHou MoonTravel. All Rights Reserved.

#include "Vehicle/LunarRover.h"
#include "Systems/TerminatorSubsystem.h"
#include "Systems/MoonAudioManager.h"
#include "Companion/MoonRabbitCompanion.h"
#include "Player/MoonTravelCharacter.h"
#include "Components/StaticMeshComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"

ALunarRover::ALunarRover()
{
	PrimaryActorTick.bCanEverTick = true;

	RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	SetRootComponent(RootScene);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MatFinder(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	auto InitPart = [&](UStaticMeshComponent* Comp, USceneComponent* Parent, UStaticMesh* Mesh, const FVector& RelLoc, const FVector& RelScale, const FRotator& RelRot = FRotator::ZeroRotator)
	{
		Comp->SetupAttachment(Parent);
		Comp->SetRelativeLocation(RelLoc);
		Comp->SetRelativeRotation(RelRot);
		Comp->SetRelativeScale3D(RelScale);
		Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Comp->SetCastShadow(false);
		if (Mesh) Comp->SetStaticMesh(Mesh);
		if (MatFinder.Succeeded()) Comp->SetMaterial(0, MatFinder.Object);
	};

	// =========================================================================
	// 1. 主车第 1 层（底层）：暖木娃娃屋剖面内饰层（上车外壳隐去后 100% 温暖展示！）
	// =========================================================================
	MainInteriorRoot = CreateDefaultSubobject<USceneComponent>(TEXT("MainInteriorRoot"));
	MainInteriorRoot->SetupAttachment(RootScene);

	InteriorWall2D = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("InteriorWall2D"));
	InitPart(InteriorWall2D, MainInteriorRoot, CubeFinder.Object, FVector(-6.0f, -10.0f, 118.0f), FVector(3.32f, 0.08f, 1.48f));

	InteriorFloor2D = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("InteriorFloor2D"));
	InitPart(InteriorFloor2D, MainInteriorRoot, CubeFinder.Object, FVector(-6.0f, -4.0f, 48.0f), FVector(3.36f, 0.14f, 0.16f));

	InteriorLamp2D = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("InteriorLamp2D"));
	InitPart(InteriorLamp2D, MainInteriorRoot, CubeFinder.Object, FVector(-6.0f, -4.0f, 184.0f), FVector(2.65f, 0.08f, 0.12f));

	InteriorWindowSky2D = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("InteriorWindowSky2D"));
	InitPart(InteriorWindowSky2D, MainInteriorRoot, CubeFinder.Object, FVector(28.0f, -5.0f, 140.0f), FVector(1.55f, 0.06f, 0.56f));

	// 车壁身高刻痕尺 + 樱粉实时身高标记（女儿每长高一圈，肉眼可见往上移！）
	HeightRuler2D = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HeightRuler2D"));
	InitPart(HeightRuler2D, MainInteriorRoot, CubeFinder.Object, FVector(-128.0f, -4.0f, 116.0f), FVector(0.14f, 0.06f, 1.12f));

	HeightMarkPin2D = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HeightMarkPin2D"));
	InitPart(HeightMarkPin2D, MainInteriorRoot, CubeFinder.Object, FVector(-128.0f, 0.0f, 92.0f), FVector(0.32f, 0.06f, 0.10f));

	// 复古车载磁带机
	CassetteDeck2D = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CassetteDeck2D"));
	InitPart(CassetteDeck2D, MainInteriorRoot, CubeFinder.Object, FVector(-58.0f, -2.0f, 92.0f), FVector(0.56f, 0.08f, 0.36f));

	// 驾驶座 + 玩家上车后坐在方向盘前的绿衣金面罩迷你身影！
	DriverSeat2D = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DriverSeat2D"));
	InitPart(DriverSeat2D, MainInteriorRoot, CubeFinder.Object, FVector(115.0f, -2.0f, 82.0f), FVector(0.45f, 0.08f, 0.58f));

	SeatedDriver2D = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SeatedDriver2D"));
	InitPart(SeatedDriver2D, MainInteriorRoot, CubeFinder.Object, FVector(118.0f, 4.0f, 108.0f), FVector(0.48f, 0.08f, 0.86f));

	// =========================================================================
	// 2. 主车第 3 层（顶层）：完整复古露营车外壳层（下车显示，上车自动隐去切剖面！）
	// =========================================================================
	MainExteriorRoot = CreateDefaultSubobject<USceneComponent>(TEXT("MainExteriorRoot"));
	MainExteriorRoot->SetupAttachment(RootScene);

	BodySprite2D = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodySprite2D"));
	InitPart(BodySprite2D, MainExteriorRoot, CubeFinder.Object, FVector(0.0f, 14.0f, 75.0f), FVector(3.45f, 0.08f, 0.86f));

	RoofWindow2D = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RoofWindow2D"));
	InitPart(RoofWindow2D, MainExteriorRoot, CubeFinder.Object, FVector(-10.0f, 14.0f, 152.0f), FVector(3.20f, 0.08f, 0.72f));

	Windshield2D = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Windshield2D"));
	InitPart(Windshield2D, MainExteriorRoot, CubeFinder.Object, FVector(45.0f, 19.0f, 150.0f), FVector(1.85f, 0.06f, 0.50f));

	// =========================================================================
	// 3. 主车常驻车顶栏杆、大黑轮、阴阳玉备胎、恒温核与 3 款东方挂件
	// =========================================================================
	RoofRail2D = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RoofRail2D"));
	InitPart(RoofRail2D, RootScene, CubeFinder.Object, FVector(-10.0f, 10.0f, 194.0f), FVector(3.25f, 0.12f, 0.12f));

	YinYangSpare2D = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("YinYangSpare2D"));
	InitPart(YinYangSpare2D, RootScene, CylFinder.Object, FVector(-184.0f, 10.0f, 102.0f), FVector(0.62f, 0.10f, 0.62f), FRotator(0.0f, 0.0f, 90.0f));

	FrontWheel2D = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FrontWheel2D"));
	InitPart(FrontWheel2D, RootScene, CylFinder.Object, FVector(104.0f, 16.0f, 38.0f), FVector(0.76f, 0.10f, 0.76f), FRotator(0.0f, 0.0f, 90.0f));

	RearWheel2D = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RearWheel2D"));
	InitPart(RearWheel2D, RootScene, CylFinder.Object, FVector(-104.0f, 16.0f, 38.0f), FVector(0.76f, 0.10f, 0.76f), FRotator(0.0f, 0.0f, 90.0f));

	HeadlightBeam2D = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HeadlightBeam2D"));
	InitPart(HeadlightBeam2D, RootScene, CubeFinder.Object, FVector(310.0f, 0.0f, 14.0f), FVector(2.8f, 1.35f, 0.02f));

	// 车顶旋转发光“阴阳玉恒温核”（家园 Lv.1 解锁恒温带后升起！）
	ThermalCore2D = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ThermalCore2D"));
	InitPart(ThermalCore2D, RootScene, CubeFinder.Object, FVector(18.0f, 10.0f, 224.0f), FVector(0.55f, 0.10f, 0.55f));

	TeruTeruCharm2D = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TeruTeruCharm2D"));
	InitPart(TeruTeruCharm2D, RootScene, CubeFinder.Object, FVector(115.0f, 12.0f, 212.0f), FVector(0.32f, 0.08f, 0.44f));

	MiniBroomCharm2D = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MiniBroomCharm2D"));
	InitPart(MiniBroomCharm2D, RootScene, CubeFinder.Object, FVector(-48.0f, 12.0f, 210.0f), FVector(1.05f, 0.08f, 0.22f));

	WindChimeCharm2D = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WindChimeCharm2D"));
	InitPart(WindChimeCharm2D, RootScene, CubeFinder.Object, FVector(-128.0f, 12.0f, 212.0f), FVector(0.30f, 0.08f, 0.42f));

	ThermalRing2D = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ThermalRing2D"));
	InitPart(ThermalRing2D, RootScene, CylFinder.Object, FVector(0.0f, 0.0f, 10.0f), FVector(1.0f, 1.0f, 0.01f));

	// =========================================================================
	// 4. 1 号可扩展拖挂车厢：温馨生活起居舱（茶桌 + 女儿粉色小床 + 拍立得照片墙）
	// =========================================================================
	Trailer1Root = CreateDefaultSubobject<USceneComponent>(TEXT("Trailer1Root"));
	Trailer1Root->SetupAttachment(RootScene);
	Trailer1Root->SetRelativeLocation(FVector(-375.0f, 0.0f, 0.0f));

	Trailer1Coupler2D = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Trailer1Coupler2D"));
	InitPart(Trailer1Coupler2D, Trailer1Root, CubeFinder.Object, FVector(172.0f, 6.0f, 52.0f), FVector(0.55f, 0.08f, 0.14f));

	Trailer1ExteriorBody2D = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Trailer1ExteriorBody2D"));
	InitPart(Trailer1ExteriorBody2D, Trailer1Root, CubeFinder.Object, FVector(0.0f, 14.0f, 114.0f), FVector(3.05f, 0.08f, 1.48f));

	Trailer1ExteriorStripe2D = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Trailer1ExteriorStripe2D"));
	InitPart(Trailer1ExteriorStripe2D, Trailer1Root, CubeFinder.Object, FVector(0.0f, 18.0f, 92.0f), FVector(3.08f, 0.06f, 0.34f));

	Trailer1InteriorWall2D = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Trailer1InteriorWall2D"));
	InitPart(Trailer1InteriorWall2D, Trailer1Root, CubeFinder.Object, FVector(0.0f, -10.0f, 114.0f), FVector(3.02f, 0.08f, 1.44f));

	Trailer1Floor2D = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Trailer1Floor2D"));
	InitPart(Trailer1Floor2D, Trailer1Root, CubeFinder.Object, FVector(0.0f, -4.0f, 48.0f), FVector(3.05f, 0.14f, 0.16f));

	Trailer1TeaTable2D = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Trailer1TeaTable2D"));
	InitPart(Trailer1TeaTable2D, Trailer1Root, CubeFinder.Object, FVector(78.0f, -2.0f, 76.0f), FVector(0.88f, 0.08f, 0.42f));

	Trailer1PinkBed2D = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Trailer1PinkBed2D"));
	InitPart(Trailer1PinkBed2D, Trailer1Root, CubeFinder.Object, FVector(-76.0f, -2.0f, 72.0f), FVector(1.18f, 0.08f, 0.46f));

	Trailer1PhotoWall2D = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Trailer1PhotoWall2D"));
	InitPart(Trailer1PhotoWall2D, Trailer1Root, CubeFinder.Object, FVector(6.0f, -4.0f, 144.0f), FVector(1.45f, 0.06f, 0.48f));

	Trailer1WheelA2D = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Trailer1WheelA2D"));
	InitPart(Trailer1WheelA2D, Trailer1Root, CylFinder.Object, FVector(92.0f, 16.0f, 38.0f), FVector(0.72f, 0.10f, 0.72f), FRotator(0.0f, 0.0f, 90.0f));

	Trailer1WheelB2D = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Trailer1WheelB2D"));
	InitPart(Trailer1WheelB2D, Trailer1Root, CylFinder.Object, FVector(-92.0f, 16.0f, 38.0f), FVector(0.72f, 0.10f, 0.72f), FRotator(0.0f, 0.0f, 90.0f));

	// =========================================================================
	// 5. 2 号可扩展拖挂车厢：东方月见草温室燃料舱（玻璃顶 + 发光月见草 + 备用大燃料罐）
	// =========================================================================
	Trailer2Root = CreateDefaultSubobject<USceneComponent>(TEXT("Trailer2Root"));
	Trailer2Root->SetupAttachment(RootScene);
	Trailer2Root->SetRelativeLocation(FVector(-725.0f, 0.0f, 0.0f));

	Trailer2Coupler2D = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Trailer2Coupler2D"));
	InitPart(Trailer2Coupler2D, Trailer2Root, CubeFinder.Object, FVector(168.0f, 6.0f, 52.0f), FVector(0.55f, 0.08f, 0.14f));

	Trailer2ExteriorGlass2D = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Trailer2ExteriorGlass2D"));
	InitPart(Trailer2ExteriorGlass2D, Trailer2Root, CubeFinder.Object, FVector(0.0f, 14.0f, 118.0f), FVector(2.92f, 0.08f, 1.46f));

	Trailer2InteriorBase2D = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Trailer2InteriorBase2D"));
	InitPart(Trailer2InteriorBase2D, Trailer2Root, CubeFinder.Object, FVector(0.0f, -10.0f, 114.0f), FVector(2.90f, 0.08f, 1.42f));

	Trailer2FlowerA2D = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Trailer2FlowerA2D"));
	InitPart(Trailer2FlowerA2D, Trailer2Root, CubeFinder.Object, FVector(62.0f, -2.0f, 96.0f), FVector(0.58f, 0.08f, 0.85f));

	Trailer2FlowerB2D = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Trailer2FlowerB2D"));
	InitPart(Trailer2FlowerB2D, Trailer2Root, CubeFinder.Object, FVector(-8.0f, -2.0f, 102.0f), FVector(0.62f, 0.08f, 0.96f));

	Trailer2FuelTank2D = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Trailer2FuelTank2D"));
	InitPart(Trailer2FuelTank2D, Trailer2Root, CubeFinder.Object, FVector(-95.0f, -2.0f, 108.0f), FVector(0.82f, 0.08f, 1.12f));

	Trailer2WheelA2D = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Trailer2WheelA2D"));
	InitPart(Trailer2WheelA2D, Trailer2Root, CylFinder.Object, FVector(88.0f, 16.0f, 38.0f), FVector(0.72f, 0.10f, 0.72f), FRotator(0.0f, 0.0f, 90.0f));

	Trailer2WheelB2D = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Trailer2WheelB2D"));
	InitPart(Trailer2WheelB2D, Trailer2Root, CylFinder.Object, FVector(-88.0f, 16.0f, 38.0f), FVector(0.72f, 0.10f, 0.72f), FRotator(0.0f, 0.0f, 90.0f));

	TapePlaylist = {
		FText::FromString(TEXT("竹取飞翔 ~ Lunar Terminus (Lo-fi 公路版)")),
		FText::FromString(TEXT("狂气之瞳 ~ Invisible Full Moon (深夜爵士)")),
		FText::FromString(TEXT("故乡之星倒映之海 (木吉他与月风)")),
		FText::FromString(TEXT("千年幻想乡 ~ 归途的八音盒")),
		FText::FromString(TEXT("九月的南瓜 ~ 玉兔团子屋轻摇摆")),
		FText::FromString(TEXT("【隐藏】天空的格林尼治 ~ 秘封观测站磁带")),
		FText::FromString(TEXT("【隐藏】向月亮的另一侧 ~ 莲子与梅莉的咖啡馆")),
		FText::FromString(TEXT("【隐藏】纯洁的月兔之梦 ~ 晨昏线终章钢琴曲"))
	};
}

void ALunarRover::SetColor(UStaticMeshComponent* Comp, const FLinearColor& Color)
{
	if (Comp)
	{
		if (UMaterialInstanceDynamic* MID = Comp->CreateAndSetMaterialInstanceDynamic(0))
		{
			MID->SetVectorParameterValue(TEXT("Color"), Color);
		}
	}
}

void ALunarRover::BeginPlay()
{
	Super::BeginPlay();

	// 主车内饰暖木娃娃屋配色
	SetColor(InteriorWall2D,      FLinearColor(0.46f, 0.30f, 0.18f, 1.0f)); // 日式暖木墙板
	SetColor(InteriorFloor2D,     FLinearColor(0.74f, 0.68f, 0.44f, 1.0f)); // 温馨榻榻米
	SetColor(InteriorLamp2D,      FLinearColor(1.00f, 0.86f, 0.48f, 1.0f)); // 暖橘顶灯
	SetColor(InteriorWindowSky2D, FLinearColor(0.08f, 0.12f, 0.24f, 1.0f)); // 窗外星夜深蓝
	SetColor(HeightRuler2D,       FLinearColor(0.92f, 0.86f, 0.70f, 1.0f)); // 身高标尺木板
	SetColor(HeightMarkPin2D,     FLinearColor(1.00f, 0.46f, 0.68f, 1.0f)); // 樱粉身高刻痕
	SetColor(CassetteDeck2D,      FLinearColor(0.24f, 0.28f, 0.36f, 1.0f)); // 复古磁带机
	SetColor(DriverSeat2D,        FLinearColor(0.68f, 0.38f, 0.22f, 1.0f));
	SetColor(SeatedDriver2D,      FLinearColor(0.30f, 0.88f, 0.44f, 1.0f)); // 坐在驾驶座的绿衣玩家！

	// 主车外壳配色
	SetColor(BodySprite2D,        FLinearColor(0.24f, 0.72f, 0.94f, 1.0f));
	SetColor(RoofWindow2D,        FLinearColor(0.96f, 0.93f, 0.85f, 1.0f));
	SetColor(Windshield2D,        FLinearColor(1.00f, 0.88f, 0.56f, 1.0f));
	SetColor(RoofRail2D,          FLinearColor(0.76f, 0.78f, 0.84f, 1.0f));
	SetColor(YinYangSpare2D,      FLinearColor(0.92f, 0.18f, 0.20f, 1.0f));
	SetColor(FrontWheel2D,        FLinearColor(0.10f, 0.11f, 0.14f, 1.0f));
	SetColor(RearWheel2D,         FLinearColor(0.10f, 0.11f, 0.14f, 1.0f));
	SetColor(HeadlightBeam2D,     FLinearColor(0.98f, 0.90f, 0.56f, 1.0f));
	SetColor(ThermalCore2D,       FLinearColor(1.00f, 0.62f, 0.18f, 1.0f));
	SetColor(TeruTeruCharm2D,     FLinearColor(0.98f, 0.28f, 0.28f, 1.0f));
	SetColor(MiniBroomCharm2D,    FLinearColor(0.96f, 0.80f, 0.24f, 1.0f));
	SetColor(WindChimeCharm2D,    FLinearColor(0.38f, 0.88f, 1.00f, 1.0f));
	SetColor(ThermalRing2D,       FLinearColor(0.98f, 0.62f, 0.22f, 1.0f));

	// 1 号生活挂车配色
	SetColor(Trailer1Coupler2D,        FLinearColor(0.55f, 0.58f, 0.65f, 1.0f));
	SetColor(Trailer1ExteriorBody2D,   FLinearColor(0.96f, 0.92f, 0.86f, 1.0f));
	SetColor(Trailer1ExteriorStripe2D, FLinearColor(0.98f, 0.66f, 0.78f, 1.0f)); // 樱粉腰线
	SetColor(Trailer1InteriorWall2D,   FLinearColor(0.50f, 0.34f, 0.22f, 1.0f));
	SetColor(Trailer1Floor2D,          FLinearColor(0.76f, 0.70f, 0.46f, 1.0f));
	SetColor(Trailer1TeaTable2D,       FLinearColor(0.84f, 0.56f, 0.28f, 1.0f)); // 矮茶桌
	SetColor(Trailer1PinkBed2D,        FLinearColor(0.98f, 0.68f, 0.82f, 1.0f)); // 女儿粉色软床
	SetColor(Trailer1PhotoWall2D,      FLinearColor(0.95f, 0.92f, 0.76f, 1.0f)); // 拍立得照片墙
	SetColor(Trailer1WheelA2D,         FLinearColor(0.10f, 0.11f, 0.14f, 1.0f));
	SetColor(Trailer1WheelB2D,         FLinearColor(0.10f, 0.11f, 0.14f, 1.0f));

	// 2 号温室燃料挂车配色
	SetColor(Trailer2Coupler2D,       FLinearColor(0.55f, 0.58f, 0.65f, 1.0f));
	SetColor(Trailer2ExteriorGlass2D, FLinearColor(0.42f, 0.78f, 0.88f, 1.0f)); // 冰蓝玻璃花棚
	SetColor(Trailer2InteriorBase2D,  FLinearColor(0.18f, 0.28f, 0.26f, 1.0f));
	SetColor(Trailer2FlowerA2D,       FLinearColor(0.42f, 0.96f, 0.58f, 1.0f)); // 发光月见草
	SetColor(Trailer2FlowerB2D,       FLinearColor(0.96f, 0.98f, 0.48f, 1.0f)); // 金黄花冠
	SetColor(Trailer2FuelTank2D,      FLinearColor(0.96f, 0.60f, 0.18f, 1.0f)); // 备用大燃料罐
	SetColor(Trailer2WheelA2D,        FLinearColor(0.10f, 0.11f, 0.14f, 1.0f));
	SetColor(Trailer2WheelB2D,        FLinearColor(0.10f, 0.11f, 0.14f, 1.0f));

	RefreshCharmsAndThermalVisual();

	if (UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>())
	{
		Sub->RegisterRover(this);
	}
}

void ALunarRover::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	AnimTime += DeltaTime;

	UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>();
	if (!Sub) return;

	// 动态判断当前是否应展开“娃娃屋双层剖面”（玩家上车或正在打开车厢微交互面板时自动展开！）
	AMoonTravelCharacter* Player = Cast<AMoonTravelCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	const bool bWantCutaway = bPlayerInside || (Player && Player->CurrentMenuMode == EMoonMenuMode::CabinInteract);
	if (bCutawayInteriorOpen != bWantCutaway)
	{
		bCutawayInteriorOpen = bWantCutaway;
		RefreshCharmsAndThermalVisual();
	}

	if (Sub->bPauseTerminatorMotion)
	{
		CurrentSpeed = 0.0f;
		CurrentFuelBurnRate = 0.0f;
		UpdateVisuals(DeltaTime);
		return;
	}

	SyncSpeed = Sub->TerminatorMoveSpeed;

	float TargetSpeed = 0.0f;
	float BaseFuelBurn = 0.0f;

	switch (DriveMode)
	{
	case EVehicleDriveMode::Stopped:        TargetSpeed = 0.0f;        BaseFuelBurn = 0.0f;  break;
	case EVehicleDriveMode::SyncTerminator: TargetSpeed = SyncSpeed;   BaseFuelBurn = 0.0f;  break;
	case EVehicleDriveMode::Cruise:         TargetSpeed = CruiseSpeed; BaseFuelBurn = 1.45f; break;
	case EVehicleDriveMode::Boost:          TargetSpeed = BoostSpeed;  BaseFuelBurn = 3.40f; break;
	}

	if (bPlayerInside && FMath::Abs(ManualThrottleInput) > 0.05f)
	{
		if (ManualThrottleInput > 0.0f)
		{
			TargetSpeed = FMath::Max(TargetSpeed, BoostSpeed * ManualThrottleInput);
			BaseFuelBurn = FMath::Max(BaseFuelBurn, 3.40f * ManualThrottleInput);
		}
		else
		{
			TargetSpeed = CruiseSpeed * 0.65f * ManualThrottleInput;
			BaseFuelBurn = 1.10f;
		}
	}

	if (FuelPercent <= 0.1f)
	{
		BaseFuelBurn = 0.0f;
		if (TargetSpeed > SyncSpeed)
		{
			TargetSpeed = SyncSpeed;
			if (!bNotifiedOutOfFuel)
			{
				bNotifiedOutOfFuel = true;
				if (Player)
				{
					Player->ShowNotice(FText::FromString(TEXT("燃料已耗尽！目前只能以与晨昏线相同的速度跑圈——点击【跳过这段时间】或按 [X] 直接回到家园！")), 9.0f);
				}
			}
		}
		else if (TargetSpeed < -SyncSpeed)
		{
			TargetSpeed = -SyncSpeed;
		}
	}
	else
	{
		bNotifiedOutOfFuel = false;
	}

	// 带着小月兔出门会增加油耗；如果加挂了 1 号温馨生活挂车，保温效率更高，随行油耗倍率从 1.45 降至 1.25！
	const bool bCarryingRabbit = IsCarryingRabbitOutdoors();
	const float EffectiveCompanionMult = bHasLivingTrailer ? 1.25f : RabbitCompanionFuelMultiplier;
	const float FuelMult = bCarryingRabbit ? EffectiveCompanionMult : 1.0f;
	CurrentFuelBurnRate = BaseFuelBurn * FuelMult;

	if (CurrentFuelBurnRate > 0.0f)
	{
		FuelPercent = FMath::Clamp(FuelPercent - CurrentFuelBurnRate * DeltaTime, 0.0f, MaxFuelPercent);
	}

	if (bCarryingRabbit && !Sub->IsLocationAtHome(GetActorLocation()))
	{
		CompanionSupplyTimer += DeltaTime;
		if (CompanionSupplyTimer >= CompanionSupplyIntervalSec)
		{
			CompanionSupplyTimer = 0.0f;
			if (Player)
			{
				if (Player->Inventory.DangoCount > 0)
				{
					Player->Inventory.DangoCount--;
					Player->ShowNotice(FText::FromString(TEXT("【随行补给】小月兔在车厢里吃了 1 串月见团子，开心地晃了晃长耳朵~（心情 +4%）")), 5.0f);
					if (AMoonRabbitCompanion* Rabbit = Sub->GetCompanion()) Rabbit->AdjustMood(4.0f);
				}
				else if (Player->Inventory.BasicAlloy > 0)
				{
					Player->Inventory.BasicAlloy--;
					Player->ShowNotice(FText::FromString(TEXT("【随行维生消耗】消耗 1 份合金维持车厢供暖，让随行的小月兔暖暖的。")), 5.0f);
				}
				else if (AMoonRabbitCompanion* Rabbit = Sub->GetCompanion())
				{
					Rabbit->AdjustMood(-5.0f);
					Rabbit->SayBubble(FText::FromString(TEXT("肚子咕噜叫了…不过没关系，我裹紧毯子再坚持一会儿，等路边捡到东西就好啦。")), 6.5f);
				}
			}
		}
	}

	FVector Loc = GetActorLocation();
	if (Sub->IsLocationAtHome(Loc) && CurrentSpeed < 30.0f)
	{
		FuelPercent = FMath::Clamp(FuelPercent + 24.0f * DeltaTime, 0.0f, MaxFuelPercent);
	}

	CurrentSpeed = FMath::FInterpTo(CurrentSpeed, TargetSpeed, DeltaTime, 4.5f);
	Loc.X += CurrentSpeed * DeltaTime;
	Loc.Y = 0.0f;
	Loc.Z = 0.0f;

	if (Loc.X >= Sub->LoopLength)
	{
		Loc.X = 480.0f;
		SetActorLocation(Loc);
		SetDriveMode(EVehicleDriveMode::Stopped);
		Refuel(MaxFuelPercent);
		if (bHasGreenhouseTrailer && Player)
		{
			Player->Inventory.MoonHerbCount += 2;
			Player->Inventory.DangoCount += 2;
		}
		Sub->CompleteMoonCycle();
	}
	else if (Loc.X < 0.0f)
	{
		Loc.X = 0.0f;
		SetActorLocation(Loc);
	}
	else
	{
		SetActorLocation(Loc);
	}

	if (bPlayerInside && CurrentSpeed > 40.0f && bCarryingRabbit)
	{
		if (AMoonRabbitCompanion* Rabbit = Sub->GetCompanion())
		{
			Rabbit->AddQuietCompanyTime(DeltaTime);
		}
	}

	UpdateVisuals(DeltaTime);
}

void ALunarRover::UpdateVisuals(float DeltaTime)
{
	// 1. 喇叭闪烁车头灯
	if (HornFlashTimer > 0.0f)
	{
		HornFlashTimer -= DeltaTime;
		const float Pulse = 1.0f + 0.55f * FMath::Abs(FMath::Sin(HornFlashTimer * 16.0f));
		HeadlightBeam2D->SetRelativeScale3D(FVector(2.8f * Pulse, 1.6f * Pulse, 0.02f));
	}
	else
	{
		HeadlightBeam2D->SetRelativeScale3D(FVector(2.4f, 1.35f, 0.02f));
	}

	// 2. 车顶阴阳玉恒温核旋转呼吸动画
	if (HasThermalField())
	{
		ThermalCore2D->AddLocalRotation(FRotator(0.0f, 0.0f, 65.0f * DeltaTime));
	}

	// 3. 车顶挂件随车速轻轻摇摆
	const float SwayAmp = (FMath::Abs(CurrentSpeed) > 15.0f) ? 14.0f : 4.0f;
	const float Sway = FMath::Sin(AnimTime * 4.2f) * SwayAmp;
	TeruTeruCharm2D->SetRelativeRotation(FRotator(0.0f, 0.0f, Sway));
	WindChimeCharm2D->SetRelativeRotation(FRotator(0.0f, 0.0f, -Sway * 1.15f));

	// 4. 2 号温室挂车里的发光月见草轻柔呼吸脉动
	if (bHasGreenhouseTrailer)
	{
		const float BloomPulse = 1.0f + 0.08f * FMath::Sin(AnimTime * 2.8f);
		Trailer2FlowerA2D->SetRelativeScale3D(FVector(0.58f * BloomPulse, 0.08f, 0.85f * BloomPulse));
		Trailer2FlowerB2D->SetRelativeScale3D(FVector(0.62f * BloomPulse, 0.08f, 0.96f * BloomPulse));
	}

	// 5. 同步车壁身高刻痕标记高度（随小月兔成长真实升高！）
	if (UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>())
	{
		if (AMoonRabbitCompanion* Rabbit = Sub->GetCompanion())
		{
			const float AlphaH = FMath::Clamp((Rabbit->HeightCm - 70.0f) / 90.0f, 0.0f, 1.0f);
			HeightMarkPin2D->SetRelativeLocation(FVector(-128.0f, 0.0f, FMath::Lerp(78.0f, 158.0f, AlphaH)));
			HeightMarkPin2D->SetVisibility(Rabbit->GrowthStage != ERabbitGrowthStage::NotFound);
		}
	}
}

void ALunarRover::RefreshCharmsAndThermalVisual()
{
	// 1. 娃娃屋双层剖面核心切换：上车/车厢互动时隐藏车壳、现出暖木内饰与驾驶员！
	const bool bShowExterior = !bCutawayInteriorOpen;
	MainExteriorRoot->SetVisibility(bShowExterior, true);
	SeatedDriver2D->SetVisibility(bPlayerInside);

	// 2. 车顶外挂件 & 阴阳玉恒温核
	TeruTeruCharm2D->SetVisibility(bHasTeruTeruCharm);
	MiniBroomCharm2D->SetVisibility(bHasMiniBroomCharm);
	WindChimeCharm2D->SetVisibility(bHasWindChimeCharm);
	ThermalCore2D->SetVisibility(HasThermalField());

	if (HasThermalField())
	{
		ThermalRing2D->SetVisibility(true);
		const float RingScale = ThermalFieldRadius / 50.0f;
		ThermalRing2D->SetRelativeScale3D(FVector(RingScale, RingScale, 0.01f));
	}
	else
	{
		ThermalRing2D->SetVisibility(false);
	}

	// 3. 1 号生活挂车与 2 号温室燃料挂车模块化排布（若只装 2 号则自动贴紧主车屁股，绝不悬空断节！）
	Trailer1Root->SetVisibility(bHasLivingTrailer, true);
	if (bHasLivingTrailer)
	{
		Trailer1ExteriorBody2D->SetVisibility(bShowExterior);
		Trailer1ExteriorStripe2D->SetVisibility(bShowExterior);
	}

	Trailer2Root->SetVisibility(bHasGreenhouseTrailer, true);
	if (bHasGreenhouseTrailer)
	{
		Trailer2Root->SetRelativeLocation(FVector(bHasLivingTrailer ? -725.0f : -375.0f, 0.0f, 0.0f));
		Trailer2ExteriorGlass2D->SetVisibility(bShowExterior);
		MaxFuelPercent = 160.0f;
	}
	else
	{
		MaxFuelPercent = 100.0f;
		FuelPercent = FMath::Min(FuelPercent, MaxFuelPercent);
	}
}

void ALunarRover::UnlockLivingTrailer()
{
	if (!bHasLivingTrailer)
	{
		bHasLivingTrailer = true;
		RefreshCharmsAndThermalVisual();
	}
}

void ALunarRover::UnlockGreenhouseTrailer()
{
	if (!bHasGreenhouseTrailer)
	{
		bHasGreenhouseTrailer = true;
		MaxFuelPercent = 160.0f;
		FuelPercent = MaxFuelPercent;
		RefreshCharmsAndThermalVisual();
	}
}

void ALunarRover::SetDriveMode(EVehicleDriveMode NewMode)
{
	if (DriveMode != NewMode)
	{
		DriveMode = NewMode;
		OnDriveModeChanged.Broadcast(DriveMode);
	}
}

void ALunarRover::CycleDriveMode()
{
	if (IsOutOfFuel())
	{
		SetDriveMode(DriveMode == EVehicleDriveMode::Stopped ? EVehicleDriveMode::SyncTerminator : EVehicleDriveMode::Stopped);
		return;
	}

	switch (DriveMode)
	{
	case EVehicleDriveMode::Stopped:        SetDriveMode(EVehicleDriveMode::SyncTerminator); break;
	case EVehicleDriveMode::SyncTerminator: SetDriveMode(EVehicleDriveMode::Cruise); break;
	case EVehicleDriveMode::Cruise:         SetDriveMode(EVehicleDriveMode::Boost); break;
	case EVehicleDriveMode::Boost:          SetDriveMode(EVehicleDriveMode::Stopped); break;
	}
}

FText ALunarRover::NextCassetteTape()
{
	const int32 AvailableCount = FMath::Clamp(UnlockedTapeCount, 1, TapePlaylist.Num());
	CurrentTapeIndex = (CurrentTapeIndex + 1) % AvailableCount;
	const FText Title = TapePlaylist[CurrentTapeIndex];

	if (UMoonAudioSubsystem* Audio = GetWorld()->GetSubsystem<UMoonAudioSubsystem>())
	{
		Audio->SetTapeMelodyIndex(CurrentTapeIndex);
	}

	if (UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>())
	{
		if (AMoonRabbitCompanion* Rabbit = Sub->GetCompanion())
		{
			if (Rabbit->GrowthStage != ERabbitGrowthStage::NotFound && !Rabbit->bStayingAtHome)
			{
				Rabbit->SayBubble(FText::FromString(FString::Printf(TEXT("♪ 换上《%s》啦！我也跟着轻轻打节拍~"), *Title.ToString())), 5.5f);
			}
		}
	}
	return Title;
}

FText ALunarRover::UnlockNextHiddenTape()
{
	if (UnlockedTapeCount < TapePlaylist.Num())
	{
		UnlockedTapeCount++;
		CurrentTapeIndex = UnlockedTapeCount - 1;
		if (UMoonAudioSubsystem* Audio = GetWorld()->GetSubsystem<UMoonAudioSubsystem>())
		{
			Audio->SetTapeMelodyIndex(CurrentTapeIndex);
		}
		return TapePlaylist[CurrentTapeIndex];
	}
	return FText::GetEmpty();
}

FText ALunarRover::GetCurrentTapeTitle() const
{
	if (TapePlaylist.IsValidIndex(CurrentTapeIndex))
	{
		return TapePlaylist[CurrentTapeIndex];
	}
	return FText::FromString(TEXT("静谧月风白噪音"));
}

void ALunarRover::TriggerHornCall()
{
	HornFlashTimer = 1.6f;

	if (UMoonAudioSubsystem* Audio = GetWorld()->GetSubsystem<UMoonAudioSubsystem>())
	{
		Audio->PlayWarmHorn();
	}

	FText Reply = FText::FromString(TEXT("嘟——！（暖黄色车灯闪烁了两下，照亮了归车的小路）"));

	if (UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>())
	{
		if (AMoonRabbitCompanion* Rabbit = Sub->GetCompanion())
		{
			if (Rabbit->GrowthStage != ERabbitGrowthStage::NotFound && !Rabbit->bStayingAtHome)
			{
				Reply = Rabbit->GenerateHornReply();
			}
		}
	}

	OnHornHonked.Broadcast(Reply);
}

FText ALunarRover::DoodleOnFoggyWindow()
{
	static const TCHAR* Doodles[4] = {
		TEXT("一只圆滚滚的毛玉"),
		TEXT("博丽阴阳玉"),
		TEXT("像团子一样的蓝地球"),
		TEXT("两只长长的兔子耳朵")
	};
	static const TCHAR* Replies[4] = {
		TEXT("噗哈哈！你在起雾的车窗上画的这只毛玉圆得好像团子呀！"),
		TEXT("哇，这个红白圆圈纹样，是漂流物御札上见过的阴阳玉吗？画得真工整~"),
		TEXT("嘻嘻，你把地球画得跟我小时候蜡笔画一样圆！看，我在旁边也补了一颗小星星！"),
		TEXT("是在画我吗？兔耳朵画得这么长，那我也把你的宇航头盔画在旁边，这样就永远在一起啦！")
	};

	const int32 Idx = DoodleCounter % 4;
	DoodleCounter++;
	LatestWindowDoodle = FText::FromString(Doodles[Idx]);

	if (UMoonAudioSubsystem* Audio = GetWorld()->GetSubsystem<UMoonAudioSubsystem>())
	{
		Audio->PlayPetChime();
	}

	FText Reply = FText::FromString(Replies[Idx]);
	if (UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>())
	{
		if (AMoonRabbitCompanion* Rabbit = Sub->GetCompanion())
		{
			if (Rabbit->GrowthStage != ERabbitGrowthStage::NotFound && !Rabbit->bStayingAtHome)
			{
				Rabbit->AffectionPoints += 5;
				Rabbit->TalkCareScore += 1.2f;
				Rabbit->SayBubble(Reply, 7.0f);
			}
		}
	}
	return Reply;
}

void ALunarRover::Refuel(float Amount)
{
	FuelPercent = FMath::Clamp(FuelPercent + Amount, 0.0f, MaxFuelPercent);
	if (FuelPercent > 1.0f)
	{
		bNotifiedOutOfFuel = false;
	}
}

bool ALunarRover::IsCarryingRabbitOutdoors() const
{
	if (const UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>())
	{
		if (const AMoonRabbitCompanion* Rabbit = Sub->GetCompanion())
		{
			return Rabbit->GrowthStage != ERabbitGrowthStage::NotFound && !Rabbit->bStayingAtHome;
		}
	}
	return false;
}

void ALunarRover::UpgradeThermalField(float TargetOrBonusRadius)
{
	if (!bHasThermalField)
	{
		bHasThermalField = true;
		ThermalFieldRadius = FMath::Max(680.0f, TargetOrBonusRadius);
	}
	else
	{
		ThermalFieldRadius += TargetOrBonusRadius;
	}
	RefreshCharmsAndThermalVisual();
}

FVector ALunarRover::GetExitLocation() const
{
	return GetActorLocation() + FVector(0.0f, 220.0f, 90.0f);
}

FVector ALunarRover::GetPassengerSeatWorldLocation() const
{
	// 默认副驾窗边（在剖面中层 Y = +4，外壳打开时清晰立在暖木地板上！）
	return GetActorLocation() + FVector(32.0f, 4.0f, 56.0f);
}

TArray<FVector> ALunarRover::GetInteriorActivityWorldLocations() const
{
	const FVector Base = GetActorLocation();
	TArray<FVector> Spots;
	// 主车位点：0=副驾暖窗旁看地球，1=复古磁带机与身高刻痕尺旁
	Spots.Add(Base + FVector(32.0f, 4.0f, 56.0f));
	Spots.Add(Base + FVector(-72.0f, 4.0f, 56.0f));

	// 1 号生活起居挂车：茶桌旁 + 照片墙/粉色小床旁
	if (bHasLivingTrailer)
	{
		const FVector T1 = Trailer1Root->GetComponentLocation();
		Spots.Add(T1 + FVector(78.0f, 4.0f, 56.0f));
		Spots.Add(T1 + FVector(-55.0f, 4.0f, 56.0f));
	}

	// 2 号东方月见草温室挂车：发光月见草花盆旁
	if (bHasGreenhouseTrailer)
	{
		const FVector T2 = Trailer2Root->GetComponentLocation();
		Spots.Add(T2 + FVector(28.0f, 4.0f, 56.0f));
	}
	return Spots;
}

FVector ALunarRover::GetRabbitSleepWorldLocation() const
{
	if (bHasLivingTrailer)
	{
		return Trailer1Root->GetComponentLocation() + FVector(-76.0f, 5.0f, 76.0f);
	}
	return GetActorLocation() + FVector(-20.0f, 4.0f, 56.0f);
}
