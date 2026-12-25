// Copyright TouHou MoonTravel. All Rights Reserved.

#include "Vehicle/LunarRover.h"
#include "Core/MoonPixelArtSubsystem.h"
#include "ProceduralMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Systems/TerminatorSubsystem.h"
#include "Systems/MoonAudioManager.h"
#include "Companion/MoonRabbitCompanion.h"
#include "Player/MoonTravelCharacter.h"
#include "Components/StaticMeshComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"

namespace
{
	// 严格提炼自用户手绘侧视图的工业冷灰 × 霓虹蓝 × 暖木内饰调色板
	const FLinearColor ColHullDarkGray   (0.22f, 0.23f, 0.26f, 1.0f);
	const FLinearColor ColHullMidGray    (0.35f, 0.36f, 0.40f, 1.0f);
	const FLinearColor ColHullLightGray  (0.62f, 0.67f, 0.72f, 1.0f); // 中段气闸门浅灰装甲
	const FLinearColor ColTowerPurpleGray(0.46f, 0.44f, 0.50f, 1.0f); // 尾部散热立柱与储藏箱框
	const FLinearColor ColTrackDark      (0.14f, 0.15f, 0.17f, 1.0f);
	const FLinearColor ColWheelSteel     (0.64f, 0.70f, 0.76f, 1.0f);
	const FLinearColor ColFenderNeonBlue (0.16f, 0.48f, 0.98f, 1.0f); // 标志性亮蓝挡泥护板与导轨
	const FLinearColor ColWindowIceBlue  (0.42f, 0.84f, 0.96f, 1.0f); // 标志性冰蓝玻璃窗
	const FLinearColor ColWindowWarmGlow (1.00f, 0.86f, 0.52f, 1.0f); // 内部点亮后的暖黄窗光
	const FLinearColor ColCargoDark      (0.28f, 0.29f, 0.33f, 1.0f);
	const FLinearColor ColSolarBlue      (0.15f, 0.22f, 0.42f, 1.0f);
	const FLinearColor ColWoodWall       (0.48f, 0.32f, 0.20f, 1.0f); // 2F 日式暖木墙
	const FLinearColor ColTatamiFloor    (0.76f, 0.69f, 0.45f, 1.0f); // 2F 榻榻米地板
	const FLinearColor ColDeckSteelFloor (0.30f, 0.34f, 0.40f, 1.0f); // 1F 工业甲板地板
}

ALunarRover::ALunarRover()
{
	PrimaryActorTick.bCanEverTick = true;

	RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	SetRootComponent(RootScene);

	MainInteriorRoot = CreateDefaultSubobject<USceneComponent>(TEXT("MainInteriorRoot"));
	MainInteriorRoot->SetupAttachment(RootScene);

	MainExteriorRoot = CreateDefaultSubobject<USceneComponent>(TEXT("MainExteriorRoot"));
	MainExteriorRoot->SetupAttachment(RootScene);

	LivingBedroomModuleRoot = CreateDefaultSubobject<USceneComponent>(TEXT("LivingBedroomModuleRoot"));
	LivingBedroomModuleRoot->SetupAttachment(MainInteriorRoot);

	GreenhouseModuleRoot = CreateDefaultSubobject<USceneComponent>(TEXT("GreenhouseModuleRoot"));
	GreenhouseModuleRoot->SetupAttachment(MainInteriorRoot);

	// =========================================================================
	// 1. 底盘行走部（全长 ~1420 cm，高 ~540 cm，完美对齐“成年人身高 = 156cm”的巨舰比例！）
	// =========================================================================
	// 底层深色车架大梁
	MakeRectPart(TEXT("ChassisUnderbeam"), RootScene, FVector(-20.0f, 4.0f, 118.0f), FVector(11.6f, 0.16f, 0.56f), ColTrackDark);

	// 贯通底盘侧裙的亮蓝色霓虹导轨线（解锁 Lv.1 恒温带后会变暖金橙！）
	ChassisNeonRail2D = MakeRectPart(TEXT("ChassisNeonRail2D"), RootScene, FVector(-20.0f, 18.0f, 146.0f), FVector(11.4f, 0.08f, 0.14f), ColFenderNeonBlue);

	// 前 / 中 / 后 3 组大型三角形履带轮（每组外履带 + 3 只浅灰滚动负重轮 + 顶部亮蓝弧形护板！）
	const float TrackCentersX[3] = { -420.0f, -60.0f, 320.0f };
	for (int32 t = 0; t < 3; ++t)
	{
		const float CX = TrackCentersX[t];
		// 履带下底边 + 左右斜履带构成清晰的三角形履带轮廓
		MakeRectPart(*FString::Printf(TEXT("TrackBase_%d"), t),   RootScene, FVector(CX, 16.0f, 42.0f),  FVector(2.35f, 0.12f, 0.52f), ColTrackDark);
		MakeRectPart(*FString::Printf(TEXT("TrackSlopeL_%d"), t), RootScene, FVector(CX - 48.0f, 16.0f, 84.0f), FVector(1.38f, 0.12f, 0.36f), ColTrackDark, FRotator(0.0f, 0.0f, -40.0f));
		MakeRectPart(*FString::Printf(TEXT("TrackSlopeR_%d"), t), RootScene, FVector(CX + 48.0f, 16.0f, 84.0f), FVector(1.38f, 0.12f, 0.36f), ColTrackDark, FRotator(0.0f, 0.0f, 40.0f));

		// 顶部亮蓝装甲挡泥护板（三段折线完美还原手绘蓝护板）
		MakeRectPart(*FString::Printf(TEXT("FenderTop_%d"), t), RootScene, FVector(CX, 20.0f, 144.0f), FVector(1.55f, 0.10f, 0.18f), ColFenderNeonBlue);
		MakeRectPart(*FString::Printf(TEXT("FenderL_%d"), t),   RootScene, FVector(CX - 98.0f, 20.0f, 118.0f), FVector(0.85f, 0.10f, 0.16f), ColFenderNeonBlue, FRotator(0.0f, 0.0f, -38.0f));
		MakeRectPart(*FString::Printf(TEXT("FenderR_%d"), t),   RootScene, FVector(CX + 98.0f, 20.0f, 118.0f), FVector(0.85f, 0.10f, 0.16f), ColFenderNeonBlue, FRotator(0.0f, 0.0f, 38.0f));

		// 每组履带内呈三角形排布的 3 只负重轮（行驶时同步旋转！）
		const FVector WheelRel[3] = {
			FVector(CX,        22.0f, 92.0f),
			FVector(CX - 54.0f, 22.0f, 44.0f),
			FVector(CX + 54.0f, 22.0f, 44.0f)
		};
		for (int32 w = 0; w < 3; ++w)
		{
			UStaticMeshComponent* Wheel = MakeCirclePart(*FString::Printf(TEXT("BogieWheel_%d_%d"), t, w), RootScene, WheelRel[w], FVector(0.56f, 0.10f, 0.56f), ColWheelSteel);
			BogieWheels2D.Add(Wheel);
		}
	}

	// 前中履带之间：可液压伸缩的【人员梯】（带 4 条金属踏板纹，停车自动放下接地！）
	PersonnelLadder2D = MakeRectPart(TEXT("PersonnelLadder2D"), RootScene, FVector(130.0f, 22.0f, 88.0f), FVector(1.25f, 0.10f, 1.38f), ColHullLightGray);

	// 车头地面柔光灯扇 & 恒温保护圆环（初始隐藏，升 Lv.1 解锁！）
	HeadlightBeam2D = MakeRectPart(TEXT("HeadlightBeam2D"), RootScene, FVector(920.0f, 0.0f, 14.0f), FVector(4.6f, 2.2f, 0.02f), FLinearColor(0.98f, 0.90f, 0.56f, 1.0f));
	ThermalRing2D = MakeCirclePart(TEXT("ThermalRing2D"), RootScene, FVector(0.0f, 0.0f, 10.0f), FVector(1.0f, 1.0f, 0.01f), FLinearColor(0.98f, 0.62f, 0.22f, 1.0f));
	ThermalRing2D->SetRelativeRotation(FRotator::ZeroRotator);

	// =========================================================================
	// 2. 车尾常驻巨构：上下双层带 X 筋的【储藏货箱】+ 散热百叶立柱 + 红黄绿灯 + 高耸 T 型【天线阵列】
	// =========================================================================
	// 上下双层大型储藏货箱（位于舰体最左侧 X = -620）
	MakeRectPart(TEXT("CargoBoxLower"), RootScene, FVector(-620.0f, 10.0f, 232.0f), FVector(1.55f, 0.16f, 1.48f), ColCargoDark);
	MakeRectPart(TEXT("CargoBoxUpper"), RootScene, FVector(-620.0f, 10.0f, 388.0f), FVector(1.55f, 0.16f, 1.48f), ColCargoDark);
	// 储藏箱经典 X 加强筋
	MakeRectPart(TEXT("CargoXL1"), RootScene, FVector(-620.0f, 18.0f, 232.0f), FVector(1.45f, 0.06f, 0.12f), ColTrackDark, FRotator(0.0f, 0.0f,  42.0f));
	MakeRectPart(TEXT("CargoXL2"), RootScene, FVector(-620.0f, 18.0f, 232.0f), FVector(1.45f, 0.06f, 0.12f), ColTrackDark, FRotator(0.0f, 0.0f, -42.0f));
	MakeRectPart(TEXT("CargoXU1"), RootScene, FVector(-620.0f, 18.0f, 388.0f), FVector(1.45f, 0.06f, 0.12f), ColTrackDark, FRotator(0.0f, 0.0f,  42.0f));
	MakeRectPart(TEXT("CargoXU2"), RootScene, FVector(-620.0f, 18.0f, 388.0f), FVector(1.45f, 0.06f, 0.12f), ColTrackDark, FRotator(0.0f, 0.0f, -42.0f));

	// 货箱满载露角装饰（背包物件 >= 12 件时自动现出！）
	CargoOverflowDecor2D = MakeRectPart(TEXT("CargoOverflowDecor2D"), RootScene, FVector(-620.0f, 14.0f, 482.0f), FVector(1.25f, 0.10f, 0.36f), FLinearColor(0.96f, 0.78f, 0.32f, 1.0f));

	// 尾部散热与状态塔立柱（X = -480）
	MakeRectPart(TEXT("RearTowerBody"), RootScene, FVector(-480.0f, 12.0f, 355.0f), FVector(1.45f, 0.18f, 4.15f), ColTowerPurpleGray);
	// 三道水平百叶散热格栅
	MakeRectPart(TEXT("VentGrille1"), RootScene, FVector(-492.0f, 22.0f, 265.0f), FVector(0.88f, 0.06f, 0.24f), ColHullLightGray);
	MakeRectPart(TEXT("VentGrille2"), RootScene, FVector(-492.0f, 22.0f, 325.0f), FVector(0.88f, 0.06f, 0.24f), ColHullLightGray);
	MakeRectPart(TEXT("VentGrille3"), RootScene, FVector(-492.0f, 22.0f, 385.0f), FVector(0.88f, 0.06f, 0.24f), ColHullLightGray);

	// 散热塔顶端的【红 / 黄 / 绿三色实时状态灯】（外置燃料/温度直觉仪表！）
	StatusRedLamp2D    = MakeRectPart(TEXT("StatusRedLamp2D"),    RootScene, FVector(-442.0f, 23.0f, 520.0f), FVector(0.24f, 0.06f, 0.22f), FLinearColor(0.85f, 0.16f, 0.16f, 1.0f));
	StatusYellowLamp2D = MakeRectPart(TEXT("StatusYellowLamp2D"), RootScene, FVector(-442.0f, 23.0f, 490.0f), FVector(0.24f, 0.06f, 0.22f), FLinearColor(0.95f, 0.80f, 0.20f, 1.0f));
	StatusGreenLamp2D  = MakeRectPart(TEXT("StatusGreenLamp2D"),  RootScene, FVector(-442.0f, 23.0f, 460.0f), FVector(0.24f, 0.06f, 0.22f), FLinearColor(0.24f, 0.92f, 0.36f, 1.0f));

	// 高耸的 T 型【天线阵列】（桁架主桅 + 宽水平发光蓝纹圆盘翼 + 顶端闪烁红警示灯！）
	MakeRectPart(TEXT("AntennaMastMain"),  RootScene, FVector(-505.0f, 8.0f, 700.0f),  FVector(0.32f, 0.10f, 3.20f), ColHullMidGray);
	MakeRectPart(TEXT("AntennaCrossDish"), RootScene, FVector(-505.0f, 12.0f, 745.0f), FVector(3.25f, 0.12f, 0.36f), ColHullLightGray);
	MakeRectPart(TEXT("AntennaBlueTrim"),  RootScene, FVector(-505.0f, 16.0f, 745.0f), FVector(3.15f, 0.06f, 0.12f), ColWindowIceBlue);
	MakeRectPart(TEXT("AntennaStrutL"),    RootScene, FVector(-565.0f, 10.0f, 688.0f), FVector(1.25f, 0.08f, 0.10f), ColHullDarkGray, FRotator(0.0f, 0.0f, -40.0f));
	MakeRectPart(TEXT("AntennaStrutR"),    RootScene, FVector(-445.0f, 10.0f, 688.0f), FVector(1.25f, 0.08f, 0.10f), ColHullDarkGray, FRotator(0.0f, 0.0f,  40.0f));
	AntennaBeaconLight2D = MakeCirclePart(TEXT("AntennaBeaconLight2D"), RootScene, FVector(-462.0f, 14.0f, 808.0f), FVector(0.26f, 0.08f, 0.26f), FLinearColor(1.0f, 0.18f, 0.18f, 1.0f));

	// =========================================================================
	// 3. 车顶设施：3 组斜倾式【太阳能板】+ 车头【逃生口】+ 3 款东方小挂件
	// =========================================================================
	const float SolarPosX[3] = { -280.0f, -50.0f, 180.0f };
	for (int32 s = 0; s < 3; ++s)
	{
		const float SX = SolarPosX[s];
		MakeRectPart(*FString::Printf(TEXT("SolarPedestal_%d"), s), RootScene, FVector(SX - 25.0f, 8.0f, 522.0f), FVector(0.65f, 0.10f, 0.56f), ColTowerPurpleGray);
		MakeRectPart(*FString::Printf(TEXT("SolarPanel_%d"), s),    RootScene, FVector(SX + 12.0f, 12.0f, 560.0f), FVector(1.85f, 0.10f, 0.24f), ColSolarBlue, FRotator(0.0f, 0.0f, 26.0f));
	}

	// 车头顶部【逃生口】圆顶气压阀盖
	MakeRectPart(TEXT("EscapeHatchBase"), RootScene, FVector(485.0f, 12.0f, 512.0f), FVector(0.95f, 0.12f, 0.26f), ColHullMidGray);
	MakeRectPart(TEXT("EscapeHatchCap"),  RootScene, FVector(485.0f, 14.0f, 532.0f), FVector(0.62f, 0.12f, 0.18f), ColHullLightGray);

	// 3 款东方风味挂件（挂在逃生口旁与天线横杆下，随车速轻晃！）
	TeruTeruCharm2D  = MakeRectPart(TEXT("TeruTeruCharm2D"),  RootScene, FVector(560.0f, 18.0f, 478.0f), FVector(0.34f, 0.08f, 0.48f), FLinearColor(0.98f, 0.28f, 0.28f, 1.0f));
	MiniBroomCharm2D = MakeRectPart(TEXT("MiniBroomCharm2D"), RootScene, FVector(-390.0f, 18.0f, 708.0f), FVector(1.15f, 0.08f, 0.22f), FLinearColor(0.96f, 0.80f, 0.24f, 1.0f));
	WindChimeCharm2D = MakeRectPart(TEXT("WindChimeCharm2D"), RootScene, FVector(-610.0f, 18.0f, 705.0f), FVector(0.32f, 0.08f, 0.46f), FLinearColor(0.38f, 0.88f, 1.00f, 1.0f));

	// =========================================================================
	// 4. 外部硬核工业装甲壳层（下车拾荒时显示；上车/车厢互动时自动隐去展开双层剖面！）
	// =========================================================================
	// 主船体深灰装甲外墙（1F + 2F 中后部）
	MakeRectPart(TEXT("HullMainExterior"), MainExteriorRoot, FVector(-15.0f, 14.0f, 326.0f), FVector(8.25f, 0.08f, 3.45f), ColHullMidGray);
	// 上檐深灰强化护板条
	MakeRectPart(TEXT("HullUpperTrim"),    MainExteriorRoot, FVector(120.0f, 17.0f, 488.0f), FVector(11.1f, 0.08f, 0.34f), ColHullDarkGray);
	// 1F 中段【浅灰气闸装甲区】 + 弧顶气闸侧门（正对人员梯！）
	MakeRectPart(TEXT("AirlockPanelLight"), MainExteriorRoot, FVector(145.0f, 17.0f, 236.0f), FVector(3.45f, 0.06f, 1.55f), ColHullLightGray);
	AirlockDoor2D = MakeRectPart(TEXT("AirlockDoor2D"), MainExteriorRoot, FVector(130.0f, 20.0f, 224.0f), FVector(0.98f, 0.06f, 1.48f), ColHullDarkGray);
	MakeRectPart(TEXT("AirlockDoorWindow"), MainExteriorRoot, FVector(130.0f, 22.0f, 255.0f), FVector(0.56f, 0.05f, 0.56f), ColWindowIceBlue);

	// 车头右侧前倾折角【巨型全景蓝玻璃舰桥外壳】（横跨 1.5 层！）
	MakeRectPart(TEXT("BridgeFrameOuter"),  MainExteriorRoot, FVector(520.0f, 14.0f, 350.0f), FVector(3.10f, 0.08f, 3.05f), ColHullMidGray);
	BridgeGlassExterior2D = MakeRectPart(TEXT("BridgeGlassExterior2D"), MainExteriorRoot, FVector(545.0f, 19.0f, 342.0f), FVector(2.65f, 0.06f, 2.38f), ColWindowIceBlue);
	// 玻璃斜切下缘质感条
	MakeRectPart(TEXT("BridgeSlopeHull"),   MainExteriorRoot, FVector(465.0f, 17.0f, 198.0f), FVector(2.15f, 0.08f, 0.62f), ColHullDarkGray, FRotator(0.0f, 0.0f, 24.0f));

	// 2F 整排 6 扇均匀排列的小蓝窗（装修后会渐次透出暖黄/樱粉/翠绿灯光！）
	for (int32 w2 = 0; w2 < 6; ++w2)
	{
		const float WX = -345.0f + w2 * 108.0f;
		MakeRectPart(*FString::Printf(TEXT("F2WinFrame_%d"), w2), MainExteriorRoot, FVector(WX, 18.0f, 430.0f), FVector(0.76f, 0.05f, 0.62f), ColTrackDark);
		UStaticMeshComponent* Win = MakeRectPart(*FString::Printf(TEXT("F2WinGlass_%d"), w2), MainExteriorRoot, FVector(WX, 20.0f, 430.0f), FVector(0.62f, 0.05f, 0.48f), ColWindowIceBlue);
		Floor2Windows2D.Add(Win);
	}

	// 1F 后段 3 扇小蓝窗（动力室 & 工坊）
	for (int32 w1 = 0; w1 < 3; ++w1)
	{
		const float WX = -345.0f + w1 * 102.0f;
		MakeRectPart(*FString::Printf(TEXT("F1WinFrame_%d"), w1), MainExteriorRoot, FVector(WX, 18.0f, 232.0f), FVector(0.72f, 0.05f, 0.60f), ColTrackDark);
		UStaticMeshComponent* Win = MakeRectPart(*FString::Printf(TEXT("F1WinGlass_%d"), w1), MainExteriorRoot, FVector(WX, 20.0f, 232.0f), FVector(0.58f, 0.05f, 0.46f), ColWindowIceBlue);
		Floor1Windows2D.Add(Win);
	}

	// =========================================================================
	// 5. 内部双层娃娃屋剖面（上车隐去外壳后惊艳呈现：1F 工业工坊 × 2F 东方暖木三室 × 全景舰桥！）
	// =========================================================================
	// ---- 1F 作业与气闸甲板（Z: 158 ~ 318）----
	MakeRectPart(TEXT("Int1FBackWall"),   MainInteriorRoot, FVector(-15.0f, -10.0f, 238.0f), FVector(8.20f, 0.06f, 1.56f), FLinearColor(0.24f, 0.27f, 0.33f, 1.0f));
	MakeRectPart(TEXT("Int1FFloor"),      MainInteriorRoot, FVector(120.0f, -4.0f,  160.0f), FVector(10.8f, 0.14f, 0.16f), ColDeckSteelFloor);
	// 1F 宇航服整备架（气闸门旁）
	MakeRectPart(TEXT("Int1FSuitRack"),   MainInteriorRoot, FVector(215.0f, -4.0f,  228.0f), FVector(0.95f, 0.06f, 1.15f), ColHullLightGray);
	// 1F -> 2F 室内连接斜楼梯
	MakeRectPart(TEXT("IntStairsTo2F"),   MainInteriorRoot, FVector(-25.0f, -2.0f,  255.0f), FVector(2.25f, 0.08f, 0.22f), FLinearColor(0.72f, 0.56f, 0.34f, 1.0f), FRotator(0.0f, 0.0f, 38.0f));
	// 1F 后段燃料提炼炉与河童工作台
	MakeRectPart(TEXT("IntFuelFurnace"),  MainInteriorRoot, FVector(-295.0f, -3.0f, 224.0f), FVector(1.45f, 0.08f, 1.10f), FLinearColor(0.86f, 0.42f, 0.18f, 1.0f));
	// 1F 车载恒温核心槽（Lv.1 解锁后亮起旋转金橙阴阳玉恒温核心！）
	InteriorThermalCore2D = MakeRectPart(TEXT("InteriorThermalCore2D"), MainInteriorRoot, FVector(-165.0f, -2.0f, 232.0f), FVector(0.82f, 0.08f, 0.82f), FLinearColor(1.00f, 0.65f, 0.20f, 1.0f));

	// ---- 前部通高全景舰桥（Z: 196 ~ 478）----
	MakeRectPart(TEXT("IntBridgeBack"),   MainInteriorRoot, FVector(520.0f, -10.0f, 336.0f), FVector(2.95f, 0.06f, 2.75f), FLinearColor(0.10f, 0.16f, 0.28f, 1.0f));
	MakeRectPart(TEXT("IntBridgeConsole"),MainInteriorRoot, FVector(605.0f, -3.0f,  258.0f), FVector(0.85f, 0.08f, 0.86f), ColHullMidGray);
	MakeRectPart(TEXT("IntBridgeSeat"),   MainInteriorRoot, FVector(515.0f, -3.0f,  248.0f), FVector(0.62f, 0.08f, 0.72f), FLinearColor(0.68f, 0.38f, 0.22f, 1.0f));
	// 玩家上车后坐在舰桥驾驶座上的绿衣宇航员身影！
	SeatedDriver2D = MakeRectPart(TEXT("SeatedDriver2D"), MainInteriorRoot, FVector(522.0f, 4.0f, 286.0f), FVector(0.58f, 0.08f, 1.15f), FLinearColor(0.30f, 0.88f, 0.44f, 1.0f));

	// ---- 2F 暖木生活居住甲板（对应外部 6 扇蓝窗！Z: 326 ~ 482）----
	MakeRectPart(TEXT("Int2FBackWall"),   MainInteriorRoot, FVector(-15.0f, -10.0f, 404.0f), FVector(8.20f, 0.06f, 1.54f), ColWoodWall);
	MakeRectPart(TEXT("Int2FFloor"),      MainInteriorRoot, FVector(-15.0f, -4.0f,  326.0f), FVector(8.25f, 0.14f, 0.16f), ColTatamiFloor);
	MakeRectPart(TEXT("Int2FWarmLamp"),   MainInteriorRoot, FVector(-15.0f, -4.0f,  474.0f), FVector(7.20f, 0.06f, 0.12f), ColWindowWarmGlow);

	// 2F 前 2 窗（常驻基础暖木茶室：矮茶桌 + 东方磁带机 + 身高刻痕尺）
	MakeRectPart(TEXT("Int2FTeaTable"),   MainInteriorRoot, FVector(215.0f, -2.0f,  358.0f), FVector(1.05f, 0.08f, 0.44f), FLinearColor(0.84f, 0.56f, 0.28f, 1.0f));
	MakeRectPart(TEXT("Int2FCassette"),   MainInteriorRoot, FVector(310.0f, -2.0f,  388.0f), FVector(0.58f, 0.08f, 0.38f), FLinearColor(0.24f, 0.28f, 0.36f, 1.0f));
	MakeRectPart(TEXT("Int2FHeightRuler"),MainInteriorRoot, FVector(122.0f, -4.0f,  404.0f), FVector(0.16f, 0.06f, 1.24f), FLinearColor(0.92f, 0.86f, 0.70f, 1.0f));
	HeightMarkPin2D = MakeRectPart(TEXT("HeightMarkPin2D"), MainInteriorRoot, FVector(122.0f, 0.0f, 368.0f), FVector(0.36f, 0.06f, 0.10f), FLinearColor(1.0f, 0.46f, 0.68f, 1.0f));

	// 2F 中 2 窗（bHasLivingTrailer 解锁：女儿专属樱粉软床 + 拍立得照片墙 + 小书架！）
	MakeRectPart(TEXT("Int2FRabbitBed"),   LivingBedroomModuleRoot, FVector(-35.0f, -2.0f,  356.0f), FVector(1.55f, 0.08f, 0.48f), FLinearColor(0.98f, 0.66f, 0.82f, 1.0f));
	MakeRectPart(TEXT("Int2FPhotoWall"),   LivingBedroomModuleRoot, FVector(-35.0f, -4.0f,  428.0f), FVector(1.68f, 0.06f, 0.54f), FLinearColor(0.96f, 0.92f, 0.76f, 1.0f));
	MakeRectPart(TEXT("Int2FBookshelf"),   LivingBedroomModuleRoot, FVector(52.0f,  -3.0f,  392.0f), FVector(0.65f, 0.08f, 1.10f), FLinearColor(0.70f, 0.46f, 0.26f, 1.0f));

	// 2F 后 2 窗（bHasGreenhouseTrailer 解锁：发光月见草玻璃花盆 + 铃仙波动电台 + 扩容燃料槽！）
	GreenhouseFlowerA2D = MakeRectPart(TEXT("GreenhouseFlowerA2D"), GreenhouseModuleRoot, FVector(-245.0f, -2.0f, 376.0f), FVector(0.56f, 0.08f, 0.82f), FLinearColor(0.42f, 0.96f, 0.58f, 1.0f));
	GreenhouseFlowerB2D = MakeRectPart(TEXT("GreenhouseFlowerB2D"), GreenhouseModuleRoot, FVector(-185.0f, -2.0f, 382.0f), FVector(0.60f, 0.08f, 0.94f), FLinearColor(0.96f, 0.98f, 0.48f, 1.0f));
	MakeRectPart(TEXT("Int2FRadioDesk"),   GreenhouseModuleRoot, FVector(-345.0f, -2.0f, 378.0f), FVector(0.95f, 0.08f, 0.86f), FLinearColor(0.68f, 0.46f, 0.98f, 1.0f));

	// =========================================================================
	// 6. HD-2D 像素受光动态点光源（放在精灵立牌前方 +Y 处，让像素法线吃满立体暖光！）
	// =========================================================================
	RoverCabinWarmLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("RoverCabinWarmLight"));
	RoverCabinWarmLight->SetupAttachment(RootScene);
	RoverCabinWarmLight->SetRelativeLocation(FVector(55.0f, 145.0f, 395.0f));
	RoverCabinWarmLight->bUseInverseSquaredFalloff = false;
	RoverCabinWarmLight->LightFalloffExponent = 2.0f;
	RoverCabinWarmLight->SetAttenuationRadius(1180.0f);
	RoverCabinWarmLight->SetLightColor(FLinearColor(1.0f, 0.78f, 0.46f));
	RoverCabinWarmLight->SetIntensity(4.5f);
	RoverCabinWarmLight->SetCastShadows(false);

	RoverHeadlightPoint = CreateDefaultSubobject<UPointLightComponent>(TEXT("RoverHeadlightPoint"));
	RoverHeadlightPoint->SetupAttachment(RootScene);
	RoverHeadlightPoint->SetRelativeLocation(FVector(960.0f, 150.0f, 240.0f));
	RoverHeadlightPoint->bUseInverseSquaredFalloff = false;
	RoverHeadlightPoint->LightFalloffExponent = 2.1f;
	RoverHeadlightPoint->SetAttenuationRadius(1520.0f);
	RoverHeadlightPoint->SetLightColor(FLinearColor(1.0f, 0.93f, 0.76f));
	RoverHeadlightPoint->SetIntensity(7.8f);
	RoverHeadlightPoint->SetCastShadows(false);

	RoverThermalCoreLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("RoverThermalCoreLight"));
	RoverThermalCoreLight->SetupAttachment(RootScene);
	RoverThermalCoreLight->SetRelativeLocation(FVector(-140.0f, 125.0f, 260.0f));
	RoverThermalCoreLight->bUseInverseSquaredFalloff = false;
	RoverThermalCoreLight->LightFalloffExponent = 2.0f;
	RoverThermalCoreLight->SetAttenuationRadius(1050.0f);
	RoverThermalCoreLight->SetLightColor(FLinearColor(1.0f, 0.62f, 0.22f));
	RoverThermalCoreLight->SetIntensity(0.0f);
	RoverThermalCoreLight->SetVisibility(false);
	RoverThermalCoreLight->SetCastShadows(false);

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

UStaticMeshComponent* ALunarRover::MakeRectPart(const FName& Name, USceneComponent* Parent, const FVector& Loc, const FVector& Scale, const FLinearColor& Color, const FRotator& Rot)
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MatFinder(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	UStaticMeshComponent* Comp = CreateDefaultSubobject<UStaticMeshComponent>(Name);
	Comp->SetupAttachment(Parent);
	Comp->SetRelativeLocation(Loc);
	Comp->SetRelativeRotation(Rot);
	Comp->SetRelativeScale3D(Scale);
	Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Comp->SetCastShadow(false);
	if (CubeFinder.Succeeded()) Comp->SetStaticMesh(CubeFinder.Object);
	if (MatFinder.Succeeded()) Comp->SetMaterial(0, MatFinder.Object);
	Comp->ComponentTags.Add(*FString::Printf(TEXT("Color:%f,%f,%f"), Color.R, Color.G, Color.B));
	return Comp;
}

UStaticMeshComponent* ALunarRover::MakeCirclePart(const FName& Name, USceneComponent* Parent, const FVector& Loc, const FVector& Scale, const FLinearColor& Color)
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MatFinder(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	UStaticMeshComponent* Comp = CreateDefaultSubobject<UStaticMeshComponent>(Name);
	Comp->SetupAttachment(Parent);
	Comp->SetRelativeLocation(Loc);
	Comp->SetRelativeRotation(FRotator(0.0f, 0.0f, 90.0f));
	Comp->SetRelativeScale3D(Scale);
	Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Comp->SetCastShadow(false);
	if (CylFinder.Succeeded()) Comp->SetStaticMesh(CylFinder.Object);
	if (MatFinder.Succeeded()) Comp->SetMaterial(0, MatFinder.Object);
	Comp->ComponentTags.Add(*FString::Printf(TEXT("Color:%f,%f,%f"), Color.R, Color.G, Color.B));
	return Comp;
}

void ALunarRover::SetColor(UStaticMeshComponent* Comp, const FLinearColor& Color)
{
	if (!Comp) return;
	UMaterialInstanceDynamic* MID = Cast<UMaterialInstanceDynamic>(Comp->GetMaterial(0));
	if (!MID)
	{
		MID = Comp->CreateAndSetMaterialInstanceDynamic(0);
	}
	if (MID)
	{
		MID->SetVectorParameterValue(TEXT("Color"), Color);
	}
}

void ALunarRover::BeginPlay()
{
	Super::BeginPlay();

	// 自动应用构造函数中标记的所有 2D 占位色板，干净零遗漏
	TArray<UStaticMeshComponent*> AllMeshes;
	GetComponents<UStaticMeshComponent>(AllMeshes);
	for (UStaticMeshComponent* M : AllMeshes)
	{
		if (!M) continue;
		for (const FName& Tag : M->ComponentTags)
		{
			const FString TagStr = Tag.ToString();
			if (TagStr.StartsWith(TEXT("Color:")))
			{
				TArray<FString> Parts;
				TagStr.Mid(6).ParseIntoArray(Parts, TEXT(","));
				if (Parts.Num() == 3)
				{
					SetColor(M, FLinearColor(FCString::Atof(*Parts[0]), FCString::Atof(*Parts[1]), FCString::Atof(*Parts[2]), 1.0f));
				}
			}
		}
	}

	// 接入统一像素风双层履带陆行舰（外部工业硬核涂装 + 内部双层暖木娃娃屋剖面 + 驾驶座玩家身影！）
	if (UMoonPixelArtSubsystem* PixelSub = GetWorld()->GetSubsystem<UMoonPixelArtSubsystem>())
	{
		ExteriorPixelSprite = PixelSub->CreatePixelSpriteQuad(
			this, RootScene, TEXT("ExteriorPixelSprite"),
			TEXT("landship_exterior.png"), 1520.0f, 0.0f, true, false, FVector(40.0f, 18.0f, 10.0f));
		InteriorPixelSprite = PixelSub->CreatePixelSpriteQuad(
			this, RootScene, TEXT("InteriorPixelSprite"),
			TEXT("landship_interior.png"), 1520.0f, 0.0f, true, false, FVector(40.0f, -12.0f, 10.0f));
		SeatedDriverPixelSprite = PixelSub->CreatePixelSpriteQuad(
			this, RootScene, TEXT("SeatedDriverPixelSprite"),
			TEXT("player_astronaut.png"), 0.0f, 148.0f, true, false, FVector(585.0f, 2.0f, 290.0f));

		if (ExteriorPixelSprite && InteriorPixelSprite)
		{
			bUsingPixelSprites = true;
			// 隐去旧方块骨架，仅保留地面恒温保护圆环、车头地面灯扇、天线闪灯与三色状态叠加灯！
			for (UStaticMeshComponent* M : AllMeshes)
			{
				if (!M) continue;
				if (M == ThermalRing2D || M == HeadlightBeam2D || M == AntennaBeaconLight2D || M == TeruTeruCharm2D || M == MiniBroomCharm2D || M == WindChimeCharm2D)
				{
					continue;
				}
				M->SetVisibility(false);
			}
			// 精准对齐像素陆行舰的天线顶端红灯与东方小挂件位置
			AntennaBeaconLight2D->SetRelativeLocation(FVector(-444.0f, 24.0f, 960.0f));
			TeruTeruCharm2D->SetRelativeLocation(FVector(550.0f, 24.0f, 645.0f));
			MiniBroomCharm2D->SetRelativeLocation(FVector(-380.0f, 24.0f, 845.0f));
			WindChimeCharm2D->SetRelativeLocation(FVector(-585.0f, 24.0f, 840.0f));
		}
	}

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
	case EVehicleDriveMode::SyncTerminator: TargetSpeed = SyncSpeed;   BaseFuelBurn = 0.0f;  break; // 3 组太阳能板支撑 0 油耗随线爬行！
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
					Player->ShowNotice(FText::FromString(TEXT("燃料耗尽！目前仅靠顶部 3 组太阳能板维持随晨昏线同速爬行 — 点击【跳过这段时间】或按 [X] 直接回家！")), 9.0f);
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
					Player->ShowNotice(FText::FromString(TEXT("【随行补给】小月兔在 2F 暖木茶室吃了 1 串月见团子，开心地晃了晃长耳朵~（心情 +4%）")), 5.0f);
					if (AMoonRabbitCompanion* Rabbit = Sub->GetCompanion()) Rabbit->AdjustMood(4.0f);
				}
				else if (Player->Inventory.BasicAlloy > 0)
				{
					Player->Inventory.BasicAlloy--;
					Player->ShowNotice(FText::FromString(TEXT("【随行维生消耗】1F 燃料炉消耗 1 份合金维持 2F 居住甲板暖气。")), 5.0f);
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
		Loc.X = 720.0f;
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
	// 像素陆行舰行驶时的细腻履带微震动（停稳时纹丝不动，开动时有重型机械碾过月尘的厚重感！）
	if (bUsingPixelSprites)
	{
		const float RumbleZ = (FMath::Abs(CurrentSpeed) > 8.0f) ? (FMath::Abs(FMath::Sin(AnimTime * 12.0f)) * 4.5f) : 0.0f;
		if (ExteriorPixelSprite) ExteriorPixelSprite->SetRelativeLocation(FVector(40.0f, 18.0f, 10.0f + RumbleZ));
		if (InteriorPixelSprite) InteriorPixelSprite->SetRelativeLocation(FVector(40.0f, -12.0f, 10.0f + RumbleZ));
		if (SeatedDriverPixelSprite) SeatedDriverPixelSprite->SetRelativeLocation(FVector(585.0f, 2.0f, 290.0f + RumbleZ));
	}

	// 1. 停车时【人员梯】平滑液压放下接地，发车巡航时自动向上收起！
	const float TargetLadder = (FMath::Abs(CurrentSpeed) < 12.0f) ? 1.0f : 0.0f;
	LadderDeployAlpha = FMath::FInterpTo(LadderDeployAlpha, TargetLadder, DeltaTime, 5.0f);
	const float LadderScaleZ = FMath::Lerp(0.32f, 1.38f, LadderDeployAlpha);
	const float LadderCenterZ = FMath::Lerp(142.0f, 88.0f, LadderDeployAlpha);
	PersonnelLadder2D->SetRelativeLocation(FVector(130.0f, 22.0f, LadderCenterZ));
	PersonnelLadder2D->SetRelativeScale3D(FVector(1.25f, 0.10f, LadderScaleZ));

	// 2. 3 组三角履带内的 9 只负重轮同步旋转
	if (FMath::Abs(CurrentSpeed) > 2.0f)
	{
		const float SpinDeg = (CurrentSpeed / 28.0f) * (180.0f / PI) * DeltaTime;
		for (UStaticMeshComponent* W : BogieWheels2D)
		{
			if (W) W->AddLocalRotation(FRotator(0.0f, SpinDeg, 0.0f));
		}
	}

	// 3. 高耸天线阵列顶端的红色航空警示灯缓慢呼吸闪烁（远距离找车绝佳地标！）
	const float BeaconPulse = 0.45f + 0.55f * FMath::Abs(FMath::Sin(AnimTime * 2.2f));
	SetColor(AntennaBeaconLight2D, FLinearColor(1.0f * BeaconPulse, 0.14f, 0.14f, 1.0f));

	// 4. 尾部散热立柱【红 / 黄 / 绿三色指示灯】实时映射燃料与宜居带状态！
	const UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>();
	const bool bInBand = Sub ? Sub->IsInsideHabitableBand(GetActorLocation().X) : true;
	const bool bRedActive    = IsOutOfFuel() || (!bInBand && !HasThermalField());
	const bool bYellowActive = !bRedActive && (FuelPercent < 35.0f || DriveMode == EVehicleDriveMode::Boost);
	const bool bGreenActive  = !bRedActive && !bYellowActive;

	SetColor(StatusRedLamp2D,    bRedActive    ? FLinearColor(1.0f, 0.18f, 0.16f, 1.0f) : FLinearColor(0.24f, 0.10f, 0.10f, 1.0f));
	SetColor(StatusYellowLamp2D, bYellowActive ? FLinearColor(1.0f, 0.85f, 0.18f, 1.0f) : FLinearColor(0.26f, 0.22f, 0.10f, 1.0f));
	SetColor(StatusGreenLamp2D,  bGreenActive  ? FLinearColor(0.22f, 1.0f, 0.36f, 1.0f) : FLinearColor(0.10f, 0.24f, 0.12f, 1.0f));

	// 5. 喇叭闪烁车头灯 & HD-2D 真实车头光束脉冲
	if (HornFlashTimer > 0.0f)
	{
		HornFlashTimer -= DeltaTime;
		const float Pulse = 1.0f + 0.55f * FMath::Abs(FMath::Sin(HornFlashTimer * 16.0f));
		HeadlightBeam2D->SetRelativeScale3D(FVector(4.6f * Pulse, 2.2f * Pulse, 0.02f));
		if (RoverHeadlightPoint) RoverHeadlightPoint->SetIntensity(9.5f * Pulse);
	}
	else
	{
		HeadlightBeam2D->SetRelativeScale3D(FVector(4.2f, 2.0f, 0.02f));
		if (RoverHeadlightPoint) RoverHeadlightPoint->SetIntensity(7.8f);
	}
	if (RoverThermalCoreLight && HasThermalField())
	{
		RoverThermalCoreLight->SetIntensity(6.2f + 1.4f * FMath::Sin(AnimTime * 3.2f));
	}

	// 6. 1F 阴阳玉恒温核心旋转 & 2F 月见草花盆呼吸 & 车顶东方挂件摇摆
	if (HasThermalField())
	{
		InteriorThermalCore2D->AddLocalRotation(FRotator(0.0f, 0.0f, 65.0f * DeltaTime));
	}
	const float SwayAmp = (FMath::Abs(CurrentSpeed) > 15.0f) ? 14.0f : 4.0f;
	const float Sway = FMath::Sin(AnimTime * 4.2f) * SwayAmp;
	TeruTeruCharm2D->SetRelativeRotation(FRotator(0.0f, 0.0f, Sway));
	WindChimeCharm2D->SetRelativeRotation(FRotator(0.0f, 0.0f, -Sway * 1.15f));

	if (bHasGreenhouseTrailer)
	{
		const float BloomPulse = 1.0f + 0.08f * FMath::Sin(AnimTime * 2.8f);
		GreenhouseFlowerA2D->SetRelativeScale3D(FVector(0.56f * BloomPulse, 0.08f, 0.82f * BloomPulse));
		GreenhouseFlowerB2D->SetRelativeScale3D(FVector(0.60f * BloomPulse, 0.08f, 0.94f * BloomPulse));
	}

	// 7. 同步 2F 身高刻痕尺标记 + 尾部货箱满载露角视觉
	if (!bUsingPixelSprites)
	{
		if (Sub)
		{
			if (AMoonRabbitCompanion* Rabbit = Sub->GetCompanion())
			{
				const float AlphaH = FMath::Clamp((Rabbit->HeightCm - 70.0f) / 90.0f, 0.0f, 1.0f);
				HeightMarkPin2D->SetRelativeLocation(FVector(122.0f, 0.0f, FMath::Lerp(352.0f, 448.0f, AlphaH)));
				HeightMarkPin2D->SetVisibility(Rabbit->GrowthStage != ERabbitGrowthStage::NotFound);
			}
		}
		if (AMoonTravelCharacter* Player = Cast<AMoonTravelCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)))
		{
			const int32 TotalCargo = Player->Inventory.BasicAlloy + Player->Inventory.MoonCapitalRelic + Player->Inventory.GensokyoDrift;
			CargoOverflowDecor2D->SetVisibility(TotalCargo >= 12);
		}
	}
}

void ALunarRover::RefreshCharmsAndThermalVisual()
{
	// 1. 娃娃屋双层剖面核心切换：上车/车厢互动时隐藏灰装甲外壳，完整露出 1F+2F+舰桥内部！
	if (bUsingPixelSprites)
	{
		MainExteriorRoot->SetVisibility(false, true);
		MainInteriorRoot->SetVisibility(false, true);
		if (ExteriorPixelSprite) ExteriorPixelSprite->SetVisibility(!bCutawayInteriorOpen);
		if (InteriorPixelSprite) InteriorPixelSprite->SetVisibility(bCutawayInteriorOpen);
		if (SeatedDriverPixelSprite) SeatedDriverPixelSprite->SetVisibility(bCutawayInteriorOpen && bPlayerInside);
	}
	else
	{
		MainExteriorRoot->SetVisibility(!bCutawayInteriorOpen, true);
		SeatedDriver2D->SetVisibility(bPlayerInside);
	}

	// 2. 东方挂件与 1F 阴阳玉恒温核心（解锁恒温带时，车身侧裙蓝导轨同步转为温暖金橙护盾光！）
	TeruTeruCharm2D->SetVisibility(bHasTeruTeruCharm);
	MiniBroomCharm2D->SetVisibility(bHasMiniBroomCharm);
	WindChimeCharm2D->SetVisibility(bHasWindChimeCharm);
	InteriorThermalCore2D->SetVisibility(!bUsingPixelSprites && HasThermalField());
	SetColor(ChassisNeonRail2D, HasThermalField() ? FLinearColor(1.0f, 0.65f, 0.18f, 1.0f) : ColFenderNeonBlue);

	if (HasThermalField())
	{
		ThermalRing2D->SetVisibility(true);
		const float RingScale = ThermalFieldRadius / 50.0f;
		ThermalRing2D->SetRelativeScale3D(FVector(RingScale, RingScale, 0.01f));
		if (RoverThermalCoreLight)
		{
			RoverThermalCoreLight->SetVisibility(true);
			RoverThermalCoreLight->SetAttenuationRadius(FMath::Max(1050.0f, ThermalFieldRadius * 1.15f));
			RoverThermalCoreLight->SetIntensity(6.2f);
		}
	}
	else
	{
		ThermalRing2D->SetVisibility(false);
		if (RoverThermalCoreLight)
		{
			RoverThermalCoreLight->SetVisibility(false);
			RoverThermalCoreLight->SetIntensity(0.0f);
		}
	}

	if (RoverCabinWarmLight)
	{
		// 打开娃娃屋双层剖面时，车厢暖木点光源拉亮温柔包裹小月兔与室内像素法线！
		RoverCabinWarmLight->SetIntensity(bCutawayInteriorOpen ? 8.2f : 3.2f);
	}

	// 3. 2F 舱室模块显示 & 外部 6 扇小蓝窗点亮状态（越改装 2F 越温暖透亮！）
	LivingBedroomModuleRoot->SetVisibility(!bUsingPixelSprites && bHasLivingTrailer, true);
	GreenhouseModuleRoot->SetVisibility(!bUsingPixelSprites && bHasGreenhouseTrailer, true);

	for (int32 i = 0; i < Floor2Windows2D.Num(); ++i)
	{
		// 窗 4,5 = 前 2 窗(茶室常暖)，窗 2,3 = 中 2 窗(女儿卧室)，窗 0,1 = 后 2 窗(温室与电台)
		if (i >= 4)
		{
			SetColor(Floor2Windows2D[i], ColWindowWarmGlow);
		}
		else if (i >= 2)
		{
			SetColor(Floor2Windows2D[i], bHasLivingTrailer ? FLinearColor(1.0f, 0.78f, 0.88f, 1.0f) : ColWindowIceBlue);
		}
		else
		{
			SetColor(Floor2Windows2D[i], bHasGreenhouseTrailer ? FLinearColor(0.58f, 0.98f, 0.68f, 1.0f) : ColWindowIceBlue);
		}
	}

	if (bHasGreenhouseTrailer)
	{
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
				Rabbit->SayBubble(FText::FromString(FString::Printf(TEXT("♪ 换上《%s》啦！2F 茶室里回荡着好温柔的旋律~"), *Title.ToString())), 5.5f);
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

	FText Reply = FText::FromString(TEXT("呜——！（陆行舰气笛回荡在月面上，天线红灯与前大灯同步闪烁！）"));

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
		TEXT("噗哈哈！你在全景舰桥的巨型蓝玻璃上画的这只毛玉圆得好像团子呀！"),
		TEXT("哇，这个红白圆圈纹样，是漂流物御札上见过的阴阳玉吗？画在玻璃角上真好看~"),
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
		ThermalFieldRadius = FMath::Max(980.0f, TargetOrBonusRadius);
	}
	else
	{
		ThermalFieldRadius += TargetOrBonusRadius;
	}
	RefreshCharmsAndThermalVisual();
}

FVector ALunarRover::GetLadderWorldLocation() const
{
	// 前中履带之间的人员梯精确坐标（精准对齐像素陆行舰人员梯）
	return GetActorLocation() + FVector(176.0f, 180.0f, 0.0f);
}

FVector ALunarRover::GetExitLocation() const
{
	// 下车时从人员梯稳稳落到月面上！
	return GetActorLocation() + FVector(176.0f, 240.0f, 92.0f);
}

FVector ALunarRover::GetPassengerSeatWorldLocation() const
{
	// 车头巨型全景蓝玻璃副驾观景位（像素陆行舰舰桥软座，外壳合上时能隔窗看见她挥手！）
	return GetActorLocation() + FVector(495.0f, 6.0f, 290.0f);
}

TArray<FVector> ALunarRover::GetInteriorActivityWorldLocations() const
{
	const FVector Base = GetActorLocation();
	TArray<FVector> Spots;
	// 0: 巨型全景蓝玻璃副驾软座看地球
	Spots.Add(Base + FVector(495.0f, 6.0f, 290.0f));
	// 1: 2F 右段暖木茶室（茶壶矮桌 & 墙边身高刻痕尺！）
	Spots.Add(Base + FVector(265.0f, 6.0f, 438.0f));
	// 2: 1F 气闸室 & 宇航服架前张望
	Spots.Add(Base + FVector(215.0f, 6.0f, 212.0f));

	// 3: 2F 中段女儿专属樱粉成长卧室 & 拍立得照片墙
	if (bHasLivingTrailer)
	{
		Spots.Add(Base + FVector(-35.0f, 6.0f, 438.0f));
	}

	// 4: 2F 左段发光月见草花架 & 铃仙紫色电台
	if (bHasGreenhouseTrailer)
	{
		Spots.Add(Base + FVector(-260.0f, 6.0f, 438.0f));
	}
	return Spots;
}

FVector ALunarRover::GetRabbitSleepWorldLocation() const
{
	if (bHasLivingTrailer)
	{
		// 2F 中段女儿专属兔耳樱粉软床！
		return GetActorLocation() + FVector(-40.0f, 6.0f, 456.0f);
	}
	// 未装修 2F 卧室前，先蜷在 2F 暖木茶室榻榻米上打盹
	return GetActorLocation() + FVector(265.0f, 6.0f, 438.0f);
}
