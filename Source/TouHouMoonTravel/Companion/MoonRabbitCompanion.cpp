// Copyright TouHou MoonTravel. All Rights Reserved.

#include "Companion/MoonRabbitCompanion.h"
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

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereFinder(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MatFinder(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyMesh"));
	BodyMesh->SetupAttachment(RootScene);
	BodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (CylFinder.Succeeded()) BodyMesh->SetStaticMesh(CylFinder.Object);
	if (MatFinder.Succeeded()) BodyMesh->SetMaterial(0, MatFinder.Object);

	HeadMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HeadMesh"));
	HeadMesh->SetupAttachment(RootScene);
	HeadMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (SphereFinder.Succeeded()) HeadMesh->SetStaticMesh(SphereFinder.Object);
	if (MatFinder.Succeeded()) HeadMesh->SetMaterial(0, MatFinder.Object);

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

	// 可切换的东方风味头饰
	AccessoryMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("AccessoryMesh"));
	AccessoryMesh->SetupAttachment(HeadMesh);
	AccessoryMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (CubeFinder.Succeeded()) AccessoryMesh->SetStaticMesh(CubeFinder.Object);
	if (MatFinder.Succeeded()) AccessoryMesh->SetMaterial(0, MatFinder.Object);

	// 盖上的暖绒毛毯模型（盖毯子时出现！）
	BlanketMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BlanketMesh"));
	BlanketMesh->SetupAttachment(RootScene);
	BlanketMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (CubeFinder.Succeeded()) BlanketMesh->SetStaticMesh(CubeFinder.Object);
	if (MatFinder.Succeeded()) BlanketMesh->SetMaterial(0, MatFinder.Object);

	SoftAuraLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("SoftAuraLight"));
	SoftAuraLight->SetupAttachment(RootScene);
	SoftAuraLight->SetRelativeLocation(FVector(0.0f, 0.0f, 90.0f));
	SoftAuraLight->SetLightColor(FLinearColor(1.0f, 0.85f, 0.92f));
	SoftAuraLight->SetIntensity(4500.0f);
	SoftAuraLight->SetAttenuationRadius(480.0f);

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

	if (bStayingInRover || GrowthStage == ERabbitGrowthStage::BabyRabbit)
	{
		if (ALunarRover* Rover = Sub->GetRover())
		{
			FVector TargetLoc = Rover->GetPassengerSeatWorldLocation();
			TargetLoc.Z += bIsSleepy ? (FMath::Sin(HopAnimTime * 1.4f) * 2.0f) : (FMath::Sin(HopAnimTime * 3.2f) * 4.0f);
			SetActorLocation(TargetLoc);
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

	// 打瞌睡时脑袋轻点、耳朵垂软；清醒时耳朵元气轻晃
	if (bIsSleepy || bBlanketTucked)
	{
		const float Nod = FMath::Sin(HopAnimTime * 1.5f) * 8.0f;
		HeadMesh->SetRelativeRotation(FRotator(16.0f + Nod, 0.0f, 0.0f));
		LeftEarMesh->SetRelativeRotation(FRotator(25.0f, 0.0f, -26.0f));
		RightEarMesh->SetRelativeRotation(FRotator(25.0f, 0.0f, 26.0f));
	}
	else
	{
		HeadMesh->SetRelativeRotation(FRotator::ZeroRotator);
		const float EarWave = FMath::Sin(HopAnimTime * 2.8f) * 6.0f;
		LeftEarMesh->SetRelativeRotation(FRotator(EarWave, 0.0f, -12.0f));
		RightEarMesh->SetRelativeRotation(FRotator(-EarWave, 0.0f, 12.0f));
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
	BlanketMesh->SetVisibility(true);
	AffectionPoints += 10;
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

FText AMoonRabbitCompanion::GetOffscreenCalloutText(float DistanceToRover, float PlayerTempC) const
{
	if (GrowthStage == ERabbitGrowthStage::NotFound)
	{
		return FText::FromString(TEXT("月球车方向（按 [H] 闪灯）"));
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
	const TArray<FHeightMarkRecord>& InMarks, EPlayerMoodTag LastMood)
{
	GrowthStage = InStage;
	AffectionPoints = InAffection;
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

	BodyMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 36.0f * ScaleMul));
	BodyMesh->SetRelativeScale3D(FVector(0.38f * ScaleMul, 0.38f * ScaleMul, 0.72f * ScaleMul));

	HeadMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 84.0f * ScaleMul));
	HeadMesh->SetRelativeScale3D(FVector(0.46f * ScaleMul, 0.46f * ScaleMul, 0.46f * ScaleMul));

	BlanketMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 32.0f * ScaleMul));
	BlanketMesh->SetRelativeScale3D(FVector(0.52f * ScaleMul, 0.52f * ScaleMul, 0.56f * ScaleMul));

	const float EarLen = (GrowthStage == ERabbitGrowthStage::BabyRabbit || GrowthStage == ERabbitGrowthStage::NotFound) ? 1.35f : 1.05f;
	LeftEarMesh->SetRelativeLocation(FVector(0.0f, -22.0f, 52.0f));
	LeftEarMesh->SetRelativeScale3D(FVector(0.24f, 0.24f, EarLen));

	RightEarMesh->SetRelativeLocation(FVector(0.0f, 22.0f, 52.0f));
	RightEarMesh->SetRelativeScale3D(FVector(0.24f, 0.24f, EarLen));

	if (BodyMatInst)
	{
		BodyMatInst->SetVectorParameterValue(TEXT("Color"), OutfitColor);
	}
	RefreshAccessoryVisual();
}

void AMoonRabbitCompanion::RefreshAccessoryVisual()
{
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
		AccessoryMesh->SetRelativeLocation(FVector(24.0f, 0.0f, 38.0f));
		AccessoryMesh->SetRelativeScale3D(FVector(0.18f, 0.62f, 0.24f));
		break;
	case ERabbitAccessory::MarisaStarClip:
		AccColor = FLinearColor(1.0f, 0.86f, 0.22f, 1.0f);
		AccessoryMesh->SetRelativeLocation(FVector(20.0f, 28.0f, 32.0f));
		AccessoryMesh->SetRelativeScale3D(FVector(0.26f, 0.26f, 0.26f));
		break;
	case ERabbitAccessory::ReisenEarpiece:
		AccColor = FLinearColor(0.76f, 0.44f, 0.98f, 1.0f);
		AccessoryMesh->SetRelativeLocation(FVector(10.0f, -34.0f, 44.0f));
		AccessoryMesh->SetRelativeScale3D(FVector(0.20f, 0.20f, 0.42f));
		break;
	case ERabbitAccessory::HecatiaCrown:
		AccColor = FLinearColor(0.28f, 0.72f, 0.98f, 1.0f);
		AccessoryMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 52.0f));
		AccessoryMesh->SetRelativeScale3D(FVector(0.46f, 0.46f, 0.22f));
		break;
	default:
		break;
	}

	if (AccessoryMatInst)
	{
		AccessoryMatInst->SetVectorParameterValue(TEXT("Color"), AccColor);
	}
}
