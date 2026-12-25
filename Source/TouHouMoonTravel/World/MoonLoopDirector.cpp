// Copyright TouHou MoonTravel. All Rights Reserved.

#include "World/MoonLoopDirector.h"
#include "Core/MoonPixelArtSubsystem.h"
#include "ProceduralMeshComponent.h"
#include "Systems/TerminatorSubsystem.h"
#include "Systems/MoonAudioManager.h"
#include "Vehicle/LunarRover.h"
#include "Companion/MoonRabbitCompanion.h"
#include "Player/MoonTravelCharacter.h"
#include "World/HomeDomeBase.h"
#include "World/MoonScrapPickup.h"
#include "World/RoadFacility.h"
#include "World/TouhouEncounterActor.h"
#include "Components/StaticMeshComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/DirectionalLight.h"
#include "Kismet/GameplayStatics.h"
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

	// 隐藏默认 3D 模板自带的小地板与斜向投影光，让 2D 画面极度清爽锐利！
	for (TActorIterator<AStaticMeshActor> It(GetWorld()); It; ++It)
	{
		if (AStaticMeshActor* MeshActor = *It)
		{
			if (MeshActor->GetName().Contains(TEXT("Floor")))
			{
				MeshActor->SetActorHiddenInGame(true);
				MeshActor->SetActorEnableCollision(false);
			}
		}
	}
	for (TActorIterator<ADirectionalLight> It(GetWorld()); It; ++It)
	{
		if (ADirectionalLight* OldSun = *It)
		{
			OldSun->SetActorHiddenInGame(true);
			if (UDirectionalLightComponent* LC = Cast<UDirectionalLightComponent>(OldSun->GetLightComponent()))
			{
				LC->SetIntensity(0.0f);
				LC->SetCastShadows(false);
			}
		}
	}

	BuildMoonSurfaceAndLines();
	SpawnCoreActors();
	SpawnSegmentScrapsAndLandmarks();

	if (UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>())
	{
		Sub->OnCycleCompleted.AddDynamic(this, &AMoonLoopDirector::HandleCycleCompleted);
	}

	if (UMoonAudioSubsystem* Audio = GetWorld()->GetSubsystem<UMoonAudioSubsystem>())
	{
		Audio->StartAmbientMusic();
	}
}

void AMoonLoopDirector::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (UMoonAudioSubsystem* Audio = GetWorld()->GetSubsystem<UMoonAudioSubsystem>())
	{
		Audio->PumpAmbientAudio(DeltaTime);
	}

	UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>();
	if (!Sub) return;

	// 首帧待 PlayerPawn 就绪后进入简洁的【开始场景：新游戏 / 继续游戏】，玩家亲自选后再开启晨昏线流动！
	if (!bTriedAutoLoad)
	{
		if (AMoonTravelCharacter* Player = Cast<AMoonTravelCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)))
		{
			bTriedAutoLoad = true;
			Player->OpenMenuMode(EMoonMenuMode::TitleScreen);
		}
	}

	RiftAnimTime += DeltaTime;
	if (GapRiftPixel2D)
	{
		const float Pulse = 1.0f + 0.08f * FMath::Sin(RiftAnimTime * 2.5f);
		GapRiftPixel2D->SetWorldScale3D(FVector(Pulse, 1.0f, Pulse));
	}
	else if (GapRift2D)
	{
		const float Pulse = 1.0f + 0.14f * FMath::Sin(RiftAnimTime * 2.5f);
		GapRift2D->SetWorldScale3D(FVector(12.0f * Pulse, 0.14f, 2.6f * Pulse));
	}

	// ---- 实时同步自主持续移动的 2D 晨昏线三色带（极寒黑夜 | 温暖宜居带 | 灼热白昼）----
	const float CenterX = Sub->TerminatorCenterX;
	const float SafeHalf = Sub->TerminatorSafeHalfWidthX;

	if (HabitableBand2D)
	{
		HabitableBand2D->SetWorldLocation(FVector(CenterX, 0.0f, 3.0f));
	}
	if (DayEdgeLine2D)
	{
		DayEdgeLine2D->SetWorldLocation(FVector(CenterX + SafeHalf, 0.0f, 6.0f));
	}
	if (DayHeatZone2D)
	{
		DayHeatZone2D->SetWorldLocation(FVector(CenterX + SafeHalf + 6000.0f, 0.0f, 4.0f));
	}
	if (NightEdgeLine2D)
	{
		NightEdgeLine2D->SetWorldLocation(FVector(CenterX - SafeHalf, 0.0f, 6.0f));
	}
	if (NightFreezeZone2D)
	{
		NightFreezeZone2D->SetWorldLocation(FVector(CenterX - SafeHalf - 6000.0f, 0.0f, 4.0f));
	}

	// ---- HD-2D 动态晨昏线主光与夜空补光：根据玩家/陆行舰相对晨昏线位置实时扫过像素法线！ ----
	if (Flat2DLight)
	{
		float FocusX = CenterX;
		if (APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0))
		{
			FocusX = PlayerPawn->GetActorLocation().X;
		}
		else if (ALunarRover* RoverForLight = Sub->GetRover())
		{
			FocusX = RoverForLight->GetActorLocation().X;
		}

		// NormPos: -1.5(深蓝极寒黑夜) -> -1.0(夜界) -> 0.0(紫金黄昏中心) -> +1.0(昼界) -> +1.5(炽热金橙白昼)
		const float NormPos = FMath::Clamp((FocusX - CenterX) / FMath::Max(1.0f, SafeHalf), -1.6f, 1.6f);
		const float Alpha01 = FMath::Clamp((NormPos + 1.4f) / 2.8f, 0.0f, 1.0f);

		// 方向光 Yaw 从左前(-62° 地球冷辉) 平滑扫向右前(-130° 白昼烈阳)，顺着 48° 镜头斜打在像素立牌法线上！
		const float TargetYaw   = FMath::Lerp(-62.0f, -130.0f, Alpha01);
		const float TargetPitch = FMath::Lerp(-28.0f, -38.0f,  Alpha01);
		Flat2DLight->SetWorldRotation(FRotator(TargetPitch, TargetYaw, 0.0f));

		FLinearColor SunColor;
		float SunIntensity = 2.4f;
		if (NormPos >= 0.0f)
		{
			const float T = FMath::Clamp(NormPos / 1.35f, 0.0f, 1.0f);
			SunColor = FMath::Lerp(FLinearColor(1.00f, 0.88f, 0.82f), FLinearColor(1.00f, 0.84f, 0.52f), T);
			SunIntensity = FMath::Lerp(2.55f, 4.95f, T);
		}
		else
		{
			const float T = FMath::Clamp(-NormPos / 1.35f, 0.0f, 1.0f);
			SunColor = FMath::Lerp(FLinearColor(1.00f, 0.88f, 0.82f), FLinearColor(0.32f, 0.48f, 0.96f), T);
			SunIntensity = FMath::Lerp(2.55f, 0.65f, T);
		}
		Flat2DLight->SetLightColor(SunColor);
		Flat2DLight->SetIntensity(SunIntensity);

		if (NightFillLight)
		{
			const FLinearColor FillCol = FMath::Lerp(FLinearColor(0.24f, 0.30f, 0.64f), FLinearColor(0.68f, 0.56f, 0.72f), Alpha01);
			NightFillLight->SetLightColor(FillCol);
			NightFillLight->SetIntensity(FMath::Lerp(0.42f, 0.75f, Alpha01));
		}
	}

	if (ALunarRover* Rover = Sub->GetRover())
	{
		const float RoverX = Rover->GetActorLocation().X;
		const FVector EarthPos(RoverX + 420.0f, -(Sub->MapHalfWidthY + 860.0f), 660.0f);
		if (BlueEarthPixel2D)
		{
			BlueEarthPixel2D->SetWorldLocation(EarthPos);
		}
		else if (BlueEarth2D)
		{
			BlueEarth2D->SetWorldLocation(EarthPos);
		}

		const EMoonLoopSegment Seg = Sub->GetSegmentAtX(RoverX);
		if (!bTriggeredDangoStallEvent && Seg == EMoonLoopSegment::JadeRabbitRuins)
		{
			bTriggeredDangoStallEvent = true;
			Sub->BroadcastRadioMessage(
				FText::FromString(TEXT("【玉兔捣药场遗迹 · 铃瑚 & 清兰】")),
				FText::FromString(TEXT("嗨——那边开房车的旅人！前面路北边就是我们的【玉兔团子补给站】，趁宜居带刚好扫过来，下车按 [E] 换发饰和团子吧~"))
			);
		}
		else if (!bTriggeredMaribelCliffEvent && Seg == EMoonLoopSegment::RainbowBayCliff)
		{
			bTriggeredMaribelCliffEvent = true;
			Sub->BroadcastRadioMessage(
				FText::FromString(TEXT("【虹湾观星崖 · 秘封俱乐部残影】")),
				FText::FromString(TEXT("莲子：“梅莉你看，晨昏线的光影带着蓝地球一路向右缓缓流过呢。” ——路北观测站有她们的星光残影，靠近按 [E] 聊聊吧！"))
			);
		}
	}
}

UStaticMeshComponent* AMoonLoopDirector::AddFlatRect2D(const FName& Name, const FVector& Loc, const FVector& Scale, const FLinearColor& Color, bool bEnableCollision)
{
	UStaticMesh* CubeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UMaterialInterface* BasicMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	UStaticMeshComponent* Comp = NewObject<UStaticMeshComponent>(this, Name);
	Comp->SetupAttachment(RootScene);
	Comp->SetStaticMesh(CubeMesh);
	Comp->SetMaterial(0, BasicMat);
	Comp->SetWorldLocation(Loc);
	Comp->SetWorldScale3D(Scale);
	Comp->SetCastShadow(false);
	Comp->SetCollisionEnabled(bEnableCollision ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
	Comp->SetCollisionResponseToAllChannels(bEnableCollision ? ECR_Block : ECR_Ignore);
	Comp->RegisterComponent();

	if (UMaterialInstanceDynamic* MID = Comp->CreateAndSetMaterialInstanceDynamic(0))
	{
		MID->SetVectorParameterValue(TEXT("Color"), Color);
	}
	return Comp;
}

UStaticMeshComponent* AMoonLoopDirector::AddFlatCircle2D(const FName& Name, const FVector& Loc, const FVector& Scale, const FLinearColor& Color)
{
	UStaticMesh* CylMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	UMaterialInterface* BasicMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	UStaticMeshComponent* Comp = NewObject<UStaticMeshComponent>(this, Name);
	Comp->SetupAttachment(RootScene);
	Comp->SetStaticMesh(CylMesh);
	Comp->SetMaterial(0, BasicMat);
	Comp->SetWorldLocation(Loc);
	Comp->SetWorldScale3D(Scale);
	Comp->SetCastShadow(false);
	Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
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
	const float LoopLen = Sub ? Sub->LoopLength : 36000.0f;
	const float HalfY = Sub ? Sub->MapHalfWidthY : 2400.0f;
	const float SafeHalf = Sub ? Sub->TerminatorSafeHalfWidthX : 3600.0f;

	const float TotalLenX = LoopLen + 8000.0f;
	const float CenterX = LoopLen * 0.5f;

	// 1. 深空纯黑宇宙底层 + 碰撞行走地板（完全匹配概念图的黑底白线风格！）
	AddFlatRect2D(TEXT("DeepSpaceBackdrop"),
		FVector(CenterX, 0.0f, -50.0f),
		FVector(TotalLenX / 100.0f, (HalfY * 4.5f) / 100.0f, 1.0f),
		FLinearColor(0.03f, 0.04f, 0.07f, 1.0f),
		true);

	// 2. 地图范围内暗灰月面基底
	AddFlatRect2D(TEXT("MoonMapBaseBand"),
		FVector(CenterX, 0.0f, 1.0f),
		FVector((LoopLen + 1600.0f) / 100.0f, (HalfY * 2.0f) / 100.0f, 0.02f),
		FLinearColor(0.11f, 0.12f, 0.16f, 1.0f),
		false);

	// 3. 持续向右移动的 2D 晨昏线三段色带（正交顶视一目了然！）
	//    中间：温柔舒适的月面晨昏宜居带（带内上下随意走动全为 22°C！）
	HabitableBand2D = AddFlatRect2D(TEXT("HabitableTerminatorBand"),
		FVector(1200.0f, 0.0f, 3.0f),
		FVector((SafeHalf * 2.0f) / 100.0f, (HalfY * 1.99f) / 100.0f, 0.02f),
		FLinearColor(0.24f, 0.23f, 0.29f, 1.0f),
		false);

	//    前方：白昼灼热带 (+120°C 炽热金橙) + 醒目金黄前界线
	DayHeatZone2D = AddFlatRect2D(TEXT("DayHeatZone2D"),
		FVector(9800.0f, 0.0f, 4.0f),
		FVector(120.0f, (HalfY * 1.99f) / 100.0f, 0.02f),
		FLinearColor(0.54f, 0.31f, 0.10f, 1.0f),
		false);
	DayEdgeLine2D = AddFlatRect2D(TEXT("DayEdgeLine2D"),
		FVector(3800.0f, 0.0f, 6.0f),
		FVector(0.35f, (HalfY * 2.0f) / 100.0f, 0.04f),
		FLinearColor(1.0f, 0.78f, 0.22f, 1.0f),
		false);

	//    后方：黑夜极寒带 (-180°C 深邃蓝黑) + 醒目冰蓝后界线
	NightFreezeZone2D = AddFlatRect2D(TEXT("NightFreezeZone2D"),
		FVector(-7400.0f, 0.0f, 4.0f),
		FVector(120.0f, (HalfY * 1.99f) / 100.0f, 0.02f),
		FLinearColor(0.05f, 0.08f, 0.18f, 1.0f),
		false);
	NightEdgeLine2D = AddFlatRect2D(TEXT("NightEdgeLine2D"),
		FVector(-1400.0f, 0.0f, 6.0f),
		FVector(0.35f, (HalfY * 2.0f) / 100.0f, 0.04f),
		FLinearColor(0.32f, 0.74f, 1.0f, 1.0f),
		false);

	// 4. 概念图 1:1 双红线（载具路线）与双白线（地图上下范围）
	AddFlatRect2D(TEXT("RoadRedLineNorth"),
		FVector(CenterX, -125.0f, 8.0f),
		FVector((LoopLen + 1600.0f) / 100.0f, 0.18f, 0.03f),
		FLinearColor(0.95f, 0.22f, 0.22f, 1.0f));
	AddFlatRect2D(TEXT("RoadRedLineSouth"),
		FVector(CenterX, 125.0f, 8.0f),
		FVector((LoopLen + 1600.0f) / 100.0f, 0.18f, 0.03f),
		FLinearColor(0.95f, 0.22f, 0.22f, 1.0f));

	AddFlatRect2D(TEXT("MapBoundaryWhiteNorth"),
		FVector(CenterX, -HalfY, 9.0f),
		FVector((LoopLen + 1600.0f) / 100.0f, 0.28f, 0.04f),
		FLinearColor(0.96f, 0.97f, 1.0f, 1.0f));
	AddFlatRect2D(TEXT("MapBoundaryWhiteSouth"),
		FVector(CenterX, HalfY, 9.0f),
		FVector((LoopLen + 1600.0f) / 100.0f, 0.28f, 0.04f),
		FLinearColor(0.96f, 0.97f, 1.0f, 1.0f));

	// 5. 终点环月归家金色终线标识 (X = LoopLength)
	AddFlatRect2D(TEXT("FinishLineGold"),
		FVector(LoopLen, 0.0f, 9.0f),
		FVector(0.60f, (HalfY * 2.0f) / 100.0f, 0.04f),
		FLinearColor(1.0f, 0.84f, 0.30f, 1.0f));

	// 6. 玉兔捣药场遗迹像素白玉柱列 + 巨型圆石臼（按 360m 跑道舒展排布）
	UMoonPixelArtSubsystem* PixelSub = GetWorld()->GetSubsystem<UMoonPixelArtSubsystem>();
	for (int32 p = 0; p < 5; ++p)
	{
		const FVector PillarLoc(8600.0f + p * 1150.0f, -1080.0f, 10.0f);
		if (PixelSub && PixelSub->CreatePixelSpriteQuad(this, RootScene, *FString::Printf(TEXT("JadePillarPixel_%d"), p), TEXT("jade_pillar.png"), 0.0f, 360.0f, true, false, PillarLoc))
		{
			continue;
		}
		AddFlatRect2D(*FString::Printf(TEXT("JadePillar2D_%d"), p),
			FVector(PillarLoc.X, PillarLoc.Y, 165.0f),
			FVector(0.75f, 0.10f, 3.3f),
			FLinearColor(0.90f, 0.88f, 0.96f, 1.0f));
	}
	if (!PixelSub || !PixelSub->CreatePixelSpriteQuad(this, RootScene, TEXT("GiantJadeMortarPixel"), TEXT("jade_mortar.png"), 0.0f, 290.0f, true, false, FVector(10600.0f, 980.0f, 10.0f)))
	{
		AddFlatRect2D(TEXT("GiantJadeMortar2D"), FVector(10600.0f, 980.0f, 115.0f), FVector(2.8f, 0.12f, 2.3f), FLinearColor(0.92f, 0.86f, 0.72f, 1.0f));
	}

	// 7. 隙间漂流带像素紫黑隙间裂缝（高悬在北侧空中脉动，带红丝带与眨眼金瞳！）
	if (PixelSub)
	{
		GapRiftPixel2D = PixelSub->CreatePixelSpriteQuad(this, RootScene, TEXT("YukariGapPixel2D"),
			TEXT("yukari_gap.png"), 960.0f, 0.0f, false, false, FVector(19000.0f, -1450.0f, 480.0f));
	}
	if (!GapRiftPixel2D)
	{
		GapRift2D = AddFlatRect2D(TEXT("YukariGapRift2D"),
			FVector(19000.0f, -1450.0f, 460.0f),
			FVector(12.0f, 0.14f, 2.6f),
			FLinearColor(0.62f, 0.18f, 0.82f, 1.0f));
	}

	// 8. 48° 俯斜镜头上缘漆黑宇宙天幕中悬垂的像素风蓝色地球！
	if (PixelSub)
	{
		BlueEarthPixel2D = PixelSub->CreatePixelSpriteQuad(this, RootScene, TEXT("BlueEarthPixel2D"),
			TEXT("blue_earth.png"), 1260.0f, 1260.0f, false, false, FVector(1200.0f, -(HalfY + 860.0f), 660.0f));
	}
	if (!BlueEarthPixel2D)
	{
		BlueEarth2D = AddFlatCircle2D(TEXT("BlueEarth2D"),
			FVector(1200.0f, -(HalfY + 860.0f), 620.0f),
			FVector(11.5f, 0.14f, 11.5f),
			FLinearColor(0.22f, 0.58f, 0.98f, 1.0f));
		BlueEarth2D->SetRelativeRotation(FRotator(0.0f, 0.0f, 90.0f));
	}

	// 9. HD-2D 晨昏线动态主方向光 + 紫蓝柔补光（顺着 48° 镜头斜照像素法线，关闭扁片投影！）
	Flat2DLight = NewObject<UDirectionalLightComponent>(this, TEXT("Flat2DLight"));
	Flat2DLight->SetupAttachment(RootScene);
	Flat2DLight->SetWorldRotation(FRotator(-34.0f, -108.0f, 0.0f));
	Flat2DLight->SetLightColor(FLinearColor(1.0f, 0.90f, 0.80f));
	Flat2DLight->SetIntensity(2.65f);
	Flat2DLight->SetCastShadows(false);
	Flat2DLight->RegisterComponent();

	NightFillLight = NewObject<UDirectionalLightComponent>(this, TEXT("NightFillLight"));
	NightFillLight->SetupAttachment(RootScene);
	NightFillLight->SetWorldRotation(FRotator(-22.0f, -68.0f, 0.0f));
	NightFillLight->SetLightColor(FLinearColor(0.38f, 0.42f, 0.74f));
	NightFillLight->SetIntensity(0.58f);
	NightFillLight->SetCastShadows(false);
	NightFillLight->RegisterComponent();
}

void AMoonLoopDirector::SpawnCoreActors()
{
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	GetWorld()->SpawnActor<AHomeDomeBase>(AHomeDomeBase::StaticClass(), FVector(0.0f, 0.0f, 0.0f), FRotator::ZeroRotator, Params);
	GetWorld()->SpawnActor<ALunarRover>(ALunarRover::StaticClass(), FVector(820.0f, 0.0f, 0.0f), FRotator::ZeroRotator, Params);
	GetWorld()->SpawnActor<AMoonRabbitCompanion>(AMoonRabbitCompanion::StaticClass(), FVector(2550.0f, 520.0f, 0.0f), FRotator::ZeroRotator, Params);

	// 静海旧港小月兔身边的像素废墟玉柱
	UMoonPixelArtSubsystem* PixelSub = GetWorld()->GetSubsystem<UMoonPixelArtSubsystem>();
	if (!PixelSub || !PixelSub->CreatePixelSpriteQuad(this, RootScene, TEXT("RabbitFindRuinsPixel"), TEXT("jade_pillar.png"), 0.0f, 230.0f, true, false, FVector(2740.0f, 520.0f, 10.0f)))
	{
		AddFlatRect2D(TEXT("RabbitFindRuins2D"),
			FVector(2740.0f, 520.0f, 95.0f),
			FVector(1.3f, 0.10f, 1.9f),
			FLinearColor(0.84f, 0.80f, 0.90f, 1.0f));
	}

	if (ATouhouEncounterActor* DangoStall = GetWorld()->SpawnActor<ATouhouEncounterActor>(ATouhouEncounterActor::StaticClass(), FVector(12400.0f, -520.0f, 0.0f), FRotator::ZeroRotator, Params))
	{
		DangoStall->SetupEncounter(ETouhouEncounterKind::RingoSeiranDangoStall);
	}

	if (ATouhouEncounterActor* SecretClub = GetWorld()->SpawnActor<ATouhouEncounterActor>(ATouhouEncounterActor::StaticClass(), FVector(26200.0f, -540.0f, 0.0f), FRotator::ZeroRotator, Params))
	{
		SecretClub->SetupEncounter(ETouhouEncounterKind::SecretSealingClub);
	}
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
		{ 1400.0f,  480.0f, EScrapCategory::BasicAlloy,       TEXT("旧宇航舱钛板"),       TEXT("沉甸甸的金属板，拿去补房子肯定很结实！"), 2 },
		{ 1850.0f, -680.0f, EScrapCategory::BasicAlloy,       TEXT("太阳能板碎片"),       TEXT("擦干净的话还能在月昼里晒太阳蓄电呢~"), 2 },
		{ 2950.0f,  920.0f, EScrapCategory::MoonCapitalRelic, TEXT("破碎的玉兔捣药杵"),   TEXT("咦…总觉得以前在梦里见过好多兔兔一起拿着它捣药呢。"), 1 },
		{ 3850.0f, -1520.0f,EScrapCategory::BasicAlloy,       TEXT("失落的蓄电池外壳"),   TEXT("在宜居带里走到这么远也不冷，真好呀！"), 2 },
		{ 4500.0f,  720.0f, EScrapCategory::GensokyoDrift,    TEXT("博丽神社的褪色御札"), TEXT("红白配色的纸符？从地球飘上来的吗，贴在车里好不好看呀？"), 1 },

		{ 5600.0f, -520.0f, EScrapCategory::MoonCapitalRelic, TEXT("月之都玉石轴承"),     TEXT("摸起来温温的，和外面的石头完全不一样！"), 1 },
		{ 6700.0f,  1360.0f,EScrapCategory::BasicAlloy,       TEXT("旧式玉兔头盔零件"),   TEXT("以后我长大了，也要戴这种留出长耳朵孔的头盔！"), 2 },
		{ 7900.0f, -1150.0f,EScrapCategory::MoonCapitalRelic, TEXT("月兔无线电线圈"),     TEXT("装到中继天线上，说不定能听见地球永远亭前辈的声音哦！"), 2 },
		{ 9200.0f,  640.0f, EScrapCategory::GensokyoDrift,    TEXT("铃瑚遗落的团子纸袋"), TEXT("上面还留着甜甜的桂花香气，嘿嘿，肚子有点饿啦~"), 1 },
		{ 10100.0f,-1620.0f,EScrapCategory::MoonCapitalRelic, TEXT("泛黄的月都星图"),     TEXT("这里画着好多亮晶晶的星座，晚上露营给我讲好不好？"), 2 },

		{ 11200.0f, 580.0f, EScrapCategory::GensokyoDrift,    TEXT("魔理沙炸飞的半截扫帚"), TEXT("上面还冒着一点点星星火花！地球上的魔法使好酷呀！"), 1 },
		{ 12300.0f,-760.0f, EScrapCategory::GensokyoDrift,    TEXT("辉夜的月光《竹取物语》竹简"), TEXT("封着月光文字的竹简！晚上按 [V] 支起帐篷读给我听吧！"), 1 },
		{ 13450.0f, 1580.0f,EScrapCategory::BasicAlloy,       TEXT("河童重工防水齿轮"),     TEXT("刻着一只小河童图案的精致零件，能用来建超棒的设施！"), 3 },
		{ 14600.0f,-1120.0f,EScrapCategory::GensokyoDrift,    TEXT("八云紫掉落的复古磁带"), TEXT("好像是从紫色隙间里滑出来的，放进收音机听听看吧！"), 2 },
		{ 15600.0f, 740.0f, EScrapCategory::GensokyoDrift,    TEXT("人间之里布偶小兔子"),   TEXT("好软好可爱的布偶！等我有自己的小卧室，我要抱着它睡觉~"), 1 },

		{ 17100.0f,-640.0f, EScrapCategory::MoonCapitalRelic, TEXT("观测站棱镜碎片"),       TEXT("对着蓝色地球看过去，折射出彩虹一样的光呢！"), 2 },
		{ 18400.0f, 1320.0f,EScrapCategory::BasicAlloy,       TEXT("轻质月面导轨废料"),     TEXT("拿回去多建几座暖阳灯塔和低重力滑索垫，下次更好逛啦！"), 2 },
		{ 19600.0f,-1480.0f,EScrapCategory::GensokyoDrift,    TEXT("秘封俱乐部手写乐谱"),   TEXT("署名是莲子和梅莉…她们也在地球上仰望同一轮月亮吧。"), 2 },

		{ 21600.0f, 560.0f, EScrapCategory::BasicAlloy,       TEXT("防冻隔热铝箔"),         TEXT("前面就是寒霜归途啦，快到家了，远远都能看见家里的暖光呢！"), 2 },
		{ 22900.0f,-920.0f, EScrapCategory::MoonCapitalRelic, TEXT("发光月见草休眠籽"),     TEXT("带回我们的家园温室或种在路边花坛里，一定会开出漂亮的小花！"), 2 },
		{ 23800.0f, 620.0f, EScrapCategory::BasicAlloy,       TEXT("归途路标残片"),         TEXT("穿过前面的金色终线，我们就绕完月球一圈回到家啦！"), 2 }
	};

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	// 按 360m 跑道等比延展 5 大路段的拾荒物与环形山（每段充裕分布）
	for (const FScrapSeed& S : Seeds)
	{
		const float ScaledX = S.X * 1.44f;
		if (AMoonScrapPickup* Pickup = GetWorld()->SpawnActor<AMoonScrapPickup>(AMoonScrapPickup::StaticClass(), FVector(ScaledX, S.Y, 55.0f), FRotator::ZeroRotator, Params))
		{
			Pickup->ConfigureScrap(S.Cat, FText::FromString(S.Name), FText::FromString(S.Comment), S.Qty);
		}
	}

	// 2D 像素风扁平环形山圆坑贴地装饰（铺满整条 360m 月面）
	UMoonPixelArtSubsystem* PixelSub = GetWorld()->GetSubsystem<UMoonPixelArtSubsystem>();
	for (int32 i = 0; i < 64; ++i)
	{
		const float CraterX = 500.0f + i * 550.0f;
		const float SideSign = (i % 2 == 0) ? 1.0f : -1.0f;
		const float CraterY = SideSign * FMath::FRandRange(340.0f, 2100.0f);
		const float CraterScale = FMath::FRandRange(0.95f, 2.3f);
		if (PixelSub && PixelSub->CreatePixelSpriteQuad(
			this, RootScene, *FString::Printf(TEXT("MoonCraterPixel_%d"), i),
			TEXT("moon_crater.png"), 185.0f * CraterScale, 0.0f, false, true, FVector(CraterX, CraterY, 9.8f)))
		{
			continue;
		}
		AddFlatCircle2D(*FString::Printf(TEXT("MoonCrater2D_%d"), i),
			FVector(CraterX, CraterY, 7.0f),
			FVector(CraterScale, CraterScale, 0.02f),
			FLinearColor(0.18f, 0.19f, 0.24f, 1.0f));
	}
}

void AMoonLoopDirector::HandleCycleCompleted(int32 NewCycleNumber)
{
	bTriggeredDangoStallEvent = false;
	bTriggeredMaribelCliffEvent = false;

	for (TActorIterator<AMoonScrapPickup> It(GetWorld()); It; ++It)
	{
		if (AMoonScrapPickup* Scrap = *It)
		{
			Scrap->RespawnForNewCycle();
		}
	}
}
