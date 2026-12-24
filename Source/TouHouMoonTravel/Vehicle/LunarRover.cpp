// Copyright TouHou MoonTravel. All Rights Reserved.

#include "Vehicle/LunarRover.h"
#include "Systems/TerminatorSubsystem.h"
#include "Systems/MoonAudioManager.h"
#include "Companion/MoonRabbitCompanion.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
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
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereFinder(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MatFinder(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	ChassisMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ChassisMesh"));
	ChassisMesh->SetupAttachment(RootScene);
	ChassisMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 65.0f));
	ChassisMesh->SetRelativeScale3D(FVector(3.4f, 1.85f, 0.75f));
	if (CubeFinder.Succeeded()) ChassisMesh->SetStaticMesh(CubeFinder.Object);
	if (MatFinder.Succeeded()) ChassisMesh->SetMaterial(0, MatFinder.Object);

	CabinMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CabinMesh"));
	CabinMesh->SetupAttachment(RootScene);
	CabinMesh->SetRelativeLocation(FVector(-15.0f, 0.0f, 138.0f));
	CabinMesh->SetRelativeScale3D(FVector(2.85f, 1.72f, 0.95f));
	if (CubeFinder.Succeeded()) CabinMesh->SetStaticMesh(CubeFinder.Object);
	if (MatFinder.Succeeded()) CabinMesh->SetMaterial(0, MatFinder.Object);

	YinYangSpareTireMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("YinYangSpareTireMesh"));
	YinYangSpareTireMesh->SetupAttachment(RootScene);
	YinYangSpareTireMesh->SetRelativeLocation(FVector(-172.0f, 0.0f, 110.0f));
	YinYangSpareTireMesh->SetRelativeRotation(FRotator(90.0f, 0.0f, 0.0f));
	YinYangSpareTireMesh->SetRelativeScale3D(FVector(0.65f, 0.65f, 0.16f));
	if (CylFinder.Succeeded()) YinYangSpareTireMesh->SetStaticMesh(CylFinder.Object);
	if (MatFinder.Succeeded()) YinYangSpareTireMesh->SetMaterial(0, MatFinder.Object);

	// 车顶/车窗 3 种可解锁东方挂件装饰
	TeruTeruCharmMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TeruTeruCharmMesh"));
	TeruTeruCharmMesh->SetupAttachment(RootScene);
	TeruTeruCharmMesh->SetRelativeLocation(FVector(120.0f, 65.0f, 200.0f));
	TeruTeruCharmMesh->SetRelativeScale3D(FVector(0.32f, 0.32f, 0.48f));
	TeruTeruCharmMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (SphereFinder.Succeeded()) TeruTeruCharmMesh->SetStaticMesh(SphereFinder.Object);
	if (MatFinder.Succeeded()) TeruTeruCharmMesh->SetMaterial(0, MatFinder.Object);

	MiniBroomCharmMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MiniBroomCharmMesh"));
	MiniBroomCharmMesh->SetupAttachment(RootScene);
	MiniBroomCharmMesh->SetRelativeLocation(FVector(-35.0f, -65.0f, 205.0f));
	MiniBroomCharmMesh->SetRelativeRotation(FRotator(0.0f, 20.0f, 90.0f));
	MiniBroomCharmMesh->SetRelativeScale3D(FVector(0.18f, 0.18f, 1.35f));
	MiniBroomCharmMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (CylFinder.Succeeded()) MiniBroomCharmMesh->SetStaticMesh(CylFinder.Object);
	if (MatFinder.Succeeded()) MiniBroomCharmMesh->SetMaterial(0, MatFinder.Object);

	WindChimeCharmMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WindChimeCharmMesh"));
	WindChimeCharmMesh->SetupAttachment(RootScene);
	WindChimeCharmMesh->SetRelativeLocation(FVector(120.0f, -65.0f, 200.0f));
	WindChimeCharmMesh->SetRelativeScale3D(FVector(0.28f, 0.28f, 0.42f));
	WindChimeCharmMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (CylFinder.Succeeded()) WindChimeCharmMesh->SetStaticMesh(CylFinder.Object);
	if (MatFinder.Succeeded()) WindChimeCharmMesh->SetMaterial(0, MatFinder.Object);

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

	ThermalRingMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ThermalRingMesh"));
	ThermalRingMesh->SetupAttachment(RootScene);
	ThermalRingMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 2.0f));
	ThermalRingMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (CylFinder.Succeeded()) ThermalRingMesh->SetStaticMesh(CylFinder.Object);
	if (MatFinder.Succeeded()) ThermalRingMesh->SetMaterial(0, MatFinder.Object);

	WarmCabinLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("WarmCabinLight"));
	WarmCabinLight->SetupAttachment(RootScene);
	WarmCabinLight->SetRelativeLocation(FVector(0.0f, 0.0f, 220.0f));
	WarmCabinLight->SetLightColor(FLinearColor(1.0f, 0.76f, 0.42f));
	WarmCabinLight->SetIntensity(14000.0f);
	WarmCabinLight->SetAttenuationRadius(1100.0f);

	HeadlightGlow = CreateDefaultSubobject<UPointLightComponent>(TEXT("HeadlightGlow"));
	HeadlightGlow->SetupAttachment(RootScene);
	HeadlightGlow->SetRelativeLocation(FVector(230.0f, 0.0f, 95.0f));
	HeadlightGlow->SetLightColor(FLinearColor(1.0f, 0.92f, 0.72f));
	HeadlightGlow->SetIntensity(12000.0f);
	HeadlightGlow->SetAttenuationRadius(1200.0f);

	// 8 盘完整东方改编磁带（前 5 盘初始自带，后 3 盘通过秘封俱乐部与旅途解锁）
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

	if (UMaterialInstanceDynamic* MID = ChassisMesh->CreateAndSetMaterialInstanceDynamic(0))
	{
		MID->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.24f, 0.44f, 0.62f, 1.0f));
	}
	if (UMaterialInstanceDynamic* MID = CabinMesh->CreateAndSetMaterialInstanceDynamic(0))
	{
		MID->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.96f, 0.93f, 0.85f, 1.0f));
	}
	if (UMaterialInstanceDynamic* MID = YinYangSpareTireMesh->CreateAndSetMaterialInstanceDynamic(0))
	{
		MID->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.88f, 0.16f, 0.18f, 1.0f));
	}
	if (UMaterialInstanceDynamic* MID = TeruTeruCharmMesh->CreateAndSetMaterialInstanceDynamic(0))
	{
		MID->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.98f, 0.28f, 0.28f, 1.0f));
	}
	if (UMaterialInstanceDynamic* MID = MiniBroomCharmMesh->CreateAndSetMaterialInstanceDynamic(0))
	{
		MID->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.95f, 0.78f, 0.25f, 1.0f));
	}
	if (UMaterialInstanceDynamic* MID = WindChimeCharmMesh->CreateAndSetMaterialInstanceDynamic(0))
	{
		MID->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.42f, 0.85f, 1.0f, 1.0f));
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
	if (!Sub)
	{
		return;
	}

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

	if (BatteryPercent <= 1.0f && FMath::Abs(TargetSpeed) > SlowFollowSpeed * 0.6f)
	{
		TargetSpeed = FMath::Sign(TargetSpeed) * SlowFollowSpeed * 0.6f;
	}

	CurrentSpeed = FMath::FInterpTo(CurrentSpeed, TargetSpeed, DeltaTime, 4.0f);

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
	const float WheelSpinDeg = (CurrentSpeed / 36.0f) * (180.0f / PI) * DeltaTime;
	for (UStaticMeshComponent* Wheel : WheelMeshes)
	{
		if (Wheel)
		{
			Wheel->AddLocalRotation(FRotator(WheelSpinDeg, 0.0f, 0.0f));
		}
	}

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

void ALunarRover::RefreshCharmsAndThermalVisual()
{
	TeruTeruCharmMesh->SetVisibility(bHasTeruTeruCharm);
	MiniBroomCharmMesh->SetVisibility(bHasMiniBroomCharm);
	WindChimeCharmMesh->SetVisibility(bHasWindChimeCharm);

	const float RingScale = ThermalFieldRadius / 50.0f;
	ThermalRingMesh->SetRelativeScale3D(FVector(RingScale, RingScale, 0.015f));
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

void ALunarRover::UpgradeThermalField(float BonusRadius)
{
	ThermalFieldRadius += BonusRadius;
	RefreshCharmsAndThermalVisual();
}

FVector ALunarRover::GetExitLocation() const
{
	return GetActorLocation() + FVector(0.0f, 220.0f, 90.0f);
}

FVector ALunarRover::GetPassengerSeatWorldLocation() const
{
	return GetActorLocation() + FVector(35.0f, -28.0f, 165.0f);
}
