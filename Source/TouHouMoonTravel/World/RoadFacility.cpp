// Copyright TouHou MoonTravel. All Rights Reserved.

#include "World/RoadFacility.h"
#include "Core/MoonPixelArtSubsystem.h"
#include "ProceduralMeshComponent.h"
#include "World/MoonScrapPickup.h"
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

ARoadFacility::ARoadFacility()
{
	PrimaryActorTick.bCanEverTick = false;

	RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	SetRootComponent(RootScene);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereFinder(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MatFinder(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	// 纯 2D 扁平占位设施几何体（关闭 3D 阴影）
	BaseMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BaseMesh"));
	BaseMesh->SetupAttachment(RootScene);
	BaseMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BaseMesh->SetCastShadow(false);
	if (CylFinder.Succeeded()) BaseMesh->SetStaticMesh(CylFinder.Object);
	if (MatFinder.Succeeded()) BaseMesh->SetMaterial(0, MatFinder.Object);

	TopAccentMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TopAccentMesh"));
	TopAccentMesh->SetupAttachment(RootScene);
	TopAccentMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	TopAccentMesh->SetCastShadow(false);
	if (CubeFinder.Succeeded()) TopAccentMesh->SetStaticMesh(CubeFinder.Object);
	if (MatFinder.Succeeded()) TopAccentMesh->SetMaterial(0, MatFinder.Object);

	SecondaryDecorMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SecondaryDecorMesh"));
	SecondaryDecorMesh->SetupAttachment(RootScene);
	SecondaryDecorMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SecondaryDecorMesh->SetCastShadow(false);
	if (CylFinder.Succeeded()) SecondaryDecorMesh->SetStaticMesh(CylFinder.Object);
	if (MatFinder.Succeeded()) SecondaryDecorMesh->SetMaterial(0, MatFinder.Object);

	AreaRingMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("AreaRingMesh"));
	AreaRingMesh->SetupAttachment(RootScene);
	AreaRingMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 10.0f));
	AreaRingMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	AreaRingMesh->SetCastShadow(false);
	if (CylFinder.Succeeded()) AreaRingMesh->SetStaticMesh(CylFinder.Object);
	if (MatFinder.Succeeded()) AreaRingMesh->SetMaterial(0, MatFinder.Object);

	FacilityLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("FacilityLight"));
	FacilityLight->SetupAttachment(RootScene);
	FacilityLight->SetRelativeLocation(FVector(0.0f, 110.0f, 185.0f));
	FacilityLight->bUseInverseSquaredFalloff = false;
	FacilityLight->LightFalloffExponent = 2.1f;
	FacilityLight->SetAttenuationRadius(780.0f);
	FacilityLight->SetIntensity(5.8f);
	FacilityLight->SetCastShadows(false);
	FacilityLight->SetVisibility(true);
}

void ARoadFacility::BeginPlay()
{
	Super::BeginPlay();
	RebuildVisualForType();

	if (UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>())
	{
		Sub->RegisterFacility(this);
	}
}

void ARoadFacility::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		if (UTerminatorSubsystem* Sub = World->GetSubsystem<UTerminatorSubsystem>())
		{
			Sub->UnregisterFacility(this);
		}
	}
	Super::EndPlay(EndPlayReason);
}

void ARoadFacility::InitializeFacility(EFacilityType InType, int32 InBuiltCycle, const FString& InCustomNote)
{
	FacilityType = InType;
	BuiltAtCycle = InBuiltCycle;
	CustomNote = InCustomNote;
	bHasPendingReward = (InType == EFacilityType::SolarCharger);
	bHasMoonDust = false;
	GrowthLevel = 1;
	RebuildVisualForType();
}

void ARoadFacility::OnNewCyclePassed(int32 NewCycleNumber)
{
	// 经过漫长月夜，表面温柔地落上一层薄月尘（零损坏焦虑，仅做情感扫尘互动）
	bHasMoonDust = true;

	switch (FacilityType)
	{
	case EFacilityType::SolarCharger:
	case EFacilityType::MagneticBin:
	case EFacilityType::DangoExchangeBox:
		bHasPendingReward = true;
		break;

	case EFacilityType::GlowFlowerBed:
		GrowthLevel = FMath::Min(5, GrowthLevel + 1);
		bHasPendingReward = true;
		RebuildVisualForType();
		break;

	case EFacilityType::MiniTorii:
		bHasPendingReward = true;
		// 在微型月面鸟居旁真正刷出一个新的“幻想乡漂流物”供玩家下圈拾取！
		if (UWorld* World = GetWorld())
		{
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			const FVector DropLoc = GetActorLocation() + FVector(FMath::FRandRange(-130.0f, 130.0f), FMath::FRandRange(-130.0f, 130.0f), 35.0f);
			if (AMoonScrapPickup* BonusDrift = World->SpawnActor<AMoonScrapPickup>(AMoonScrapPickup::StaticClass(), DropLoc, FRotator::ZeroRotator, Params))
			{
				BonusDrift->ConfigureScrap(
					EScrapCategory::GensokyoDrift,
					FText::FromString(TEXT("鸟居引来的幻想乡奇物")),
					FText::FromString(TEXT("哇！我们亲手建的小鸟居真的从隙间里引来了闪闪发光的漂流物，旁边还有两颗团子供品呢~")),
					1);
			}
		}
		break;

	default:
		break;
	}
}

FText ARoadFacility::InteractWithFacility(AMoonTravelCharacter* Player)
{
	if (!Player)
	{
		return FText::GetEmpty();
	}

	UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>();
	AMoonRabbitCompanion* Rabbit = Sub ? Sub->GetCompanion() : nullptr;

	// 顺手拂去薄月尘的情感微互动
	FString DustBonus;
	if (bHasMoonDust)
	{
		bHasMoonDust = false;
		if (Rabbit && Rabbit->GrowthStage != ERabbitGrowthStage::NotFound)
		{
			Rabbit->AffectionPoints += 3;
			DustBonus = TEXT("（小月兔拿着小扫帚轻轻拂去了月夜落下的薄尘，笑着说“还是这么好用呢！”）");
		}
	}

	if (UMoonAudioSubsystem* Audio = GetWorld()->GetSubsystem<UMoonAudioSubsystem>())
	{
		Audio->PlayPickupChime();
	}

	FString BaseResult;
	switch (FacilityType)
	{
	case EFacilityType::ThermalBeacon:
		BaseResult = TEXT("暖阳恒温灯塔正散发着安心的橙光，帮你驱散了月面严寒。");
		break;

	case EFacilityType::SolarCharger:
		if (Sub && Sub->GetRover())
		{
			Sub->GetRover()->Refuel(100.0f);
			bHasPendingReward = false;
			BaseResult = TEXT("月昼蓄能桩将漫长白昼蓄满的能源注入月球车！燃料已恢复 100%！");
		}
		break;

	case EFacilityType::MagneticBin:
		if (bHasPendingReward)
		{
			bHasPendingReward = false;
			Player->Inventory.BasicAlloy += 3;
			Player->Inventory.MoonCapitalRelic += 1;
			if (Rabbit) Rabbit->NotifyCoopAction(TEXT("开启磁力拾荒箱收菜"));
			BaseResult = TEXT("从磁力拾荒箱收获：月面合金废料 x3、月之都旧遗物 x1！");
		}
		else
		{
			BaseResult = TEXT("磁力箱正在安静吸附周围的零件，等下一圈路过就装满啦~");
		}
		break;

	case EFacilityType::LowGravityPad:
		if (Sub && Sub->GetRover())
		{
			// 嗖地一下利用月面低重力弹射飞回月球车旁边！
			const FVector RoverSafeSpot = Sub->GetRover()->GetExitLocation();
			Player->SetActorLocation(RoverSafeSpot + FVector(0.0f, 0.0f, 60.0f));
			if (UMoonAudioSubsystem* Audio = GetWorld()->GetSubsystem<UMoonAudioSubsystem>())
			{
				Audio->PlayBuildChord();
			}
			BaseResult = TEXT("嗖——！借着月球低重力弹射滑索，轻盈地一键飞回月球车旁啦！");
		}
		break;

	case EFacilityType::PhotoStand:
		PhotoCount++;
		Player->TakePolaroidPhoto(true);
		BaseResult = FString::Printf(TEXT("咔嚓！在这个固定机位拍下了第 %d 张成长延时合影！"), PhotoCount);
		break;

	case EFacilityType::StargazeBench:
		if (Rabbit && Rabbit->GrowthStage != ERabbitGrowthStage::NotFound)
		{
			const FText BenchLine = (Rabbit->GrowthStage == ERabbitGrowthStage::BabyRabbit)
				? FText::FromString(TEXT("坐在观星长椅上晃着够不到地的小脚丫：“地球真像一颗发光的蓝玻璃珠呀~”"))
				: FText::FromString(TEXT("再次并肩坐在观星长椅上，她笑着说：“脚终于稳稳踩到地面啦，原来我以前那么小一只呀！”"));
			Rabbit->SayBubble(BenchLine, 7.5f);
			Rabbit->AffectionPoints += 8;
			BaseResult = BenchLine.ToString();
		}
		else
		{
			BaseResult = TEXT("在观星长椅上坐了一会儿，静静眺望悬在漆黑天幕中的蓝色地球。");
		}
		break;

	case EFacilityType::GraffitiSignpost:
		{
			const FString NoteToShow = CustomNote.IsEmpty()
				? FString::Printf(TEXT("第 %d 圈留下的歪扭小兔蜡笔画：“我们一起走过这里！”"), BuiltAtCycle)
				: CustomNote;
			if (Rabbit && Rabbit->GrowthStage != ERabbitGrowthStage::NotFound)
			{
				Rabbit->SayBubble(FText::FromString(FString::Printf(TEXT("看路牌上写着【%s】！那时候画得歪歪扭扭的好害羞呀~"), *NoteToShow)), 7.5f);
			}
			BaseResult = FString::Printf(TEXT("涂鸦里程碑（第 %d 圈立）：%s"), BuiltAtCycle, *NoteToShow);
		}
		break;

	case EFacilityType::GlowFlowerBed:
		if (bHasPendingReward)
		{
			bHasPendingReward = false;
			Player->Inventory.MoonHerbCount += GrowthLevel;
			BaseResult = FString::Printf(TEXT("第 %d 阶段盛放的发光月见草花坛！采下月见草花瓣 x%d，月面花路越来越亮啦！"), GrowthLevel, GrowthLevel);
		}
		else
		{
			BaseResult = FString::Printf(TEXT("微型恒温花坛（盛放 Lv.%d/5）正散发柔光，下一圈路过花会开得更盛哦~"), GrowthLevel);
		}
		break;

	case EFacilityType::MiniTorii:
		if (bHasPendingReward)
		{
			bHasPendingReward = false;
			Player->Inventory.GensokyoDrift += 1;
			Player->Inventory.DangoCount += 2;
			BaseResult = TEXT("微型月面鸟居下发现了两颗不知谁悄悄放的供品团子和 1 份幻想乡漂流物！");
		}
		else
		{
			BaseResult = TEXT("红白小鸟居安静伫立在月尘中，下一圈回来会在周围引来新的幻想乡漂流物哦。");
		}
		break;

	case EFacilityType::RadioRelay:
		if (Sub)
		{
			if (!Sub->TryAdvanceReisenStory(true))
			{
				Sub->BroadcastRadioMessage(
					FText::FromString(TEXT("【月兔中继电波 · 铃仙】")),
					FText::FromString(TEXT("信号满格！永远亭今天月色特别好，替我摸摸你家小月兔的耳朵哦~"))
				);
			}
		}
		BaseResult = TEXT("校准了月兔波动中继天线，接通来自地球永远亭的清晰跨星球电波！");
		break;

	case EFacilityType::DangoExchangeBox:
		if (bHasPendingReward)
		{
			bHasPendingReward = false;
			Player->Inventory.DangoCount += 3;
			Player->Inventory.GensokyoDrift += 1;
			if (Sub)
			{
				Sub->BroadcastRadioMessage(
					FText::FromString(TEXT("【兔耳信箱手写便签 · 铃瑚 & 清兰】")),
					FText::FromString(TEXT("废品收下啦！给你家小可爱留了 3 串刚烤好的桂花月见团子和 1 份幻想乡小饰品~"))
				);
			}
			BaseResult = TEXT("打开兔耳信箱：收到铃瑚与清兰留下的月见团子 x3、漂流小礼物 x1！");
		}
		else if (Player->Inventory.BasicAlloy >= 1)
		{
			Player->Inventory.BasicAlloy -= 1;
			BaseResult = TEXT("往交换箱放入了 1 份合金废料，下一圈经过时就能收到玉兔前辈的回礼与便签啦！");
		}
		else
		{
			BaseResult = TEXT("无人团子交换箱空空的，放 1 份合金废料进去，下圈铃瑚和清兰会来交换哦~");
		}
		break;
	}

	return FText::FromString(BaseResult + DustBonus);
}

FText ARoadFacility::GetInteractPrompt() const
{
	const FFacilityRecipe Recipe = MoonTravelText::GetFacilityRecipe(FacilityType);
	if (FacilityType == EFacilityType::LowGravityPad)
	{
		return FText::FromString(TEXT("[E] 启动低重力滑索垫 · 嗖地飞回月球车旁！"));
	}
	if (bHasPendingReward)
	{
		return FText::FromString(FString::Printf(TEXT("[E] 收获 · %s（有跨圈新成果！）"), *Recipe.DisplayName.ToString()));
	}
	if (bHasMoonDust)
	{
		return FText::FromString(FString::Printf(TEXT("[E] 拂去月尘并交互 · %s"), *Recipe.DisplayName.ToString()));
	}
	return FText::FromString(FString::Printf(TEXT("[E] 交互 · %s"), *Recipe.DisplayName.ToString()));
}

FSavedFacilityData ARoadFacility::ExportSaveData() const
{
	FSavedFacilityData D;
	D.FacilityType = FacilityType;
	D.WorldLocation = GetActorLocation();
	D.BuiltAtCycle = BuiltAtCycle;
	D.bHasPendingReward = bHasPendingReward;
	D.bHasMoonDust = bHasMoonDust;
	D.GrowthLevel = GrowthLevel;
	D.PhotoCount = PhotoCount;
	D.CustomNote = CustomNote;
	return D;
}

void ARoadFacility::ApplySaveData(const FSavedFacilityData& Data)
{
	FacilityType = Data.FacilityType;
	BuiltAtCycle = Data.BuiltAtCycle;
	bHasPendingReward = Data.bHasPendingReward;
	bHasMoonDust = Data.bHasMoonDust;
	GrowthLevel = FMath::Max(1, Data.GrowthLevel);
	PhotoCount = Data.PhotoCount;
	CustomNote = Data.CustomNote;
	SetActorLocation(Data.WorldLocation);
	RebuildVisualForType();
}

void ARoadFacility::RebuildVisualForType()
{
	const FFacilityRecipe Recipe = MoonTravelText::GetFacilityRecipe(FacilityType);

	AreaRingMesh->SetVisibility(false);
	SecondaryDecorMesh->SetVisibility(false);

	// 11 种路侧设施的 48° 俯斜 2D 纸片立牌造型（竖立面向镜头，剪影辨识度极高！）
	switch (FacilityType)
	{
	case EFacilityType::ThermalBeacon:
		EffectRadius = 760.0f;
		BaseMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 95.0f));
		BaseMesh->SetRelativeScale3D(FVector(0.45f, 0.10f, 1.9f));
		TopAccentMesh->SetRelativeLocation(FVector(0.0f, 4.0f, 210.0f));
		TopAccentMesh->SetRelativeScale3D(FVector(0.95f, 0.10f, 0.65f));
		AreaRingMesh->SetVisibility(true);
		AreaRingMesh->SetRelativeScale3D(FVector(EffectRadius / 50.0f, EffectRadius / 50.0f, 0.01f));
		break;

	case EFacilityType::LowGravityPad:
		BaseMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 14.0f));
		BaseMesh->SetRelativeScale3D(FVector(2.1f, 2.1f, 0.05f));
		TopAccentMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 48.0f));
		TopAccentMesh->SetRelativeScale3D(FVector(1.3f, 0.10f, 0.65f));
		break;

	case EFacilityType::MiniTorii:
		// 经典博丽朱红 2D 立牌鸟居（高大醒目！）
		BaseMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 110.0f));
		BaseMesh->SetRelativeScale3D(FVector(1.55f, 0.10f, 2.2f));
		TopAccentMesh->SetRelativeLocation(FVector(0.0f, 5.0f, 230.0f));
		TopAccentMesh->SetRelativeScale3D(FVector(2.65f, 0.12f, 0.36f));
		SecondaryDecorMesh->SetVisibility(true);
		SecondaryDecorMesh->SetRelativeLocation(FVector(0.0f, 6.0f, 175.0f));
		SecondaryDecorMesh->SetRelativeScale3D(FVector(2.1f, 0.12f, 0.24f));
		break;

	case EFacilityType::StargazeBench:
		BaseMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 42.0f));
		BaseMesh->SetRelativeScale3D(FVector(2.1f, 0.14f, 0.45f));
		TopAccentMesh->SetRelativeLocation(FVector(0.0f, -10.0f, 88.0f));
		TopAccentMesh->SetRelativeScale3D(FVector(2.1f, 0.10f, 0.58f));
		break;

	case EFacilityType::GraffitiSignpost:
		BaseMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 68.0f));
		BaseMesh->SetRelativeScale3D(FVector(0.24f, 0.10f, 1.35f));
		TopAccentMesh->SetRelativeLocation(FVector(0.0f, 4.0f, 148.0f));
		TopAccentMesh->SetRelativeScale3D(FVector(1.65f, 0.10f, 0.95f));
		break;

	case EFacilityType::GlowFlowerBed:
		{
			const float BloomScale = 0.72f + GrowthLevel * 0.28f;
			BaseMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 22.0f));
			BaseMesh->SetRelativeScale3D(FVector(1.85f, 1.45f, 0.06f));
			TopAccentMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 58.0f * BloomScale));
			TopAccentMesh->SetRelativeScale3D(FVector(0.32f * BloomScale, 0.10f, 0.95f * BloomScale));
			SecondaryDecorMesh->SetVisibility(true);
			SecondaryDecorMesh->SetRelativeLocation(FVector(0.0f, 5.0f, 118.0f * BloomScale));
			SecondaryDecorMesh->SetRelativeScale3D(FVector(0.85f * BloomScale, 0.10f, 0.75f * BloomScale));
			AreaRingMesh->SetVisibility(true);
			AreaRingMesh->SetRelativeScale3D(FVector(6.8f, 6.8f, 0.01f));
		}
		break;

	case EFacilityType::RadioRelay:
		BaseMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 140.0f));
		BaseMesh->SetRelativeScale3D(FVector(0.26f, 0.10f, 2.8f));
		TopAccentMesh->SetRelativeLocation(FVector(0.0f, 4.0f, 290.0f));
		TopAccentMesh->SetRelativeScale3D(FVector(1.9f, 0.10f, 0.55f));
		break;

	default:
		BaseMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 68.0f));
		BaseMesh->SetRelativeScale3D(FVector(1.25f, 0.12f, 1.35f));
		TopAccentMesh->SetRelativeLocation(FVector(0.0f, 5.0f, 152.0f));
		TopAccentMesh->SetRelativeScale3D(FVector(1.35f, 0.12f, 0.42f));
		break;
	}

	if (UMaterialInstanceDynamic* BaseMID = BaseMesh->CreateAndSetMaterialInstanceDynamic(0))
	{
		BaseMID->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.32f, 0.35f, 0.42f, 1.0f));
	}
	if (UMaterialInstanceDynamic* TopMID = TopAccentMesh->CreateAndSetMaterialInstanceDynamic(0))
	{
		TopMID->SetVectorParameterValue(TEXT("Color"), Recipe.AccentColor);
	}
	if (UMaterialInstanceDynamic* DecMID = SecondaryDecorMesh->CreateAndSetMaterialInstanceDynamic(0))
	{
		DecMID->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.96f, 0.98f, 0.58f, 1.0f));
	}
	if (UMaterialInstanceDynamic* RingMID = AreaRingMesh->CreateAndSetMaterialInstanceDynamic(0))
	{
		RingMID->SetVectorParameterValue(TEXT("Color"), Recipe.AccentColor);
	}
	if (FacilityLight)
	{
		FacilityLight->SetLightColor(Recipe.AccentColor);
		const bool bIsGlowingFacility =
			(FacilityType == EFacilityType::ThermalBeacon) ||
			(FacilityType == EFacilityType::MiniTorii) ||
			(FacilityType == EFacilityType::GlowFlowerBed) ||
			(FacilityType == EFacilityType::RadioRelay) ||
			(FacilityType == EFacilityType::SolarCharger) ||
			(FacilityType == EFacilityType::LowGravityPad);
		FacilityLight->SetVisibility(bIsGlowingFacility);
		if (FacilityType == EFacilityType::ThermalBeacon)
		{
			FacilityLight->SetAttenuationRadius(1080.0f);
			FacilityLight->SetIntensity(8.6f);
		}
		else if (FacilityType == EFacilityType::GlowFlowerBed)
		{
			FacilityLight->SetAttenuationRadius(520.0f + GrowthLevel * 95.0f);
			FacilityLight->SetIntensity(4.5f + GrowthLevel * 0.9f);
		}
		else
		{
			FacilityLight->SetAttenuationRadius(680.0f);
			FacilityLight->SetIntensity(5.6f);
		}
	}

	// 为全部 11 种路侧永久设施匹配专属像素精灵立牌！
	if (UWorld* World = GetWorld())
	{
		if (UMoonPixelArtSubsystem* PixelSub = World->GetSubsystem<UMoonPixelArtSubsystem>())
		{
			FString PngFile = TEXT("facility_beacon.png");
			float TargetH = 220.0f;
			switch (FacilityType)
			{
			case EFacilityType::ThermalBeacon:    PngFile = TEXT("facility_beacon.png");   TargetH = 265.0f; break;
			case EFacilityType::SolarCharger:     PngFile = TEXT("facility_solar.png");    TargetH = 235.0f; break;
			case EFacilityType::MagneticBin:      PngFile = TEXT("facility_bin.png");      TargetH = 180.0f; break;
			case EFacilityType::LowGravityPad:    PngFile = TEXT("facility_jump.png");     TargetH = 120.0f; break;
			case EFacilityType::PhotoStand:       PngFile = TEXT("facility_photo.png");    TargetH = 205.0f; break;
			case EFacilityType::StargazeBench:    PngFile = TEXT("facility_bench.png");    TargetH = 145.0f; break;
			case EFacilityType::GraffitiSignpost: PngFile = TEXT("facility_sign.png");     TargetH = 205.0f; break;
			case EFacilityType::GlowFlowerBed:    PngFile = TEXT("facility_flower.png");   TargetH = 135.0f + GrowthLevel * 22.0f; break;
			case EFacilityType::MiniTorii:        PngFile = TEXT("torii_gate.png");        TargetH = 315.0f; break;
			case EFacilityType::RadioRelay:       PngFile = TEXT("facility_relay.png");    TargetH = 290.0f; break;
			case EFacilityType::DangoExchangeBox: PngFile = TEXT("facility_dangobox.png"); TargetH = 205.0f; break;
			}

			if (!FacilityPixelSprite)
			{
				FacilityPixelSprite = PixelSub->CreatePixelSpriteQuad(
					this, RootScene, TEXT("FacilityPixelSprite"),
					PngFile, 0.0f, TargetH, true, false, FVector(0.0f, 0.0f, 10.0f));
			}
			else
			{
				PixelSub->UpdatePixelSpriteQuad(FacilityPixelSprite, PngFile, 0.0f, TargetH, true, false);
			}

			if (FacilityPixelSprite)
			{
				BaseMesh->SetVisibility(false);
				TopAccentMesh->SetVisibility(false);
				SecondaryDecorMesh->SetVisibility(false);
			}
		}
	}
}
