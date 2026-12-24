// Copyright TouHou MoonTravel. All Rights Reserved.

#include "Vehicle/LunarRover.h"
#include "Systems/TerminatorSubsystem.h"
#include "Systems/MoonAudioManager.h"
#include "Companion/MoonRabbitCompanion.h"
#include "Components/StaticMeshComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/World.h"

ALunarRover::ALunarRover()
{
	PrimaryActorTick.bCanEverTick = true;

	RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	SetRootComponent(RootScene);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MatFinder(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	auto InitFlatPart = [&](UStaticMeshComponent* Comp, UStaticMesh* Mesh, const FVector& RelLoc, const FVector& RelScale)
	{
		Comp->SetupAttachment(RootScene);
		Comp->SetRelativeLocation(RelLoc);
		Comp->SetRelativeScale3D(RelScale);
		Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Comp->SetCastShadow(false);
		if (Mesh) Comp->SetStaticMesh(Mesh);
		if (MatFinder.Succeeded()) Comp->SetMaterial(0, MatFinder.Object);
	};

	// 48° 经典 2D 纸片侧面立牌复古露营面包车（宽沿 X、高沿 Z、厚度极薄，面向镜头，超有公路电影味！）
	// 下半车身（亮青蓝）
	BodySprite2D = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodySprite2D"));
	InitFlatPart(BodySprite2D, CubeFinder.Object, FVector(0.0f, 0.0f, 75.0f), FVector(3.4f, 0.14f, 0.85f));

	// 上半奶油白车厢
	RoofWindow2D = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RoofWindow2D"));
	InitFlatPart(RoofWindow2D, CubeFinder.Object, FVector(-12.0f, 0.0f, 152.0f), FVector(3.15f, 0.14f, 0.72f));

	// 明亮暖黄色大侧窗（小月兔在车内时就立在车窗里看你！）
	Windshield2D = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Windshield2D"));
	InitFlatPart(Windshield2D, CubeFinder.Object, FVector(45.0f, 8.0f, 150.0f), FVector(1.85f, 0.08f, 0.52f));

	// 车尾博丽朱红阴阳玉备胎圆片
	YinYangSpare2D = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("YinYangSpare2D"));
	InitFlatPart(YinYangSpare2D, CylFinder.Object, FVector(-180.0f, 4.0f, 102.0f), FVector(0.62f, 0.10f, 0.62f));
	YinYangSpare2D->SetRelativeRotation(FRotator(0.0f, 0.0f, 90.0f));

	// 前后两只 2D 大黑轮
	FrontWheel2D = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FrontWheel2D"));
	InitFlatPart(FrontWheel2D, CylFinder.Object, FVector(102.0f, 10.0f, 38.0f), FVector(0.76f, 0.10f, 0.76f));
	FrontWheel2D->SetRelativeRotation(FRotator(0.0f, 0.0f, 90.0f));

	RearWheel2D = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RearWheel2D"));
	InitFlatPart(RearWheel2D, CylFinder.Object, FVector(-102.0f, 10.0f, 38.0f), FVector(0.76f, 0.10f, 0.76f));
	RearWheel2D->SetRelativeRotation(FRotator(0.0f, 0.0f, 90.0f));

	// 车头前方地面柔光照明块（按 H 呼唤时闪亮！）
	HeadlightBeam2D = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HeadlightBeam2D"));
	InitFlatPart(HeadlightBeam2D, CubeFinder.Object, FVector(310.0f, 0.0f, 14.0f), FVector(2.8f, 1.35f, 0.02f));

	// 车顶 3 款 2D 东方小挂件立牌（装上后一眼就能看见挂在车顶上！）
	TeruTeruCharm2D = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TeruTeruCharm2D"));
	InitFlatPart(TeruTeruCharm2D, CubeFinder.Object, FVector(110.0f, 10.0f, 206.0f), FVector(0.32f, 0.08f, 0.44f));

	MiniBroomCharm2D = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MiniBroomCharm2D"));
	InitFlatPart(MiniBroomCharm2D, CubeFinder.Object, FVector(-20.0f, 10.0f, 204.0f), FVector(1.05f, 0.08f, 0.22f));

	WindChimeCharm2D = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WindChimeCharm2D"));
	InitFlatPart(WindChimeCharm2D, CubeFinder.Object, FVector(-115.0f, 10.0f, 206.0f), FVector(0.30f, 0.08f, 0.42f));

	// 2D 地面恒温保护带圆片（初始隐藏，因为车最开始不提供温度带！）
	ThermalRing2D = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ThermalRing2D"));
	InitFlatPart(ThermalRing2D, CylFinder.Object, FVector(0.0f, 0.0f, 10.0f), FVector(1.0f, 1.0f, 0.01f));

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

void ALunarRover::BeginPlay()
{
	Super::BeginPlay();

	if (auto* M1 = BodySprite2D->CreateAndSetMaterialInstanceDynamic(0))     M1->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.24f, 0.72f, 0.94f, 1.0f)); // 概念图亮青蓝
	if (auto* M2 = RoofWindow2D->CreateAndSetMaterialInstanceDynamic(0))     M2->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.96f, 0.93f, 0.85f, 1.0f));
	if (auto* M3 = Windshield2D->CreateAndSetMaterialInstanceDynamic(0))     M3->SetVectorParameterValue(TEXT("Color"), FLinearColor(1.0f, 0.88f, 0.56f, 1.0f)); // 暖黄温馨车窗！
	if (auto* M4 = YinYangSpare2D->CreateAndSetMaterialInstanceDynamic(0))   M4->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.92f, 0.18f, 0.20f, 1.0f));
	if (auto* M4a = FrontWheel2D->CreateAndSetMaterialInstanceDynamic(0))    M4a->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.10f, 0.11f, 0.14f, 1.0f));
	if (auto* M4b = RearWheel2D->CreateAndSetMaterialInstanceDynamic(0))     M4b->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.10f, 0.11f, 0.14f, 1.0f));
	if (auto* M5 = HeadlightBeam2D->CreateAndSetMaterialInstanceDynamic(0))  M5->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.98f, 0.90f, 0.56f, 1.0f));
	if (auto* M6 = TeruTeruCharm2D->CreateAndSetMaterialInstanceDynamic(0))  M6->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.98f, 0.28f, 0.28f, 1.0f));
	if (auto* M7 = MiniBroomCharm2D->CreateAndSetMaterialInstanceDynamic(0)) M7->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.96f, 0.80f, 0.24f, 1.0f));
	if (auto* M8 = WindChimeCharm2D->CreateAndSetMaterialInstanceDynamic(0)) M8->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.38f, 0.88f, 1.0f, 1.0f));
	if (auto* M9 = ThermalRing2D->CreateAndSetMaterialInstanceDynamic(0))    M9->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.98f, 0.62f, 0.22f, 1.0f));

	RefreshCharmsAndThermalVisual();

	if (UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>())
	{
		Sub->RegisterRover(this);
	}
}

void ALunarRover::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>();
	if (!Sub) return;

	float TargetSpeed = 0.0f;
	switch (DriveMode)
	{
	case EVehicleDriveMode::Stopped:    TargetSpeed = 0.0f; break;
	case EVehicleDriveMode::SlowFollow: TargetSpeed = SlowFollowSpeed; break;
	case EVehicleDriveMode::Cruise:     TargetSpeed = CruiseSpeed; break;
	}

	if (bPlayerInside && FMath::Abs(ManualThrottleInput) > 0.05f)
	{
		TargetSpeed = ManualThrottleInput > 0.0f
			? FMath::Max(TargetSpeed, CruiseSpeed * 1.35f * ManualThrottleInput)
			: CruiseSpeed * 0.65f * ManualThrottleInput;
	}

	if (BatteryPercent <= 1.0f && FMath::Abs(TargetSpeed) > SlowFollowSpeed * 0.7f)
	{
		TargetSpeed = FMath::Sign(TargetSpeed) * SlowFollowSpeed * 0.7f;
	}

	CurrentSpeed = FMath::FInterpTo(CurrentSpeed, TargetSpeed, DeltaTime, 4.5f);

	// 严格沿红线 (Y = 0) 行驶；不再控制晨昏线位置，由晨昏线自主持续移动！
	FVector Loc = GetActorLocation();
	Loc.X += CurrentSpeed * DeltaTime;
	Loc.Y = 0.0f;
	Loc.Z = 0.0f;

	if (FMath::Abs(CurrentSpeed) > 10.0f)
	{
		BatteryPercent = FMath::Clamp(BatteryPercent - BatteryDrainPerSec * DeltaTime, 0.0f, MaxBatteryPercent);
	}
	if (Loc.X < 900.0f || Loc.X > Sub->LoopLength - 900.0f)
	{
		BatteryPercent = FMath::Clamp(BatteryPercent + 15.0f * DeltaTime, 0.0f, MaxBatteryPercent);
	}

	// 绕月跑完一整圈回到 X=0 家园穹顶
	if (Loc.X >= Sub->LoopLength)
	{
		Loc.X -= Sub->LoopLength;
		SetActorLocation(Loc);
		Sub->CompleteMoonCycle();
		RechargeBattery(100.0f);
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

	if (bPlayerInside && CurrentSpeed > 40.0f)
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
}

void ALunarRover::RefreshCharmsAndThermalVisual()
{
	TeruTeruCharm2D->SetVisibility(bHasTeruTeruCharm);
	MiniBroomCharm2D->SetVisibility(bHasMiniBroomCharm);
	WindChimeCharm2D->SetVisibility(bHasWindChimeCharm);

	// 未解锁车载温度带时隐藏温度环；解锁后清晰画出 2D 暖橙色温度圈！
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
	switch (DriveMode)
	{
	case EVehicleDriveMode::Stopped:    SetDriveMode(EVehicleDriveMode::SlowFollow); break;
	case EVehicleDriveMode::SlowFollow: SetDriveMode(EVehicleDriveMode::Cruise); break;
	case EVehicleDriveMode::Cruise:     SetDriveMode(EVehicleDriveMode::Stopped); break;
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
			if (Rabbit->GrowthStage != ERabbitGrowthStage::NotFound)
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
			if (Rabbit->GrowthStage != ERabbitGrowthStage::NotFound)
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
			if (Rabbit->GrowthStage != ERabbitGrowthStage::NotFound)
			{
				Rabbit->AffectionPoints += 5;
				Rabbit->TalkCareScore += 1.2f;
				Rabbit->SayBubble(Reply, 7.0f);
			}
		}
	}
	return Reply;
}

void ALunarRover::RechargeBattery(float Amount)
{
	BatteryPercent = FMath::Clamp(BatteryPercent + Amount, 0.0f, MaxBatteryPercent);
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
	// 小月兔坐在暖黄大侧窗里探出头看着外面的你！
	return GetActorLocation() + FVector(38.0f, 16.0f, 96.0f);
}
