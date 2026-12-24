// Copyright TouHou MoonTravel. All Rights Reserved.

#include "Companion/MoonRabbitCompanion.h"
#include "Systems/TerminatorSubsystem.h"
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

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereFinder(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MatFinder(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	// 小月兔身体（随成长阶段变高、换装配色）
	BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyMesh"));
	BodyMesh->SetupAttachment(RootScene);
	BodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (CylFinder.Succeeded()) BodyMesh->SetStaticMesh(CylFinder.Object);
	if (MatFinder.Succeeded()) BodyMesh->SetMaterial(0, MatFinder.Object);

	// 头部
	HeadMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HeadMesh"));
	HeadMesh->SetupAttachment(RootScene);
	HeadMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (SphereFinder.Succeeded()) HeadMesh->SetStaticMesh(SphereFinder.Object);
	if (MatFinder.Succeeded()) HeadMesh->SetMaterial(0, MatFinder.Object);

	// 标志性的两只长兔耳！
	LeftEarMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LeftEarMesh"));
	LeftEarMesh->SetupAttachment(HeadMesh);
	LeftEarMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (CylFinder.Succeeded()) LeftEarMesh->SetStaticMesh(CylFinder.Object);
	if (MatFinder.Succeeded()) LeftEarMesh->SetMaterial(0, MatFinder.Object);

	RightEarMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RightEarMesh"));
	RightEarMesh->SetupAttachment(HeadMesh);
	RightEarMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (CylFinder.Succeeded()) RightEarMesh->SetStaticMesh(CylFinder.Object);
	if (MatFinder.Succeeded()) RightEarMesh->SetMaterial(0, MatFinder.Object);

	// 东方风味红白蝴蝶结（拾荒送给她后会戴上）
	RibbonMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RibbonMesh"));
	RibbonMesh->SetupAttachment(HeadMesh);
	RibbonMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (CubeFinder.Succeeded()) RibbonMesh->SetStaticMesh(CubeFinder.Object);
	if (MatFinder.Succeeded()) RibbonMesh->SetMaterial(0, MatFinder.Object);

	// 柔和月光光晕（方便在废墟里一眼认出她）
	SoftAuraLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("SoftAuraLight"));
	SoftAuraLight->SetupAttachment(RootScene);
	SoftAuraLight->SetRelativeLocation(FVector(0.0f, 0.0f, 90.0f));
	SoftAuraLight->SetLightColor(FLinearColor(1.0f, 0.85f, 0.92f));
	SoftAuraLight->SetIntensity(4500.0f);
	SoftAuraLight->SetAttenuationRadius(480.0f);
}

void AMoonRabbitCompanion::BeginPlay()
{
	Super::BeginPlay();

	BodyMatInst = BodyMesh->CreateAndSetMaterialInstanceDynamic(0);
	if (UMaterialInstanceDynamic* HeadMID = HeadMesh->CreateAndSetMaterialInstanceDynamic(0))
	{
		HeadMID->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.99f, 0.96f, 0.94f, 1.0f));
	}
	if (UMaterialInstanceDynamic* EarMID1 = LeftEarMesh->CreateAndSetMaterialInstanceDynamic(0))
	{
		EarMID1->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.98f, 0.86f, 0.90f, 1.0f));
	}
	if (UMaterialInstanceDynamic* EarMID2 = RightEarMesh->CreateAndSetMaterialInstanceDynamic(0))
	{
		EarMID2->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.98f, 0.86f, 0.90f, 1.0f));
	}
	if (UMaterialInstanceDynamic* RibMID = RibbonMesh->CreateAndSetMaterialInstanceDynamic(0))
	{
		RibMID->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.92f, 0.18f, 0.22f, 1.0f));
	}

	RefreshAppearanceForStage();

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

	// 未收养前在废墟里瑟瑟发抖
	if (GrowthStage == ERabbitGrowthStage::NotFound)
	{
		const float Shiver = FMath::Sin(HopAnimTime * 14.0f) * 3.0f;
		LeftEarMesh->SetRelativeRotation(FRotator(15.0f + Shiver, 0.0f, -35.0f));
		RightEarMesh->SetRelativeRotation(FRotator(15.0f - Shiver, 0.0f, 35.0f));
		return;
	}

	UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>();
	if (!Sub)
	{
		return;
	}

	// 1. 在车内休息/探头看窗外
	if (bStayingInRover || GrowthStage == ERabbitGrowthStage::BabyRabbit)
	{
		if (ALunarRover* Rover = Sub->GetRover())
		{
			FVector TargetLoc = Rover->GetPassengerSeatWorldLocation();
			TargetLoc.Z += FMath::Sin(HopAnimTime * 3.2f) * 4.0f;
			SetActorLocation(TargetLoc);
		}
	}
	else
	{
		// 2. 成长期/少女期下车伴行，软萌蹦跳跟随玩家
		if (APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0))
		{
			const FVector PlayerLoc = PlayerPawn->GetActorLocation();
			const FVector MyLoc = GetActorLocation();
			const FVector OffsetTarget = PlayerLoc + FVector(-110.0f, 95.0f, 0.0f);
			const float Dist2D = FVector::Dist2D(MyLoc, OffsetTarget);

			if (Dist2D > 2000.0f)
			{
				// 防止绕圈跨点拉扯，瞬移回玩家身侧
				SetActorLocation(FVector(OffsetTarget.X, OffsetTarget.Y, 0.0f));
			}
			else if (Dist2D > 45.0f)
			{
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

	// 耳朵呼吸摇晃动画
	const float EarWave = FMath::Sin(HopAnimTime * 2.8f) * 6.0f;
	LeftEarMesh->SetRelativeRotation(FRotator(EarWave, 0.0f, -12.0f));
	RightEarMesh->SetRelativeRotation(FRotator(-EarWave, 0.0f, 12.0f));

	// 定时自言自语温暖陪伴
	IdleChatterTimer -= DeltaTime;
	if (IdleChatterTimer <= 0.0f)
	{
		IdleChatterTimer = FMath::FRandRange(22.0f, 34.0f);
		if (BubbleDisplayTimer <= 0.1f)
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
					SayBubble(FText::FromString(TEXT("下一段路要不要再去路边立一座灯塔？我现在拧螺丝比以前熟练多啦！")), 7.0f);
				}
				else
				{
					SayBubble(FText::FromString(TEXT("今天辛苦啦。要是累了，随时把车停在晨昏线最暖和的地方歇一会儿吧，我给你泡茶。")), 7.0f);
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
	AffectionPoints = 10;
	HeightCm = 76.0f;

	RefreshAppearanceForStage();
	OnStageChanged.Broadcast(GrowthStage);
	SayBubble(FText::FromString(TEXT("你…愿意带我回家吗？那我要紧紧抓着你的衣角不放开咯！（按 [T] 摸耳朵/喂团子）")), 8.5f);
}

FText AMoonRabbitCompanion::PetAndChat(bool bFeedDango)
{
	if (GrowthStage == ERabbitGrowthStage::NotFound)
	{
		return FText::FromString(TEXT("先靠近路边的小月兔按 [E] 把她抱上车吧！"));
	}

	AffectionPoints += bFeedDango ? 12 : 6;
	TalkCareScore += bFeedDango ? 2.5f : 1.5f;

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

	// 亲密度足够时也可以立即检查成长
	if (UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>())
	{
		TryAdvanceGrowthStage(Sub->CurrentCycle);
	}
	return Reply;
}

bool AMoonRabbitCompanion::ToggleFollowPlayer()
{
	if (GrowthStage == ERabbitGrowthStage::NotFound)
	{
		return false;
	}

	if (GrowthStage == ERabbitGrowthStage::BabyRabbit)
	{
		SayBubble(FText::FromString(TEXT("我现在还太小啦，还没有合身的月兔宇航服…等我再长大一点，就能陪你一起下车捡宝贝咯！")), 6.0f);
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

	// 每绕月一圈回家量一次身高（车厢墙上的身高刻痕！）
	if (HeightCm < 156.0f)
	{
		HeightCm = FMath::Min(156.0f, HeightCm + FMath::FRandRange(10.0f, 14.0f));
	}
	AffectionPoints += 15;

	TryAdvanceGrowthStage(NewCycleNumber);
}

void AMoonRabbitCompanion::TryAdvanceGrowthStage(int32 CurrentCycle)
{
	if (GrowthStage == ERabbitGrowthStage::BabyRabbit && (CurrentCycle >= 2 || AffectionPoints >= 40))
	{
		GrowthStage = ERabbitGrowthStage::GrowingRabbit;
		HeightCm = FMath::Max(HeightCm, 114.0f);
		RefreshAppearanceForStage();
		OnStageChanged.Broadcast(GrowthStage);
		SayBubble(FText::FromString(TEXT("快看车厢上的身高刻痕！我长高啦！现在按 [G] 可以让我穿小宇航服陪你一起下车拾荒咯！")), 9.0f);
	}
	else if (GrowthStage == ERabbitGrowthStage::GrowingRabbit && (CurrentCycle >= 4 || AffectionPoints >= 90))
	{
		GrowthStage = ERabbitGrowthStage::MaidenRabbit;
		HeightCm = FMath::Max(HeightCm, 152.0f);
		RefreshAppearanceForStage();
		OnStageChanged.Broadcast(GrowthStage);
		SayBubble(FText::FromString(TEXT("不知不觉已经一起绕过好几圈月亮啦…谢谢你把我养大。以后换我来照顾容易累的你，好不好？")), 9.5f);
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

FText AMoonRabbitCompanion::GetOffscreenCalloutText(float DistanceToRover, float PlayerTempC) const
{
	if (GrowthStage == ERabbitGrowthStage::NotFound)
	{
		return FText::FromString(TEXT("月球车方向"));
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

void AMoonRabbitCompanion::RefreshAppearanceForStage()
{
	// 不同成长阶段真实改变体型、兔耳比例与服饰配色！
	float ScaleMul = 0.65f;
	FLinearColor OutfitColor(0.95f, 0.85f, 0.72f, 1.0f); // 幼兔期：旧毯子暖米色小披风

	switch (GrowthStage)
	{
	case ERabbitGrowthStage::NotFound:
	case ERabbitGrowthStage::BabyRabbit:
		ScaleMul = 0.62f;
		OutfitColor = FLinearColor(0.96f, 0.84f, 0.68f, 1.0f);
		break;
	case ERabbitGrowthStage::GrowingRabbit:
		ScaleMul = 0.86f;
		OutfitColor = FLinearColor(0.56f, 0.76f, 0.98f, 1.0f); // 成长期：迷你月兔宇航服天蓝色
		break;
	case ERabbitGrowthStage::MaidenRabbit:
		ScaleMul = 1.12f;
		OutfitColor = FLinearColor(0.76f, 0.48f, 0.92f, 1.0f); // 少女期：典雅月都淡紫礼裙（致敬铃仙/月兔）
		break;
	}

	BodyMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 36.0f * ScaleMul));
	BodyMesh->SetRelativeScale3D(FVector(0.38f * ScaleMul, 0.38f * ScaleMul, 0.72f * ScaleMul));

	HeadMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 84.0f * ScaleMul));
	HeadMesh->SetRelativeScale3D(FVector(0.46f * ScaleMul, 0.46f * ScaleMul, 0.46f * ScaleMul));

	// 幼兔期耳朵相对脑袋特别长，非常软萌
	const float EarLen = (GrowthStage == ERabbitGrowthStage::BabyRabbit || GrowthStage == ERabbitGrowthStage::NotFound) ? 1.35f : 1.05f;
	LeftEarMesh->SetRelativeLocation(FVector(0.0f, -22.0f, 52.0f));
	LeftEarMesh->SetRelativeScale3D(FVector(0.24f, 0.24f, EarLen));

	RightEarMesh->SetRelativeLocation(FVector(0.0f, 22.0f, 52.0f));
	RightEarMesh->SetRelativeScale3D(FVector(0.24f, 0.24f, EarLen));

	RibbonMesh->SetRelativeLocation(FVector(24.0f, 0.0f, 36.0f));
	RibbonMesh->SetRelativeScale3D(FVector(0.18f, 0.55f, 0.24f));
	RibbonMesh->SetVisibility(GrowthStage != ERabbitGrowthStage::NotFound);

	if (BodyMatInst)
	{
		BodyMatInst->SetVectorParameterValue(TEXT("Color"), OutfitColor);
	}
}
