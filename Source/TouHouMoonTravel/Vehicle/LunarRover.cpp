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

	// 打开标题界面或模态面板时，月球车暂停行驶与耗油
	if (Sub->bPauseTerminatorMotion)
	{
		CurrentSpeed = 0.0f;
		CurrentFuelBurnRate = 0.0f;
		return;
	}

	// 随线速度始终严格对齐晨昏线移动速度
	SyncSpeed = Sub->TerminatorMoveSpeed;

	// ---- 1. 根据档位与手动油门计算期望速度与对应油耗（油耗越高跑得越快！）----
	float TargetSpeed = 0.0f;
	float BaseFuelBurn = 0.0f;

	switch (DriveMode)
	{
	case EVehicleDriveMode::Stopped:
		TargetSpeed = 0.0f;
		BaseFuelBurn = 0.0f;
		break;
	case EVehicleDriveMode::SyncTerminator:
		TargetSpeed = SyncSpeed;
		BaseFuelBurn = 0.0f; // 随晨昏线同速 0 油耗
		break;
	case EVehicleDriveMode::Cruise:
		TargetSpeed = CruiseSpeed;
		BaseFuelBurn = 1.45f; // 中油耗中高速
		break;
	case EVehicleDriveMode::Boost:
		TargetSpeed = BoostSpeed;
		BaseFuelBurn = 3.40f; // 高油耗全速疾驰
		break;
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

	// ---- 2. 没有燃料时：强制限制只能保持与晨昏线一样的速度跑圈（0 油耗）！----
	if (FuelPercent <= 0.1f)
	{
		BaseFuelBurn = 0.0f;
		if (TargetSpeed > SyncSpeed)
		{
			TargetSpeed = SyncSpeed;
			if (!bNotifiedOutOfFuel)
			{
				bNotifiedOutOfFuel = true;
				if (AMoonTravelCharacter* Player = Cast<AMoonTravelCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)))
				{
					Player->ShowNotice(FText::FromString(TEXT("燃料已耗尽！目前只能以与晨昏线相同的速度跑圈——可随时点击屏幕【跳过这段时间】按钮或按 [X] 直接回到家园！")), 9.0f);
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

	// ---- 3. 若带着小月兔出门：增加燃料消耗速度 (×1.45) + 定时消耗车内补给资源！----
	const bool bCarryingRabbit = IsCarryingRabbitOutdoors();
	const float FuelMult = bCarryingRabbit ? RabbitCompanionFuelMultiplier : 1.0f;
	CurrentFuelBurnRate = BaseFuelBurn * FuelMult;

	if (CurrentFuelBurnRate > 0.0f)
	{
		FuelPercent = FMath::Clamp(FuelPercent - CurrentFuelBurnRate * DeltaTime, 0.0f, MaxFuelPercent);
	}

	// 带着小月兔在外面旅行时，每隔 CompanionSupplyIntervalSec 消耗少量补给（团子或合金维护）
	if (bCarryingRabbit && !Sub->IsLocationAtHome(GetActorLocation()))
	{
		CompanionSupplyTimer += DeltaTime;
		if (CompanionSupplyTimer >= CompanionSupplyIntervalSec)
		{
			CompanionSupplyTimer = 0.0f;
			if (AMoonTravelCharacter* Player = Cast<AMoonTravelCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)))
			{
				if (Player->Inventory.DangoCount > 0)
				{
					Player->Inventory.DangoCount--;
					Player->ShowNotice(FText::FromString(TEXT("【随行补给】小月兔在车厢里吃了 1 串月见团子，开心地晃了晃长耳朵~（心情 +4%）")), 5.0f);
					if (AMoonRabbitCompanion* Rabbit = Sub->GetCompanion())
					{
						Rabbit->AdjustMood(4.0f);
					}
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

	// 回到家园穹顶附近自动缓慢加满燃料
	FVector Loc = GetActorLocation();
	if (Sub->IsLocationAtHome(Loc) && CurrentSpeed < 30.0f)
	{
		FuelPercent = FMath::Clamp(FuelPercent + 22.0f * DeltaTime, 0.0f, MaxFuelPercent);
	}

	CurrentSpeed = FMath::FInterpTo(CurrentSpeed, TargetSpeed, DeltaTime, 4.5f);

	Loc.X += CurrentSpeed * DeltaTime;
	Loc.Y = 0.0f;
	Loc.Z = 0.0f;

	// 绕月跑完一整圈回到 X=0 家园穹顶
	if (Loc.X >= Sub->LoopLength)
	{
		Loc.X = 480.0f;
		SetActorLocation(Loc);
		SetDriveMode(EVehicleDriveMode::Stopped);
		Refuel(100.0f);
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
	// 若燃料耗尽，只能在【停车】和【随线同速 (0油耗)】间切换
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
	// 小月兔坐在暖黄大侧窗里探出头看着外面的你！
	return GetActorLocation() + FVector(38.0f, 16.0f, 96.0f);
}
