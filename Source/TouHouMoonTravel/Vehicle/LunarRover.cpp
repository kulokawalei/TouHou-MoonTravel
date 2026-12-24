// Copyright TouHou MoonTravel. All Rights Reserved.

#include "Vehicle/LunarRover.h"
#include "Systems/TerminatorSubsystem.h"
#include "Companion/MoonRabbitCompanion.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/World.h"
#include "TouHouMoonTravel.h"

ALunarRover::ALunarRover()
{
	PrimaryActorTick.bCanEverTick = true;

	RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	SetRootComponent(RootScene);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MatFinder(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	// 底盘：复古月面轻型房车
	ChassisMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ChassisMesh"));
	ChassisMesh->SetupAttachment(RootScene);
	ChassisMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 65.0f));
	ChassisMesh->SetRelativeScale3D(FVector(3.4f, 1.85f, 0.75f));
	if (CubeFinder.Succeeded()) ChassisMesh->SetStaticMesh(CubeFinder.Object);
	if (MatFinder.Succeeded()) ChassisMesh->SetMaterial(0, MatFinder.Object);

	// 车厢（温暖奶油白露营车顶）
	CabinMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CabinMesh"));
	CabinMesh->SetupAttachment(RootScene);
	CabinMesh->SetRelativeLocation(FVector(-15.0f, 0.0f, 138.0f));
	CabinMesh->SetRelativeScale3D(FVector(2.85f, 1.72f, 0.95f));
	if (CubeFinder.Succeeded()) CabinMesh->SetStaticMesh(CubeFinder.Object);
	if (MatFinder.Succeeded()) CabinMesh->SetMaterial(0, MatFinder.Object);

	// 车尾“阴阳玉”造型备胎罩
	YinYangSpareTireMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("YinYangSpareTireMesh"));
	YinYangSpareTireMesh->SetupAttachment(RootScene);
	YinYangSpareTireMesh->SetRelativeLocation(FVector(-172.0f, 0.0f, 110.0f));
	YinYangSpareTireMesh->SetRelativeRotation(FRotator(90.0f, 0.0f, 0.0f));
	YinYangSpareTireMesh->SetRelativeScale3D(FVector(0.65f, 0.65f, 0.16f));
	if (CylFinder.Succeeded()) YinYangSpareTireMesh->SetStaticMesh(CylFinder.Object);
	if (MatFinder.Succeeded()) YinYangSpareTireMesh->SetMaterial(0, MatFinder.Object);

	// 四只月面大轮胎
	const FVector WheelOffsets[4] = {
		FVector(105.0f,  95.0f, 36.0f),
		FVector(105.0f, -95.0f, 36.0f),
		FVector(-105.0f,  95.0f, 36.0f),
		FVector(-105.0f, -95.0f, 36.0f)
	};
	for (int32 i = 0; i < 4; ++i)
	{
		UStaticMeshComponent* Wheel = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Wheel_%d"), i));
		Wheel->SetupAttachment(RootScene);
		Wheel->SetRelativeLocation(WheelOffsets[i]);
		Wheel->SetRelativeRotation(FRotator(0.0f, 0.0f, 90.0f));
		Wheel->SetRelativeScale3D(FVector(0.72f, 0.72f, 0.28f));
		if (CylFinder.Succeeded()) Wheel->SetStaticMesh(CylFinder.Object);
		if (MatFinder.Succeeded()) Wheel->SetMaterial(0, MatFinder.Object);
		WheelMeshes.Add(Wheel);
	}

	// 地面恒温保护区可视化薄圆环
	ThermalRingMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ThermalRingMesh"));
	ThermalRingMesh->SetupAttachment(RootScene);
	ThermalRingMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 2.0f));
	ThermalRingMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (CylFinder.Succeeded()) ThermalRingMesh->SetStaticMesh(CylFinder.Object);
	if (MatFinder.Succeeded()) ThermalRingMesh->SetMaterial(0, MatFinder.Object);

	// 车内温暖灯光（远望如移动的小家）
	WarmCabinLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("WarmCabinLight"));
	WarmCabinLight->SetupAttachment(RootScene);
	WarmCabinLight->SetRelativeLocation(FVector(0.0f, 0.0f, 220.0f));
	WarmCabinLight->SetLightColor(FLinearColor(1.0f, 0.76f, 0.42f));
	WarmCabinLight->SetIntensity(14000.0f);
	WarmCabinLight->SetAttenuationRadius(1100.0f);

	// 车头灯
	HeadlightGlow = CreateDefaultSubobject<UPointLightComponent>(TEXT("HeadlightGlow"));
	HeadlightGlow->SetupAttachment(RootScene);
	HeadlightGlow->SetRelativeLocation(FVector(230.0f, 0.0f, 95.0f));
	HeadlightGlow->SetLightColor(FLinearColor(1.0f, 0.92f, 0.72f));
	HeadlightGlow->SetIntensity(12000.0f);
	HeadlightGlow->SetAttenuationRadius(1200.0f);

	// 预设东方风格公路改编磁带歌单
	TapePlaylist = {
		FText::FromString(TEXT("竹取飞翔 ~ Lunar Terminus (Lo-fi 公路版)")),
		FText::FromString(TEXT("狂气之瞳 ~ Invisible Full Moon (深夜爵士)")),
		FText::FromString(TEXT("故乡之星倒映之海 (木吉他与月风)")),
		FText::FromString(TEXT("天空的格林尼治 ~ 秘封观测站磁带")),
		FText::FromString(TEXT("千年幻想乡 ~ 归途的八音盒"))
	};
}

void ALunarRover::BeginPlay()
{
	Super::BeginPlay();

	// 赋予白模温暖复古配色
	if (UMaterialInstanceDynamic* MID = ChassisMesh->CreateAndSetMaterialInstanceDynamic(0))
	{
		MID->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.24f, 0.44f, 0.62f, 1.0f)); // 静海复古蓝
	}
	if (UMaterialInstanceDynamic* MID = CabinMesh->CreateAndSetMaterialInstanceDynamic(0))
	{
		MID->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.96f, 0.93f, 0.85f, 1.0f)); // 奶油暖白
	}
	if (UMaterialInstanceDynamic* MID = YinYangSpareTireMesh->CreateAndSetMaterialInstanceDynamic(0))
	{
		MID->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.88f, 0.16f, 0.18f, 1.0f)); // 博丽朱红备胎
	}
	for (UStaticMeshComponent* Wheel : WheelMeshes)
	{
		if (Wheel)
		{
			if (UMaterialInstanceDynamic* MID = Wheel->CreateAndSetMaterialInstanceDynamic(0))
			{
				MID->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.14f, 0.15f, 0.18f, 1.0f));
			}
		}
	}
	if (UMaterialInstanceDynamic* MID = ThermalRingMesh->CreateAndSetMaterialInstanceDynamic(0))
	{
		MID->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.95f, 0.65f, 0.25f, 1.0f));
	}

	const float RingScale = ThermalFieldRadius / 50.0f;
	ThermalRingMesh->SetRelativeScale3D(FVector(RingScale, RingScale, 0.015f));

	if (UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>())
	{
		Sub->RegisterRover(this);
	}
}

void ALunarRover::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>();
	if (!Sub)
	{
		return;
	}

	// 计算目标巡航速度
	float TargetSpeed = 0.0f;
	switch (DriveMode)
	{
	case EVehicleDriveMode::Stopped:    TargetSpeed = 0.0f; break;
	case EVehicleDriveMode::SlowFollow: TargetSpeed = SlowFollowSpeed; break;
	case EVehicleDriveMode::Cruise:     TargetSpeed = CruiseSpeed; break;
	}

	// 玩家在车内时可以用 A/D 手动加速或微调倒退
	if (bPlayerInside && FMath::Abs(ManualThrottleInput) > 0.05f)
	{
		TargetSpeed = ManualThrottleInput > 0.0f
			? FMath::Max(TargetSpeed, CruiseSpeed * 1.35f * ManualThrottleInput)
			: CruiseSpeed * 0.65f * ManualThrottleInput;
	}

	// 电量极低时转为应急龟速（不彻底卡死玩家，保持治愈基调）
	if (BatteryPercent <= 1.0f && FMath::Abs(TargetSpeed) > SlowFollowSpeed * 0.6f)
	{
		TargetSpeed = FMath::Sign(TargetSpeed) * SlowFollowSpeed * 0.6f;
	}

	CurrentSpeed = FMath::FInterpTo(CurrentSpeed, TargetSpeed, DeltaTime, 4.0f);

	// 严格沿概念图红线 (Y = 0) 推进
	FVector Loc = GetActorLocation();
	Loc.X += CurrentSpeed * DeltaTime;
	Loc.Y = 0.0f;
	Loc.Z = 0.0f;

	// 电量缓慢消耗；在起点家园附近自动缓慢回充
	if (FMath::Abs(CurrentSpeed) > 10.0f)
	{
		BatteryPercent = FMath::Clamp(BatteryPercent - BatteryDrainPerSec * DeltaTime, 0.0f, MaxBatteryPercent);
	}
	if (Loc.X < 900.0f || Loc.X > Sub->LoopLength - 900.0f)
	{
		BatteryPercent = FMath::Clamp(BatteryPercent + 15.0f * DeltaTime, 0.0f, MaxBatteryPercent);
	}

	// 环月闭环：驶过终点 LoopLength 时回到 X = 0 家园穹顶，触发新的一圈！
	if (Loc.X >= Sub->LoopLength)
	{
		Loc.X -= Sub->LoopLength;
		SetActorLocation(Loc);
		Sub->UpdateTerminatorCenter(Loc.X);
		Sub->CompleteMoonCycle();
		RechargeBattery(100.0f);
	}
	else if (Loc.X < 0.0f)
	{
		Loc.X = 0.0f;
		SetActorLocation(Loc);
		Sub->UpdateTerminatorCenter(Loc.X);
	}
	else
	{
		SetActorLocation(Loc);
		Sub->UpdateTerminatorCenter(Loc.X);
	}

	// 玩家在车内安静巡航时，累计小月兔的“沉静守候”情感陪伴分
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
	// 车轮滚动动画
	const float WheelSpinDeg = (CurrentSpeed / 36.0f) * (180.0f / PI) * DeltaTime;
	for (UStaticMeshComponent* Wheel : WheelMeshes)
	{
		if (Wheel)
		{
			Wheel->AddLocalRotation(FRotator(WheelSpinDeg, 0.0f, 0.0f));
		}
	}

	// 喇叭车灯闪烁反馈
	if (HornFlashTimer > 0.0f)
	{
		HornFlashTimer -= DeltaTime;
		const float Pulse = 0.5f + 0.5f * FMath::Sin(HornFlashTimer * 22.0f);
		HeadlightGlow->SetIntensity(12000.0f + Pulse * 38000.0f);
		WarmCabinLight->SetIntensity(14000.0f + Pulse * 20000.0f);
	}
	else
	{
		HeadlightGlow->SetIntensity(12000.0f);
		WarmCabinLight->SetIntensity(14000.0f);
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
	if (TapePlaylist.Num() == 0)
	{
		return FText::FromString(TEXT("静谧月风白噪音"));
	}
	CurrentTapeIndex = (CurrentTapeIndex + 1) % TapePlaylist.Num();
	const FText Title = TapePlaylist[CurrentTapeIndex];

	if (UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>())
	{
		if (AMoonRabbitCompanion* Rabbit = Sub->GetCompanion())
		{
			if (Rabbit->GrowthStage != ERabbitGrowthStage::NotFound)
			{
				Rabbit->SayBubble(FText::FromString(FString::Printf(TEXT("哇，是《%s》！听起来像风吹过地球的声音呢~"), *Title.ToString())), 5.5f);
			}
		}
	}
	return Title;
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

void ALunarRover::RechargeBattery(float Amount)
{
	BatteryPercent = FMath::Clamp(BatteryPercent + Amount, 0.0f, MaxBatteryPercent);
}

void ALunarRover::UpgradeThermalField(float BonusRadius)
{
	ThermalFieldRadius += BonusRadius;
	const float RingScale = ThermalFieldRadius / 50.0f;
	ThermalRingMesh->SetRelativeScale3D(FVector(RingScale, RingScale, 0.015f));
}

FVector ALunarRover::GetExitLocation() const
{
	return GetActorLocation() + FVector(0.0f, 220.0f, 90.0f);
}

FVector ALunarRover::GetPassengerSeatWorldLocation() const
{
	return GetActorLocation() + FVector(35.0f, -28.0f, 165.0f);
}
