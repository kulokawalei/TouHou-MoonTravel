// Copyright TouHou MoonTravel. All Rights Reserved.

#include "Companion/MoonRabbitCompanion.h"
#include "Core/MoonPixelArtSubsystem.h"
#include "ProceduralMeshComponent.h"
#include "Systems/TerminatorSubsystem.h"
#include "Systems/MoonAudioManager.h"
#include "Vehicle/LunarRover.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"

AMoonRabbitCompanion::AMoonRabbitCompanion()
{
	PrimaryActorTick.bCanEverTick = true;

	RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	SetRootComponent(RootScene);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MatFinder(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	auto InitFlatRabbitPart = [&](UStaticMeshComponent* Comp, UStaticMesh* Mesh, USceneComponent* Parent)
	{
		Comp->SetupAttachment(Parent);
		Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Comp->SetCastShadow(false);
		if (Mesh) Comp->SetStaticMesh(Mesh);
		if (MatFinder.Succeeded()) Comp->SetMaterial(0, MatFinder.Object);
	};

	// 48° 2D 纸片立牌小月兔造型（正面面向镜头，站立高度随三阶段成长真实肉眼拔高！）
	BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyMesh"));
	InitFlatRabbitPart(BodyMesh, CubeFinder.Object, RootScene);

	HeadMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HeadMesh"));
	InitFlatRabbitPart(HeadMesh, CubeFinder.Object, RootScene);

	LeftEarMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LeftEarMesh"));
	InitFlatRabbitPart(LeftEarMesh, CubeFinder.Object, HeadMesh);

	RightEarMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RightEarMesh"));
	InitFlatRabbitPart(RightEarMesh, CubeFinder.Object, HeadMesh);

	AccessoryMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("AccessoryMesh"));
	InitFlatRabbitPart(AccessoryMesh, CubeFinder.Object, HeadMesh);

	BlanketMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BlanketMesh"));
	InitFlatRabbitPart(BlanketMesh, CubeFinder.Object, RootScene);

	SoftAuraLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("SoftAuraLight"));
	SoftAuraLight->SetupAttachment(RootScene);
	SoftAuraLight->SetRelativeLocation(FVector(0.0f, 95.0f, 95.0f));
	SoftAuraLight->bUseInverseSquaredFalloff = false;
	SoftAuraLight->LightFalloffExponent = 2.2f;
	SoftAuraLight->SetAttenuationRadius(340.0f);
	SoftAuraLight->SetLightColor(FLinearColor(1.0f, 0.86f, 0.72f));
	SoftAuraLight->SetIntensity(2.4f);
	SoftAuraLight->SetCastShadows(false);
	SoftAuraLight->SetVisibility(true);

	UnlockedAccessories.Add(ERabbitAccessory::None);
	UnlockedAccessories.Add(ERabbitAccessory::ReimuRibbon);
}

void AMoonRabbitCompanion::BeginPlay()
{
	Super::BeginPlay();

	BodyMatInst = BodyMesh->CreateAndSetMaterialInstanceDynamic(0);
	AccessoryMatInst = AccessoryMesh->CreateAndSetMaterialInstanceDynamic(0);
	if (auto* HeadMID = HeadMesh->CreateAndSetMaterialInstanceDynamic(0))     HeadMID->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.99f, 0.96f, 0.94f, 1.0f));
	if (auto* EarMID1 = LeftEarMesh->CreateAndSetMaterialInstanceDynamic(0))  EarMID1->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.98f, 0.86f, 0.90f, 1.0f));
	if (auto* EarMID2 = RightEarMesh->CreateAndSetMaterialInstanceDynamic(0)) EarMID2->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.98f, 0.86f, 0.90f, 1.0f));
	if (auto* BlkMID = BlanketMesh->CreateAndSetMaterialInstanceDynamic(0))   BlkMID->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.96f, 0.72f, 0.56f, 1.0f));

	BlanketMesh->SetVisibility(false);

	// 接入统一像素风小月兔三阶段精灵（幼兔期 / 成长期 / 少女期实时换装换身高！）
	if (UMoonPixelArtSubsystem* PixelSub = GetWorld()->GetSubsystem<UMoonPixelArtSubsystem>())
	{
		RabbitPixelSprite = PixelSub->CreatePixelSpriteQuad(
			this, RootScene, TEXT("RabbitPixelSprite"),
			TEXT("rabbit_baby.png"), 0.0f, 112.0f, true, false, FVector(0.0f, 4.0f, 10.0f));
		if (RabbitPixelSprite)
		{
			BodyMesh->SetVisibility(false);
			HeadMesh->SetVisibility(false);
			LeftEarMesh->SetVisibility(false);
			RightEarMesh->SetVisibility(false);
			AccessoryMesh->SetVisibility(false);
			BlanketMesh->SetVisibility(false);
		}
	}

	RefreshAppearanceForStage();
	RefreshAccessoryVisual();

	if (UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>())
	{
		Sub->RegisterCompanion(this);
	}

	if (GrowthStage == ERabbitGrowthStage::NotFound)
	{
		SayBubble(FText::FromString(TEXT("呜…好冷…有人路过吗？（靠近按 [E] 收养小月兔）")), 9999.0f);
	}
}

void AMoonRabbitCompanion::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (BubbleDisplayTimer > 0.0f && GrowthStage != ERabbitGrowthStage::NotFound)
	{
		BubbleDisplayTimer = FMath::Max(0.0f, BubbleDisplayTimer - DeltaTime);
	}

	HopAnimTime += DeltaTime;

	// 48° 立牌状态下未收养时兔耳左右发抖、微微低头
	if (GrowthStage == ERabbitGrowthStage::NotFound)
	{
		const float Shiver = FMath::Sin(HopAnimTime * 14.0f) * 8.0f;
		LeftEarMesh->SetRelativeRotation(FRotator(0.0f, 0.0f, -26.0f + Shiver));
		RightEarMesh->SetRelativeRotation(FRotator(0.0f, 0.0f, 26.0f - Shiver));
		if (RabbitPixelSprite)
		{
			RabbitPixelSprite->SetRelativeLocation(FVector(FMath::Sin(HopAnimTime * 28.0f) * 3.5f, 4.0f, 10.0f));
		}
		return;
	}

	UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>();
	if (!Sub)
	{
		return;
	}

	// ---- 分支 A：被安排留在家里看家（站在家园穹顶门口守候，玩家在外面越久她越思念掉心情！）----
	if (bStayingAtHome)
	{
		bIsSleepy = false;
		bBlanketTucked = false;
		BlanketMesh->SetVisibility(false);

		const FVector HomeWaitSpot(140.0f, -340.0f, 0.0f);
		SetActorLocation(HomeWaitSpot);

		if (APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0))
		{
			const bool bPlayerHome = Sub->IsLocationAtHome(PlayerPawn->GetActorLocation());
			if (!bPlayerHome && !Sub->bPauseTerminatorMotion)
			{
				bGreetedReturningPlayer = false;
				ApplyAwayTimeMoodDecay(DeltaTime);
			}
			else if (bPlayerHome && !bGreetedReturningPlayer)
			{
				bGreetedReturningPlayer = true;
				if (MoodPercent < 65.0f)
				{
					SayBubble(FText::FromString(TEXT("你终于回来啦！一个人在家好安静呀，耳朵都等耷拉了…快摸摸我或者给我吃颗团子嘛！")), 9.0f);
				}
				else
				{
					SayBubble(FText::FromString(TEXT("欢迎回家！我乖乖把家里收拾得干干净净的，下次带我一起出去看蓝地球好不好？")), 8.0f);
				}
			}
		}

		// 心情越低兔耳越垂软
		const float DroopAngle = (MoodPercent < 50.0f) ? 38.0f : 14.0f;
		const float GentleWave = FMath::Sin(HopAnimTime * 2.2f) * 5.0f;
		LeftEarMesh->SetRelativeRotation(FRotator(0.0f, 0.0f, -DroopAngle + GentleWave));
		RightEarMesh->SetRelativeRotation(FRotator(0.0f, 0.0f, DroopAngle - GentleWave));
		return;
	}

	// ---- 分支 B：跟着玩家出门旅行（心情温柔缓升）----
	if (!Sub->bPauseTerminatorMotion)
	{
		MoodPercent = FMath::Clamp(MoodPercent + 0.08f * DeltaTime, 0.0f, 100.0f);
	}

	if (bStayingInRover || GrowthStage == ERabbitGrowthStage::BabyRabbit)
	{
		if (ALunarRover* Rover = Sub->GetRover())
		{
			// 在双层陆行舰内立体走动（全景舰桥 <-> 1F 气闸工坊 <-> 2F 暖木茶室/女儿卧室/月见草温室）！
			// 外壳合上（玩家在车外拾荒）时，她会乖乖趴在车头巨型蓝玻璃里俯瞰并朝你挥手！
			FVector DesiredWorldLoc;
			if (!Rover->bCutawayInteriorOpen)
			{
				DesiredWorldLoc = Rover->GetPassengerSeatWorldLocation();
			}
			else if (bIsSleepy || bBlanketTucked)
			{
				DesiredWorldLoc = Rover->GetRabbitSleepWorldLocation();
			}
			else
			{
				const TArray<FVector> Spots = Rover->GetInteriorActivityWorldLocations();
				InteriorWanderTimer -= DeltaTime;
				if (InteriorWanderTimer <= 0.0f && Spots.Num() > 1)
				{
					InteriorWanderTimer = FMath::FRandRange(8.5f, 14.0f);
					CurrentInteriorSpotIndex = (CurrentInteriorSpotIndex + 1) % Spots.Num();
				}
				const int32 SafeIdx = FMath::Clamp(CurrentInteriorSpotIndex, 0, FMath::Max(0, Spots.Num() - 1));
				DesiredWorldLoc = Spots.IsValidIndex(SafeIdx) ? Spots[SafeIdx] : Rover->GetPassengerSeatWorldLocation();
			}

			// 相对于陆行舰体做 X/Z 双向平滑移动，支持上下 1F/2F 甲板走动！
			const float DesiredLocalX = DesiredWorldLoc.X - Rover->GetActorLocation().X;
			const float DesiredLocalZ = DesiredWorldLoc.Z;
			const float DeltaX = DesiredLocalX - InteriorLocalOffsetX;
			if (FMath::Abs(DeltaX) > 6.0f)
			{
				FacingSignX = (DeltaX > 0.0f) ? 1.0f : -1.0f;
			}
			const bool bWalkingInside = (FMath::Abs(DeltaX) > 6.0f) || (FMath::Abs(DesiredLocalZ - InteriorLocalOffsetZ) > 6.0f);
			InteriorLocalOffsetX = FMath::FInterpTo(InteriorLocalOffsetX, DesiredLocalX, DeltaTime, 2.2f);
			InteriorLocalOffsetZ = FMath::FInterpTo(InteriorLocalOffsetZ, DesiredLocalZ, DeltaTime, 2.4f);

			const float StepHop = bWalkingInside ? FMath::Abs(FMath::Sin(HopAnimTime * 9.0f)) * 10.0f : FMath::Sin(HopAnimTime * 2.8f) * 2.5f;
			const float YLayer = Rover->bCutawayInteriorOpen ? 6.0f : 24.0f; // 外壳合上时贴在蓝玻璃内侧清晰可见！
			SetActorLocation(FVector(Rover->GetActorLocation().X + InteriorLocalOffsetX, YLayer, InteriorLocalOffsetZ + StepHop));
		}

		// 巡航一段路程后进入可爱的“副驾打瞌睡”状态，提示玩家按 [C] 帮她盖毛毯！
		if (!bIsSleepy && !bBlanketTucked)
		{
			SleepyAccumSec += DeltaTime;
			if (SleepyAccumSec >= 55.0f)
			{
				bIsSleepy = true;
				SleepyAccumSec = 0.0f;
				SayBubble(FText::FromString(TEXT("呼啊…听着八音盒摇摇晃晃的好困呀…脑袋一点一点的…（按 [C] 打开车厢互动帮她盖毛毯）")), 9.0f);
			}
		}
	}
	else
	{
		bIsSleepy = false;
		bBlanketTucked = false;
		BlanketMesh->SetVisibility(false);

		if (APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0))
		{
			const FVector PlayerLoc = PlayerPawn->GetActorLocation();
			const FVector MyLoc = GetActorLocation();
			const FVector OffsetTarget = PlayerLoc + FVector(-110.0f, 95.0f, 0.0f);
			const float Dist2D = FVector::Dist2D(MyLoc, OffsetTarget);

			if (Dist2D > 2000.0f)
			{
				SetActorLocation(FVector(OffsetTarget.X, OffsetTarget.Y, 0.0f));
			}
			else if (Dist2D > 45.0f)
			{
				const float MoveDX = OffsetTarget.X - MyLoc.X;
				if (FMath::Abs(MoveDX) > 5.0f) FacingSignX = (MoveDX > 0.0f) ? 1.0f : -1.0f;
				FVector NewLoc = FMath::VInterpTo(MyLoc, FVector(OffsetTarget.X, OffsetTarget.Y, 0.0f), DeltaTime, 4.2f);
				NewLoc.Z = FMath::Abs(FMath::Sin(HopAnimTime * 8.5f)) * 22.0f;
				SetActorLocation(NewLoc);
			}
			else
			{
				SetActorLocation(FVector(MyLoc.X, MyLoc.Y, 0.0f));
			}
		}
	}

	// 2D 纸片立牌兔耳动画 + 像素精灵呼吸/打瞌睡/左右翻面动画
	if (RabbitPixelSprite)
	{
		const float BreathZ = (bIsSleepy || bBlanketTucked)
			? (0.94f + 0.04f * FMath::Sin(HopAnimTime * 2.0f))
			: (1.0f + 0.025f * FMath::Sin(HopAnimTime * 3.6f));
		const float TiltRoll = (bIsSleepy || bBlanketTucked) ? (6.0f * FMath::Sin(HopAnimTime * 1.4f)) : (2.0f * FMath::Sin(HopAnimTime * 3.0f));
		RabbitPixelSprite->SetRelativeLocation(FVector(0.0f, 4.0f, bStayingInRover ? 0.0f : 10.0f));
		RabbitPixelSprite->SetRelativeRotation(FRotator(0.0f, 0.0f, TiltRoll));
		RabbitPixelSprite->SetRelativeScale3D(FVector(FacingSignX, 1.0f, BreathZ));
	}

	if (bIsSleepy || bBlanketTucked)
	{
		const float Nod = FMath::Sin(HopAnimTime * 1.6f) * 8.0f;
		HeadMesh->SetRelativeRotation(FRotator(0.0f, 0.0f, 8.0f + Nod * 0.5f));
		LeftEarMesh->SetRelativeRotation(FRotator(0.0f, 0.0f, -42.0f + Nod));
		RightEarMesh->SetRelativeRotation(FRotator(0.0f, 0.0f, 42.0f - Nod));
	}
	else
	{
		HeadMesh->SetRelativeRotation(FRotator::ZeroRotator);
		const float EarWave = FMath::Sin(HopAnimTime * 3.4f) * 10.0f;
		LeftEarMesh->SetRelativeRotation(FRotator(0.0f, 0.0f, -12.0f + EarWave));
		RightEarMesh->SetRelativeRotation(FRotator(0.0f, 0.0f, 12.0f - EarWave));
	}

	IdleChatterTimer -= DeltaTime;
	if (IdleChatterTimer <= 0.0f)
	{
		IdleChatterTimer = FMath::FRandRange(24.0f, 36.0f);
		if (BubbleDisplayTimer <= 0.1f && !bBlanketTucked)
		{
			switch (GrowthStage)
			{
			case ERabbitGrowthStage::BabyRabbit:
				SayBubble(FText::FromString(TEXT("车厢里暖暖的…你的味道，比月之都的捣药房安心好多呀。")), 6.5f);
				break;
			case ERabbitGrowthStage::GrowingRabbit:
				SayBubble(FText::FromString(TEXT("快看！天上那个蓝色的球就是地球吗？上面是不是也有很多吃不完的团子呀？")), 6.5f);
				break;
			case ERabbitGrowthStage::MaidenRabbit:
				if (GetPersonalityBias() == ERabbitPersonalityBias::QuietGuardian)
				{
					SayBubble(FText::FromString(TEXT("不说话也没关系哦，就这样一起听着车轮压过月尘的声音，我就觉得很幸福了。")), 7.0f);
				}
				else if (GetPersonalityBias() == ERabbitPersonalityBias::EnergeticTinker)
				{
					SayBubble(FText::FromString(TEXT("下一段路要不要再去路边立一座灯塔或发光花坛？我现在拧螺丝比以前熟练多啦！")), 7.0f);
				}
				else
				{
					SayBubble(FText::FromString(TEXT("今天辛苦啦。要是累了，随时按 [V] 支起恒温小帐篷歇一会儿，和我聊聊心情吧。")), 7.0f);
				}
				break;
			default:
				break;
			}
		}
	}
}

void AMoonRabbitCompanion::AdoptRabbit()
{
	if (GrowthStage != ERabbitGrowthStage::NotFound)
	{
		return;
	}

	GrowthStage = ERabbitGrowthStage::BabyRabbit;
	bStayingInRover = true;
	bStayingAtHome = false;
	MoodPercent = 100.0f;
	AffectionPoints = 10;
	HeightCm = 76.0f;
	EquippedAccessory = ERabbitAccessory::ReimuRibbon;

	RecordHeightMark(1, TEXT("相遇的第一天！把她抱上月球车，用废品标尺在车壁划下第一道刻度。"));

	RefreshAppearanceForStage();
	RefreshAccessoryVisual();
	OnStageChanged.Broadcast(GrowthStage);

	if (UMoonAudioSubsystem* Audio = GetWorld()->GetSubsystem<UMoonAudioSubsystem>())
	{
		Audio->PlayCycleCompleteFanfare();
	}

	if (UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>())
	{
		Sub->AddJournalEntry(
			FText::FromString(TEXT("废墟里的长耳朵 · 我们的相遇")),
			FText::FromString(TEXT("在静海旧港废弃的玉兔观测站旁，捡到了抱着半块干团子发抖的小月兔。从今天起，这辆房车不再只有我一个人的呼吸声。"))
		);
	}

	SayBubble(FText::FromString(TEXT("你…愿意带我回家吗？那我要紧紧抓着你的衣角不放开咯！（按 [T] 摸耳朵 / [C] 车厢互动 / [V] 露营聊天）")), 9.0f);
}

FText AMoonRabbitCompanion::PetAndChat(bool bFeedDango)
{
	if (GrowthStage == ERabbitGrowthStage::NotFound)
	{
		return FText::FromString(TEXT("先靠近路边的小月兔按 [E] 把她抱上车吧！"));
	}

	bIsSleepy = false;
	bBlanketTucked = false;
	BlanketMesh->SetVisibility(false);

	AffectionPoints += bFeedDango ? 12 : 6;
	AdjustMood(bFeedDango ? 22.0f : 12.0f);
	TalkCareScore += bFeedDango ? 2.5f : 1.5f;

	if (UMoonAudioSubsystem* Audio = GetWorld()->GetSubsystem<UMoonAudioSubsystem>())
	{
		Audio->PlayPetChime();
	}

	FText Reply;
	if (bFeedDango)
	{
		switch (GrowthStage)
		{
		case ERabbitGrowthStage::BabyRabbit:
			Reply = FText::FromString(TEXT("唔姆唔姆！热乎乎的月见团子好好吃…耳朵都开心得翘起来啦！"));
			break;
		case ERabbitGrowthStage::GrowingRabbit:
			Reply = FText::FromString(TEXT("嘿嘿，铃瑚前辈做的团子都没你喂的好吃！来，分你一半~"));
			break;
		case ERabbitGrowthStage::MaidenRabbit:
			Reply = FText::FromString(TEXT("谢谢你一直记得我爱吃团子。其实…只要和你一起分享，在月球上哪里都是家呀。"));
			break;
		default:
			break;
		}
	}
	else
	{
		switch (GrowthStage)
		{
		case ERabbitGrowthStage::BabyRabbit:
			Reply = FText::FromString(TEXT("蹭蹭你的手心~ 摸兔耳朵的话，我就会乖乖在车里等你回来哦。"));
			break;
		case ERabbitGrowthStage::GrowingRabbit:
			Reply = FText::FromString(TEXT("唔呀，头发要被摸乱啦！不过…再多摸两下也可以啦，嘿嘿。"));
			break;
		case ERabbitGrowthStage::MaidenRabbit:
			Reply = FText::FromString(TEXT("我已经长这么高了，你还像小时候那样摸我耳朵呀…（微微脸红）那你也低一下头，换我摸摸你吧。"));
			break;
		default:
			break;
		}
	}

	SayBubble(Reply, 7.0f);
	if (UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>())
	{
		TryAdvanceGrowthStage(Sub->CurrentCycle);
	}
	return Reply;
}

FText AMoonRabbitCompanion::TuckBlanket()
{
	if (GrowthStage == ERabbitGrowthStage::NotFound)
	{
		return FText::FromString(TEXT("副驾还是空的，先去静海旧港接小月兔上车吧~"));
	}

	bStayingInRover = true;
	bBlanketTucked = true;
	bIsSleepy = false;
	BlanketMesh->SetVisibility(RabbitPixelSprite == nullptr);
	AffectionPoints += 10;
	AdjustMood(16.0f);
	QuietCompanyScore += 2.2f;
	TalkCareScore += 1.5f;

	if (UMoonAudioSubsystem* Audio = GetWorld()->GetSubsystem<UMoonAudioSubsystem>())
	{
		Audio->PlayPetChime();
	}

	FText Line;
	if (GrowthStage == ERabbitGrowthStage::BabyRabbit)
	{
		Line = FText::FromString(TEXT("（轻轻给她盖上暖绒毛毯，调低了收音机音量）“唔…暖暖的…梦里也有蓝色的地球和你…”"));
	}
	else if (GrowthStage == ERabbitGrowthStage::GrowingRabbit)
	{
		Line = FText::FromString(TEXT("（把毛毯拉到她下巴，她迷迷糊糊地笑了笑）“再让我眯十分钟…下一段路换我帮你看路标…”"));
	}
	else
	{
		Line = FText::FromString(TEXT("（温柔地帮她披上毛毯，车厢进入静谧守候模式）“谢谢…有你在驾驶座上，我睡得比任何时候都安心。”"));
	}

	SayBubble(Line, 8.5f);
	return Line;
}

void AMoonRabbitCompanion::UnlockAccessory(ERabbitAccessory Acc)
{
	if (!UnlockedAccessories.Contains(Acc))
	{
		UnlockedAccessories.Add(Acc);
	}
}

FText AMoonRabbitCompanion::EquipNextUnlockedAccessory()
{
	if (UnlockedAccessories.Num() == 0)
	{
		UnlockedAccessories.Add(ERabbitAccessory::None);
	}
	int32 CurIdx = UnlockedAccessories.Find(EquippedAccessory);
	CurIdx = (CurIdx == INDEX_NONE) ? 0 : ((CurIdx + 1) % UnlockedAccessories.Num());
	EquipAccessory(UnlockedAccessories[CurIdx]);

	const FString AccName = MoonTravelText::GetAccessoryDisplayName(EquippedAccessory).ToString();
	const FText Reply = FText::FromString(FString::Printf(TEXT("戴上【%s】啦！快看看镜子，配我的长耳朵好不好看呀？"), *AccName));
	SayBubble(Reply, 6.0f);
	return Reply;
}

void AMoonRabbitCompanion::EquipAccessory(ERabbitAccessory Acc)
{
	EquippedAccessory = Acc;
	RefreshAccessoryVisual();
}

FText AMoonRabbitCompanion::RespondToPlayerMood(EPlayerMoodTag Mood)
{
	if (UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>())
	{
		Sub->LastRecordedMood = Mood;
	}

	if (GrowthStage == ERabbitGrowthStage::NotFound)
	{
		return FText::FromString(TEXT("对着恒温炉火深呼吸了一口气。等捡到小月兔后，就有家人一起分享心事啦。"));
	}

	AffectionPoints += 12;
	AdjustMood(18.0f);
	TalkCareScore += 3.0f;

	if (UMoonAudioSubsystem* Audio = GetWorld()->GetSubsystem<UMoonAudioSubsystem>())
	{
		Audio->PlayPetChime();
	}

	FText Reply;
	switch (Mood)
	{
	case EPlayerMoodTag::TiredNeedRest:
		Reply = (GrowthStage == ERabbitGrowthStage::MaidenRabbit)
			? FText::FromString(TEXT("辛苦啦，今天已经非常非常努力了。把手交给我，不赶路也没关系，我们就留在晨昏线最温暖的地方吹风吧。"))
			: FText::FromString(TEXT("呼呼~ 痛痛和疲惫都飞走吧！我把软软的耳朵借你靠一会儿，咱们先吃颗热团子歇歇好不好？"));
		break;

	case EPlayerMoodTag::HappyLittleThing:
		Reply = FText::FromString(TEXT("哇！！听见你今天有开心的小事，我的兔耳朵都忍不住跟着晃起来啦！快记进我们的环月手账里，让蓝色地球也听见！"));
		break;

	case EPlayerMoodTag::AnxiousNeedTalk:
		Reply = (GrowthStage == ERabbitGrowthStage::MaidenRabbit)
			? FText::FromString(TEXT("没关系，烦心的事情慢慢说给我听就好。就算全世界都很吵，在月球这辆小小房车里，我永远站在你这边。"))
			: FText::FromString(TEXT("虽然我还不太懂大人的烦恼，但我知道把不开心的事装进火箭发射到外太空就会轻松一点！我会一直牵着你的手的！"));
		break;

	case EPlayerMoodTag::QuietCompany:
	default:
		QuietCompanyScore += 3.0f;
		Reply = FText::FromString(TEXT("嗯，那我们什么都不说。就听着恒温炉轻轻噼啪响、看着窗外挂在夜空里的蓝色地球，安安静静待在一起。"));
		break;
	}

	SayBubble(Reply, 9.5f);

	if (UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>())
	{
		Sub->AddJournalEntry(
			FText::FromString(FString::Printf(TEXT("篝火树洞 · %s"), *MoonTravelText::GetMoodDisplayName(Mood).ToString())),
			FText::FromString(FString::Printf(TEXT("在路边支起恒温小帐篷聊了会儿心里话。%s回我说：“%s”"), *RabbitName.ToString(), *Reply.ToString()))
		);
	}
	return Reply;
}

FText AMoonRabbitCompanion::ListenToBedtimeStory(int32 StoryIndex)
{
	static const TCHAR* Stories[5] = {
		TEXT("【竹取物语 · 辉夜的竹简】“很久以前，竹林里降生了一位发光的月之公主。她虽回到月球，却永远怀念着人间热腾腾的饭菜与爱她的人。” ——小月兔轻声说：“我比辉夜公主幸运，因为爱我的人就在月球上陪着我呀。”"),
		TEXT("【永远亭的捣药声】“地面上有座藏在迷途竹林里的宅邸，里面住着一只学会微笑的逃亡月兔。” ——小月兔眼睛发亮：“那就是铃仙前辈吧！”"),
		TEXT("【魔法之森的发光蘑菇】“穿过浓雾森林，有位黑白衣服的少女总爱骑着扫帚在夜空撒下星星。” ——小月兔笑道：“难怪总有半截扫帚从隙间掉上来！”"),
		TEXT("【雾之湖的冰晶妖精】“地球的夏天有个清凉的湖泊，蓝色翅膀的小妖精总宣称自己是最强的。” ——小月兔好奇：“不知道月球黑夜和她比，哪个更冷呢？”"),
		TEXT("【晨昏线上的约定】“有人在灼热与极寒之间走出了一条发光的花路，一圈又一圈，把寂静荒原走成了故乡。” ——小月兔靠在你肩头：“这就是我们的故事对不对？”")
	};

	const int32 Clamped = FMath::Clamp(StoryIndex, 0, 4);
	AffectionPoints += 10;
	TalkCareScore += 2.0f;

	if (UMoonAudioSubsystem* Audio = GetWorld()->GetSubsystem<UMoonAudioSubsystem>())
	{
		Audio->PlayPetChime();
	}

	const FText StoryText = FText::FromString(Stories[Clamped]);
	SayBubble(StoryText, 10.0f);
	return StoryText;
}

bool AMoonRabbitCompanion::ToggleFollowPlayer()
{
	if (GrowthStage == ERabbitGrowthStage::NotFound)
	{
		return false;
	}

	if (GrowthStage == ERabbitGrowthStage::BabyRabbit)
	{
		SayBubble(FText::FromString(TEXT("我现在还太小啦，还没有合身的月兔宇航服…等我再长大一点（绕完第1圈或亲密度达40），就能陪你下车捡宝贝咯！")), 6.5f);
		bStayingInRover = true;
		return false;
	}

	bStayingInRover = !bStayingInRover;
	if (bStayingInRover)
	{
		SayBubble(FText::FromString(TEXT("好哒，那我回温暖的车厢里帮你泡茶看家，走远了记得按 [H] 喊我哦！")), 5.5f);
	}
	else
	{
		SayBubble(FText::FromString(TEXT("穿好迷你宇航服啦！出发去捡闪闪发光的宝物吧！")), 5.5f);
	}
	return true;
}

void AMoonRabbitCompanion::NotifyCoopAction(const FString& ActionName)
{
	if (GrowthStage == ERabbitGrowthStage::NotFound)
	{
		return;
	}

	AffectionPoints += 4;
	CoopExploreScore += 1.8f;

	if (GrowthStage == ERabbitGrowthStage::BabyRabbit)
	{
		SayBubble(FText::FromString(FString::Printf(TEXT("哇！你刚才在外面忙活【%s】，我在车窗后面看得眼睛都亮啦！"), *ActionName)), 5.5f);
	}
	else
	{
		SayBubble(FText::FromString(FString::Printf(TEXT("【%s】搞定！荒凉的月球因为我们一点点变热闹了呢~"), *ActionName)), 5.5f);
	}
}

void AMoonRabbitCompanion::AddQuietCompanyTime(float DeltaSeconds)
{
	if (GrowthStage != ERabbitGrowthStage::NotFound)
	{
		QuietCompanyScore += DeltaSeconds * 0.08f;
	}
}

void AMoonRabbitCompanion::OnCycleCompleted(int32 NewCycleNumber)
{
	if (GrowthStage == ERabbitGrowthStage::NotFound)
	{
		return;
	}

	if (HeightCm < 156.0f)
	{
		HeightCm = FMath::Min(156.0f, HeightCm + FMath::FRandRange(11.0f, 15.0f));
	}
	AffectionPoints += 15;

	RecordHeightMark(NewCycleNumber, FString::Printf(TEXT("第 %d 圈归家量身高！车厢壁上的刻痕又往上移了一截！"), NewCycleNumber));
	TryAdvanceGrowthStage(NewCycleNumber);
}

void AMoonRabbitCompanion::RecordHeightMark(int32 CycleNum, const FString& RemarkStr)
{
	FHeightMarkRecord Mark;
	Mark.CycleNumber = CycleNum;
	Mark.HeightCm = HeightCm;
	Mark.Remark = FText::FromString(RemarkStr);
	HeightMarks.Add(Mark);
}

void AMoonRabbitCompanion::TryAdvanceGrowthStage(int32 CurrentCycle)
{
	if (GrowthStage == ERabbitGrowthStage::BabyRabbit && (CurrentCycle >= 2 || AffectionPoints >= 40))
	{
		GrowthStage = ERabbitGrowthStage::GrowingRabbit;
		HeightCm = FMath::Max(HeightCm, 114.0f);
		RefreshAppearanceForStage();
		OnStageChanged.Broadcast(GrowthStage);
		SayBubble(FText::FromString(TEXT("快看车厢上的身高刻痕！我进入【成长期】啦！现在按 [G] 可以让我穿迷你宇航服陪你一起下车拾荒咯！")), 9.5f);
	}
	else if (GrowthStage == ERabbitGrowthStage::GrowingRabbit && (CurrentCycle >= 4 || AffectionPoints >= 90))
	{
		GrowthStage = ERabbitGrowthStage::MaidenRabbit;
		HeightCm = FMath::Max(HeightCm, 152.0f);
		RefreshAppearanceForStage();
		OnStageChanged.Broadcast(GrowthStage);
		SayBubble(FText::FromString(TEXT("不知不觉已经长成【少女期】啦…谢谢你把我养大。以后换我来照顾容易累的你，好不好？")), 9.5f);
	}
}

ERabbitPersonalityBias AMoonRabbitCompanion::GetPersonalityBias() const
{
	if (TalkCareScore < 3.0f && CoopExploreScore < 3.0f && QuietCompanyScore < 3.0f)
	{
		return ERabbitPersonalityBias::Balanced;
	}
	if (TalkCareScore >= CoopExploreScore && TalkCareScore >= QuietCompanyScore)
	{
		return ERabbitPersonalityBias::GentleListener;
	}
	if (CoopExploreScore >= TalkCareScore && CoopExploreScore >= QuietCompanyScore)
	{
		return ERabbitPersonalityBias::EnergeticTinker;
	}
	return ERabbitPersonalityBias::QuietGuardian;
}

FText AMoonRabbitCompanion::SetStayingAtHome(bool bStayHome)
{
	bStayingAtHome = bStayHome;
	bGreetedReturningPlayer = true;

	FText Msg;
	if (bStayHome)
	{
		bStayingInRover = true;
		SetActorLocation(FVector(140.0f, -340.0f, 0.0f));
		Msg = FText::FromString(TEXT("嗯…好吧，那我乖乖留在家里看家，省下的燃料留给车子跑快点！不过你可别在外面太久呀，我会想你的…"));
	}
	else
	{
		bStayingInRover = true;
		AdjustMood(15.0f);
		Msg = FText::FromString(TEXT("太好啦！可以跟着你一起坐车看蓝地球咯！我已经在暖黄大侧窗旁坐好啦~（车载油耗与补给消耗增加）"));
	}
	SayBubble(Msg, 8.0f);
	return Msg;
}

void AMoonRabbitCompanion::AdjustMood(float DeltaMood)
{
	MoodPercent = FMath::Clamp(MoodPercent + DeltaMood, 0.0f, 100.0f);
}

float AMoonRabbitCompanion::ApplyAwayTimeMoodDecay(float AwaySeconds)
{
	if (AwaySeconds <= 0.0f || GrowthStage == ERabbitGrowthStage::NotFound)
	{
		return 0.0f;
	}
	const float Loss = (AwaySeconds / 60.0f) * AwayMoodDecayPerMinute;
	const float OldMood = MoodPercent;
	MoodPercent = FMath::Clamp(MoodPercent - Loss, 5.0f, 100.0f);
	return OldMood - MoodPercent;
}

void AMoonRabbitCompanion::ResetToWildNotFound(const FVector& WildLocation)
{
	GrowthStage = ERabbitGrowthStage::NotFound;
	AffectionPoints = 0;
	MoodPercent = 100.0f;
	HeightCm = 72.0f;
	TalkCareScore = 0.0f;
	CoopExploreScore = 0.0f;
	QuietCompanyScore = 0.0f;
	bStayingInRover = true;
	bStayingAtHome = false;
	bIsSleepy = false;
	bBlanketTucked = false;
	EquippedAccessory = ERabbitAccessory::None;
	UnlockedAccessories.Empty();
	UnlockedAccessories.Add(ERabbitAccessory::None);
	UnlockedAccessories.Add(ERabbitAccessory::ReimuRibbon);
	HeightMarks.Empty();
	BlanketMesh->SetVisibility(false);
	SetActorLocation(WildLocation);
	RefreshAppearanceForStage();
	SayBubble(FText::FromString(TEXT("呜…好冷…有人路过吗？（靠近按 [E] 收养小月兔）")), 9999.0f);
}

FText AMoonRabbitCompanion::GetOffscreenCalloutText(float DistanceToRover, float PlayerTempC) const
{
	if (GrowthStage == ERabbitGrowthStage::NotFound)
	{
		return FText::FromString(TEXT("月球车方向（按 [H] 闪灯）"));
	}
	if (bStayingAtHome)
	{
		return FText::FromString(FString::Printf(TEXT("月球车方向（小月兔正独自留在家园等你 · 心情 %.0f%%）"), MoodPercent));
	}

	const bool bTooCold = PlayerTempC < 0.0f;
	const bool bTooHot = PlayerTempC > 45.0f;

	switch (GrowthStage)
	{
	case ERabbitGrowthStage::BabyRabbit:
		if (bTooCold) return FText::FromString(TEXT("呜…外面好冷呀，快回车里暖和一下吧！"));
		if (bTooHot)  return FText::FromString(TEXT("白昼太阳好晒！快回来呀，我怕…"));
		if (DistanceToRover > 1400.0f) return FText::FromString(TEXT("别走太远嘛，我趴在车窗上看不到你啦…"));
		return FText::FromString(TEXT("车在这边哦~ 我乖乖在车里等你！"));

	case ERabbitGrowthStage::GrowingRabbit:
		if (bTooCold) return FText::FromString(TEXT("温度降下来啦！快按 [H] 对准车灯跑回来！"));
		if (bTooHot)  return FText::FromString(TEXT("那边太靠近白昼啦，快回来吹空调吃团子！"));
		return FText::FromString(TEXT("发现什么好玩的幻想乡漂流物了吗？车在这边~"));

	case ERabbitGrowthStage::MaidenRabbit:
		if (bTooCold || bTooHot) return FText::FromString(TEXT("外面温差太大了，我把热茶和毛毯都备好了，快回来吧。"));
		return FText::FromString(TEXT("我一直在车里守着灯火等你，不着急，注意安全。"));

	default:
		return FText::FromString(TEXT("月球车方向"));
	}
}

FText AMoonRabbitCompanion::GenerateHornReply()
{
	FText Reply;
	switch (GrowthStage)
	{
	case ERabbitGrowthStage::BabyRabbit:
		Reply = FText::FromString(TEXT("嘟嘟——！我在这儿！我帮你把车灯闪得亮亮的！"));
		break;
	case ERabbitGrowthStage::GrowingRabbit:
		Reply = FText::FromString(TEXT("收到呼唤！车灯已全开，朝着亮光跑回来就行啦~"));
		break;
	case ERabbitGrowthStage::MaidenRabbit:
		Reply = FText::FromString(TEXT("听到你的呼唤啦。热茶刚泡好，跟着我的车灯慢慢回来吧。"));
		break;
	default:
		Reply = FText::FromString(TEXT("嘟——！（月球车闪烁了车灯）"));
		break;
	}
	SayBubble(Reply, 6.0f);
	return Reply;
}

FText AMoonRabbitCompanion::GeneratePhotoNote(EMoonLoopSegment Segment, bool bFromStand) const
{
	const FString SegName = MoonTravelText::GetSegmentDisplayName(Segment).ToString();
	if (GrowthStage == ERabbitGrowthStage::NotFound)
	{
		return FText::FromString(FString::Printf(TEXT("独自在【%s】拍下的晨昏线光影。"), *SegName));
	}
	if (bFromStand)
	{
		switch (GrowthStage)
		{
		case ERabbitGrowthStage::BabyRabbit:
			return FText::FromString(FString::Printf(TEXT("“在%s的合影架前！那时候我还只到你的膝盖高呢！”"), *SegName));
		case ERabbitGrowthStage::GrowingRabbit:
			return FText::FromString(FString::Printf(TEXT("“在%s的同一个合影架前！快看，我比上一圈又长高了一大截！”"), *SegName));
		case ERabbitGrowthStage::MaidenRabbit:
			return FText::FromString(FString::Printf(TEXT("“再次站在%s的同一个机位，我已经能和你并肩看地球啦。”"), *SegName));
		default:
			break;
		}
	}
	return FText::FromString(FString::Printf(TEXT("“和最喜欢的人在%s留下的拍立得，背面偷偷画了一只小兔子~”"), *SegName));
}

void AMoonRabbitCompanion::SayBubble(const FText& Text, float Duration)
{
	LatestBubbleText = Text;
	BubbleDisplayTimer = Duration;
	OnRabbitSpoke.Broadcast(Text);
}

void AMoonRabbitCompanion::ApplyLoadedState(
	ERabbitGrowthStage InStage, int32 InAffection, float InHeightCm,
	float InTalk, float InCoop, float InQuiet,
	ERabbitAccessory InEquipped, const TArray<ERabbitAccessory>& InUnlocked,
	const TArray<FHeightMarkRecord>& InMarks, EPlayerMoodTag LastMood,
	float InMoodPercent, bool bInStayingAtHome)
{
	GrowthStage = InStage;
	AffectionPoints = InAffection;
	MoodPercent = FMath::Clamp(InMoodPercent, 5.0f, 100.0f);
	bStayingAtHome = bInStayingAtHome;
	HeightCm = InHeightCm;
	TalkCareScore = InTalk;
	CoopExploreScore = InCoop;
	QuietCompanyScore = InQuiet;
	EquippedAccessory = InEquipped;
	if (InUnlocked.Num() > 0) UnlockedAccessories = InUnlocked;
	HeightMarks = InMarks;

	RefreshAppearanceForStage();
	RefreshAccessoryVisual();

	// 长期情绪记忆：根据玩家上次离开前倾诉的心情，上线后主动温柔回应！
	if (GrowthStage != ERabbitGrowthStage::NotFound)
	{
		if (LastMood == EPlayerMoodTag::TiredNeedRest)
		{
			SayBubble(FText::FromString(TEXT("欢迎回来！我记得上次你说有点累…今天不赶路也没关系，茶已经泡好啦，我们在这里多吹会儿风吧~")), 9.5f);
		}
		else if (LastMood == EPlayerMoodTag::AnxiousNeedTalk)
		{
			SayBubble(FText::FromString(TEXT("你回来啦！上次的烦心事好一点了吗？随时可以按 [V] 支起帐篷再和我说说哦，我一直都在。")), 9.5f);
		}
		else if (LastMood == EPlayerMoodTag::HappyLittleThing)
		{
			SayBubble(FText::FromString(TEXT("欢迎回来！希望今天也有像上次一样让你开心的小事发生，咱们出发看蓝地球吧~")), 8.5f);
		}
		else
		{
			SayBubble(FText::FromString(TEXT("欢迎回到月球晨昏线！我一直守在车里等你回来呢~")), 7.5f);
		}
	}
}

void AMoonRabbitCompanion::RefreshAppearanceForStage()
{
	float ScaleMul = 0.65f;
	FLinearColor OutfitColor(0.95f, 0.85f, 0.72f, 1.0f);

	switch (GrowthStage)
	{
	case ERabbitGrowthStage::NotFound:
	case ERabbitGrowthStage::BabyRabbit:
		ScaleMul = 0.62f;
		OutfitColor = FLinearColor(0.96f, 0.84f, 0.68f, 1.0f);
		break;
	case ERabbitGrowthStage::GrowingRabbit:
		ScaleMul = 0.86f;
		OutfitColor = FLinearColor(0.56f, 0.76f, 0.98f, 1.0f);
		break;
	case ERabbitGrowthStage::MaidenRabbit:
		ScaleMul = 1.12f;
		OutfitColor = FLinearColor(0.76f, 0.48f, 0.92f, 1.0f);
		break;
	}

	// 48° 2D 纸片立牌造型：幼兔期娇小到玩家腰际，少女期长到与玩家并肩，身高成长一目了然！
	BodyMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 42.0f * ScaleMul));
	BodyMesh->SetRelativeScale3D(FVector(0.62f * ScaleMul, 0.08f, 0.84f * ScaleMul));

	HeadMesh->SetRelativeLocation(FVector(0.0f, 4.0f, 102.0f * ScaleMul));
	HeadMesh->SetRelativeScale3D(FVector(0.64f * ScaleMul, 0.08f, 0.62f * ScaleMul));

	BlanketMesh->SetRelativeLocation(FVector(0.0f, 8.0f, 40.0f * ScaleMul));
	BlanketMesh->SetRelativeScale3D(FVector(0.84f * ScaleMul, 0.08f, 0.72f * ScaleMul));

	// 高高竖向天空的两只超萌 2D 长兔耳！
	const float EarLen = (GrowthStage == ERabbitGrowthStage::BabyRabbit || GrowthStage == ERabbitGrowthStage::NotFound) ? 1.15f : 0.92f;
	LeftEarMesh->SetRelativeLocation(FVector(-22.0f, 0.0f, 68.0f));
	LeftEarMesh->SetRelativeScale3D(FVector(0.24f, 0.08f, EarLen));

	RightEarMesh->SetRelativeLocation(FVector(22.0f, 0.0f, 68.0f));
	RightEarMesh->SetRelativeScale3D(FVector(0.24f, 0.08f, EarLen));

	if (RabbitPixelSprite)
	{
		if (UMoonPixelArtSubsystem* PixelSub = GetWorld()->GetSubsystem<UMoonPixelArtSubsystem>())
		{
			FString SpriteFile = TEXT("rabbit_baby.png");
			float SpriteHeight = 108.0f;
			if (GrowthStage == ERabbitGrowthStage::GrowingRabbit)
			{
				SpriteFile = TEXT("rabbit_growing.png");
				SpriteHeight = 148.0f;
			}
			else if (GrowthStage == ERabbitGrowthStage::MaidenRabbit)
			{
				SpriteFile = TEXT("rabbit_maiden.png");
				SpriteHeight = 178.0f;
			}
			PixelSub->UpdatePixelSpriteQuad(RabbitPixelSprite, SpriteFile, 0.0f, SpriteHeight, true, false);
		}
		BodyMesh->SetVisibility(false);
		HeadMesh->SetVisibility(false);
		LeftEarMesh->SetVisibility(false);
		RightEarMesh->SetVisibility(false);
		AccessoryMesh->SetVisibility(false);
		BlanketMesh->SetVisibility(false);
		return;
	}

	if (BodyMatInst)
	{
		BodyMatInst->SetVectorParameterValue(TEXT("Color"), OutfitColor);
	}
	RefreshAccessoryVisual();
}

void AMoonRabbitCompanion::RefreshAccessoryVisual()
{
	if (RabbitPixelSprite)
	{
		AccessoryMesh->SetVisibility(false);
		return;
	}
	if (GrowthStage == ERabbitGrowthStage::NotFound || EquippedAccessory == ERabbitAccessory::None)
	{
		AccessoryMesh->SetVisibility(false);
		return;
	}

	AccessoryMesh->SetVisibility(true);
	FLinearColor AccColor(0.92f, 0.18f, 0.22f, 1.0f);
	switch (EquippedAccessory)
	{
	case ERabbitAccessory::ReimuRibbon:
		AccColor = FLinearColor(0.92f, 0.18f, 0.22f, 1.0f);
		AccessoryMesh->SetRelativeLocation(FVector(0.0f, 6.0f, 44.0f));
		AccessoryMesh->SetRelativeScale3D(FVector(0.82f, 0.08f, 0.28f));
		break;
	case ERabbitAccessory::MarisaStarClip:
		AccColor = FLinearColor(1.0f, 0.86f, 0.22f, 1.0f);
		AccessoryMesh->SetRelativeLocation(FVector(32.0f, 6.0f, 32.0f));
		AccessoryMesh->SetRelativeScale3D(FVector(0.36f, 0.08f, 0.36f));
		break;
	case ERabbitAccessory::ReisenEarpiece:
		AccColor = FLinearColor(0.76f, 0.44f, 0.98f, 1.0f);
		AccessoryMesh->SetRelativeLocation(FVector(-34.0f, 6.0f, 16.0f));
		AccessoryMesh->SetRelativeScale3D(FVector(0.24f, 0.08f, 0.48f));
		break;
	case ERabbitAccessory::HecatiaCrown:
		AccColor = FLinearColor(0.28f, 0.72f, 0.98f, 1.0f);
		AccessoryMesh->SetRelativeLocation(FVector(0.0f, 6.0f, 52.0f));
		AccessoryMesh->SetRelativeScale3D(FVector(0.58f, 0.08f, 0.28f));
		break;
	default:
		break;
	}

	if (AccessoryMatInst)
	{
		AccessoryMatInst->SetVectorParameterValue(TEXT("Color"), AccColor);
	}
}
