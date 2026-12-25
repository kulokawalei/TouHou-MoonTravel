// Copyright TouHou MoonTravel. All Rights Reserved.

#include "Systems/TerminatorSubsystem.h"
#include "Systems/MoonTravelSaveGame.h"
#include "Systems/MoonAudioManager.h"
#include "Vehicle/LunarRover.h"
#include "Companion/MoonRabbitCompanion.h"
#include "Player/MoonTravelCharacter.h"
#include "World/HomeDomeBase.h"
#include "World/RoadFacility.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "TouHouMoonTravel.h"

const FString UTerminatorSubsystem::SaveSlotName = TEXT("TouHouMoonTravel_MainSlot");

void UTerminatorSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	CurrentCycle = 1;
	TerminatorMoveSpeed = (MoonDayDurationSeconds > 1.0f) ? (LoopLength / MoonDayDurationSeconds) : 50.0f;
	// 开局先停留在标题开始场景，暂停晨昏线移动，玩家点击【新游戏/继续游戏】后再开始流逝！
	bPauseTerminatorMotion = true;
	bPendingDepartureChoice = false;
	TerminatorCenterX = 480.0f;

	AddJournalEntry(
		FText::FromString(TEXT("启程 · 追逐流动的月球日晨昏线")),
		FText::FromString(TEXT("月球一天漫长而寂静，我们追着每圈 12 分钟的晨昏线宜居带缓缓东行。车子还没装恒温护盾，正好趁宜居带掠过时收集废品、把家建起来！"))
	);
}

void UTerminatorSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (bPauseTerminatorMotion || LoopLength <= KINDA_SMALL_NUMBER)
	{
		return;
	}

	TerminatorMoveSpeed = (MoonDayDurationSeconds > 1.0f) ? (LoopLength / MoonDayDurationSeconds) : 50.0f;

	// 晨昏线始终自主匀速沿 +X 环月推进（每 12 分钟绕月球正好 1 整天！）
	TerminatorCenterX += TerminatorMoveSpeed * DeltaTime;
	if (TerminatorCenterX >= LoopLength)
	{
		TerminatorCenterX = FMath::Fmod(TerminatorCenterX, LoopLength);
	}
}

TStatId UTerminatorSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UTerminatorSubsystem, STATGROUP_Tickables);
}

void UTerminatorSubsystem::RegisterRover(ALunarRover* InRover)
{
	RegisteredRover = InRover;
}

void UTerminatorSubsystem::RegisterCompanion(AMoonRabbitCompanion* InCompanion)
{
	RegisteredCompanion = InCompanion;
}

void UTerminatorSubsystem::RegisterHomeDome(AHomeDomeBase* InHomeDome)
{
	RegisteredHomeDome = InHomeDome;
}

void UTerminatorSubsystem::RegisterFacility(ARoadFacility* InFacility)
{
	if (InFacility && !RegisteredFacilities.Contains(InFacility))
	{
		RegisteredFacilities.Add(InFacility);
	}
}

void UTerminatorSubsystem::UnregisterFacility(ARoadFacility* InFacility)
{
	RegisteredFacilities.Remove(InFacility);
}

float UTerminatorSubsystem::GetWrappedSignedDeltaX(float TargetX, float OriginX) const
{
	if (LoopLength <= KINDA_SMALL_NUMBER)
	{
		return TargetX - OriginX;
	}
	float Diff = FMath::Fmod(TargetX - OriginX, LoopLength);
	if (Diff > LoopLength * 0.5f)
	{
		Diff -= LoopLength;
	}
	else if (Diff < -LoopLength * 0.5f)
	{
		Diff += LoopLength;
	}
	return Diff;
}

bool UTerminatorSubsystem::IsInsideHabitableBand(float WorldX) const
{
	return FMath::Abs(GetWrappedSignedDeltaX(WorldX, TerminatorCenterX)) <= TerminatorSafeHalfWidthX;
}

void UTerminatorSubsystem::SetTerminatorCenter(float NewCenterX)
{
	if (LoopLength > KINDA_SMALL_NUMBER)
	{
		TerminatorCenterX = FMath::Fmod(NewCenterX, LoopLength);
		if (TerminatorCenterX < 0.0f)
		{
			TerminatorCenterX += LoopLength;
		}
	}
}

void UTerminatorSubsystem::CompleteMoonCycle()
{
	const int32 JustCompletedCycle = CurrentCycle;
	CurrentCycle++;
	UE_LOG(LogMoonTravel, Log, TEXT("完成第 %d 圈环月旅行！当前进入第 %d 圈。"), JustCompletedCycle, CurrentCycle);

	if (UMoonAudioSubsystem* Audio = GetWorld()->GetSubsystem<UMoonAudioSubsystem>())
	{
		Audio->PlayCycleCompleteFanfare();
	}

	for (int32 i = RegisteredFacilities.Num() - 1; i >= 0; --i)
	{
		if (ARoadFacility* Facility = RegisteredFacilities[i].Get())
		{
			Facility->OnNewCyclePassed(CurrentCycle);
		}
		else
		{
			RegisteredFacilities.RemoveAt(i);
		}
	}

	if (AMoonRabbitCompanion* Companion = RegisteredCompanion.Get())
	{
		Companion->OnCycleCompleted(CurrentCycle);
		// 捡到小月兔并跑完一圈回家后，下次准备再次出门前弹出【留家 vs 随行】抉择！
		if (Companion->GrowthStage != ERabbitGrowthStage::NotFound)
		{
			bPendingDepartureChoice = true;
		}
	}

	if (AHomeDomeBase* Dome = RegisteredHomeDome.Get())
	{
		Dome->OnNewCycleHomeRefresh(CurrentCycle);
	}

	GenerateCycleJournalEntry(JustCompletedCycle);
	OnCycleCompleted.Broadcast(CurrentCycle);

	if (!TryAdvanceReisenStory(false))
	{
		const int32 RelayCount = CountFacilitiesOfType(EFacilityType::RadioRelay);
		if (RelayCount > 0 && CurrentCycle % 2 == 1)
		{
			BroadcastRadioMessage(
				FText::FromString(TEXT("【秘封俱乐部 · 宇佐见莲子】")),
				FText::FromString(TEXT("梅莉透过境界看见月球晨昏线上又多了你们亮起的灯塔和发光花坛——这大概是全太阳系最温柔的公路啦！"))
			);
		}
		else if (CurrentCycle % 2 == 0)
		{
			BroadcastRadioMessage(
				FText::FromString(TEXT("【玉兔团子摊 · 铃瑚】")),
				FText::FromString(TEXT("欢迎跑完一圈回家！下圈路过玉兔捣药场遗迹记得来摊位逛逛，我进了一批新的东方发饰和特大号桂花团子哦~"))
			);
		}
	}

	if (AMoonTravelCharacter* Player = Cast<AMoonTravelCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)))
	{
		SaveJourneyToDisk(Player);
	}
}

bool UTerminatorSubsystem::TryAdvanceReisenStory(bool bForceByRelay)
{
	const int32 RelayCount = CountFacilitiesOfType(EFacilityType::RadioRelay);
	const bool bCanTriggerNext = bForceByRelay || (CurrentCycle >= ReisenStoryProgress + 2) || (RelayCount > ReisenStoryProgress);
	if (!bCanTriggerNext || ReisenStoryProgress >= 5)
	{
		return false;
	}

	ReisenStoryProgress++;
	switch (ReisenStoryProgress)
	{
	case 1:
		BroadcastRadioMessage(
			FText::FromString(TEXT("【月兔电波 1/5 · 铃仙】")),
			FText::FromString(TEXT("喂喂，听得到吗？我从地球的永远亭测到了月面的温暖兔耳波动…你捡到了一只掉队的小同族？太好了，请替我抱抱她！"))
		);
		break;
	case 2:
		BroadcastRadioMessage(
			FText::FromString(TEXT("【月兔电波 2/5 · 铃仙】")),
			FText::FromString(TEXT("月之都以前教我们不能有私情、只能服从捣药…小家伙偶尔做噩梦的话，多摸摸她的长耳朵、给她盖好毛毯，很快就会安心下来的。"))
		);
		break;
	case 3:
		BroadcastRadioMessage(
			FText::FromString(TEXT("【月兔电波 3/5 · 铃仙（给小月兔的话）】")),
			FText::FromString(TEXT("小妹妹，如果你正趴在收音机旁听着——喜欢上某个人、想要拥有一个温暖的小家，才不是什么‘秽’或错事哦。前辈我在地面也很幸福呢！"))
		);
		if (AMoonRabbitCompanion* Rabbit = RegisteredCompanion.Get())
		{
			if (Rabbit->GrowthStage != ERabbitGrowthStage::NotFound)
			{
				Rabbit->AffectionPoints += 12;
				Rabbit->SayBubble(FText::FromString(TEXT("铃仙前辈的声音好温柔…我再也不怕自己是‘不听话的月兔’啦！因为我有你呀！")), 8.5f);
			}
		}
		break;
	case 4:
		BroadcastRadioMessage(
			FText::FromString(TEXT("【月兔电波 4/5 · 八意永琳 & 辉夜】")),
			FText::FromString(TEXT("铃仙一直夸你们把荒凉的月球变成了温暖的家呢。这封顺着月光传来的竹简里写着新的睡前故事，晚上露营时读给孩子听吧。"))
		);
		BambooStoriesUnlocked = FMath::Min(5, BambooStoriesUnlocked + 1);
		break;
	case 5:
		BroadcastRadioMessage(
			FText::FromString(TEXT("【月兔电波 5/5 · 永远亭全家福祝福】")),
			FText::FromString(TEXT("铃仙：“今天永远亭也在赏月哦！我们抬头看着你们所在的晨昏线——不论何时，只要地球还在天上挂着，我们就一直在为你们加油！”"))
		);
		BambooStoriesUnlocked = FMath::Min(5, BambooStoriesUnlocked + 1);
		break;
	}
	return true;
}

void UTerminatorSubsystem::GenerateCycleJournalEntry(int32 CompletedCycle)
{
	const int32 FacCount = RegisteredFacilities.Num();
	const int32 HomeLv = RegisteredHomeDome.IsValid() ? RegisteredHomeDome->HomeLevel : 0;
	const AMoonRabbitCompanion* Rabbit = RegisteredCompanion.Get();

	FString Body;
	if (!Rabbit || Rabbit->GrowthStage == ERabbitGrowthStage::NotFound)
	{
		Body = FString::Printf(TEXT("追着不断移动的晨昏线完成了第 %d 圈环月之旅，沿途已留下 %d 座永久设施，家园目前 Lv.%d。"),
			CompletedCycle, FacCount, HomeLv);
	}
	else
	{
		const ERabbitPersonalityBias Bias = Rabbit->GetPersonalityBias();
		if (Bias == ERabbitPersonalityBias::GentleListener)
		{
			Body = FString::Printf(TEXT("和%s一起追着晨昏线绕完第 %d 圈回家啦！她现在长到了 %.1f cm，总爱靠在副驾轻声听我聊地球上的事。"),
				*Rabbit->RabbitName.ToString(), CompletedCycle, Rabbit->HeightCm);
		}
		else if (Bias == ERabbitPersonalityBias::EnergeticTinker)
		{
			Body = FString::Printf(TEXT("第 %d 圈大丰收！%s（身高 %.1f cm）干劲满满，和我一起在宜居带里建了 %d 座设施，家园已达 Lv.%d 啦！"),
				CompletedCycle, *Rabbit->RabbitName.ToString(), Rabbit->HeightCm, FacCount, HomeLv);
		}
		else
		{
			Body = FString::Printf(TEXT("第 %d 圈平安归家。听着东方八音盒磁带，%s（%.1f cm）安静陪我追过整圈光影与 %d 座路侧灯塔，什么都不用说也很治愈。"),
				CompletedCycle, *Rabbit->RabbitName.ToString(), Rabbit->HeightCm, FacCount);
		}
	}

	AddJournalEntry(
		FText::FromString(FString::Printf(TEXT("第 %d 圈归途手账"), CompletedCycle)),
		FText::FromString(Body)
	);
}

void UTerminatorSubsystem::AddJournalEntry(const FText& Title, const FText& Content)
{
	FJournalEntry Entry;
	Entry.CycleNumber = CurrentCycle;
	Entry.Title = Title;
	Entry.Content = Content;
	JournalEntries.Insert(Entry, 0);
	if (JournalEntries.Num() > 40)
	{
		JournalEntries.SetNum(40);
	}
}

float UTerminatorSubsystem::EvaluateTemperatureAtLocation(const FVector& WorldLocation, bool& bOutProtected, FString& OutProtectionSource) const
{
	bOutProtected = false;
	OutProtectionSource.Empty();

	// 1. 家园恒温穹顶（起点/终点 X=0 与 LoopLength 附近）
	if (const AHomeDomeBase* Dome = RegisteredHomeDome.Get())
	{
		const float DistToHomeStart = FVector::Dist2D(WorldLocation, Dome->GetActorLocation());
		const float DistToHomeEnd = FVector::Dist2D(WorldLocation, FVector(LoopLength, Dome->GetActorLocation().Y, 0.0f));
		if (DistToHomeStart <= Dome->GetSafeRadius() || DistToHomeEnd <= Dome->GetSafeRadius())
		{
			bOutProtected = true;
			OutProtectionSource = TEXT("家园恒温穹顶");
			return ComfortableTempC;
		}
	}

	// 2. 月球车温度带（初始不提供温度带！需家园 Lv.1 解锁车载恒温罩后才生效）
	if (const ALunarRover* Rover = RegisteredRover.Get())
	{
		if (Rover->HasThermalField())
		{
			const float DistToRover = FVector::Dist2D(WorldLocation, Rover->GetActorLocation());
			if (DistToRover <= Rover->GetThermalFieldRadius())
			{
				bOutProtected = true;
				OutProtectionSource = TEXT("车载恒温带");
				return ComfortableTempC;
			}
		}
	}

	// 3. 玩家沿途建造的“暖阳恒温灯塔 / 月见草恒温花坛”
	for (const TWeakObjectPtr<ARoadFacility>& WeakFac : RegisteredFacilities)
	{
		if (const ARoadFacility* Fac = WeakFac.Get())
		{
			if (Fac->FacilityType == EFacilityType::ThermalBeacon || Fac->FacilityType == EFacilityType::GlowFlowerBed)
			{
				const float EffectiveRad = (Fac->FacilityType == EFacilityType::ThermalBeacon) ? Fac->EffectRadius : 340.0f;
				if (FVector::Dist2D(WorldLocation, Fac->GetActorLocation()) <= EffectiveRad)
				{
					bOutProtected = true;
					OutProtectionSource = (Fac->FacilityType == EFacilityType::ThermalBeacon) ? TEXT("暖阳恒温灯塔") : TEXT("月见草恒温花坛");
					return ComfortableTempC + 2.0f;
				}
			}
		}
	}

	// 4. 移动中的晨昏线宜居带判定：
	//    只要 X 处于宜居带内，无论 Y 上下走到地图白线的哪个位置，都是 22°C 舒适温度，可随意走动！
	const float DeltaX = GetWrappedSignedDeltaX(WorldLocation.X, TerminatorCenterX);
	if (FMath::Abs(DeltaX) <= TerminatorSafeHalfWidthX)
	{
		bOutProtected = true;
		OutProtectionSource = TEXT("晨昏线宜居带");
		return ComfortableTempC;
	}

	// 5. 超出移动晨昏线：前方白昼升温至 +120°C，后方黑夜骤降至 -180°C
	const float ExcessX = FMath::Abs(DeltaX) - TerminatorSafeHalfWidthX;
	const float AlphaX = FMath::Clamp(ExcessX / 2600.0f, 0.0f, 1.0f);
	if (DeltaX > 0.0f)
	{
		return FMath::Lerp(ComfortableTempC, DayExtremeTempC, AlphaX);
	}
	return FMath::Lerp(ComfortableTempC, NightExtremeTempC, AlphaX);
}

bool UTerminatorSubsystem::IsLocationAtHome(const FVector& WorldLocation) const
{
	if (const AHomeDomeBase* Dome = RegisteredHomeDome.Get())
	{
		const float DistStart = FVector::Dist2D(WorldLocation, Dome->GetActorLocation());
		const float DistEnd = FVector::Dist2D(WorldLocation, FVector(LoopLength, Dome->GetActorLocation().Y, 0.0f));
		return (DistStart <= Dome->GetSafeRadius() + 260.0f) || (DistEnd <= Dome->GetSafeRadius() + 260.0f);
	}
	return WorldLocation.X <= 1200.0f;
}

FText UTerminatorSubsystem::SkipRemainingLoopAtTerminatorSpeed(AMoonTravelCharacter* Player)
{
	ALunarRover* Rover = RegisteredRover.Get();
	if (!Rover || !Player) return FText::GetEmpty();

	const float CurrentX = Rover->GetActorLocation().X;
	const float RemainingDist = FMath::Max(0.0f, LoopLength - CurrentX);
	const float SyncSpeed = FMath::Max(1.0f, TerminatorMoveSpeed);
	const float SkippedSeconds = RemainingDist / SyncSpeed;

	FString RabbitOutcome;
	if (AMoonRabbitCompanion* Rabbit = RegisteredCompanion.Get())
	{
		if (Rabbit->GrowthStage != ERabbitGrowthStage::NotFound && Rabbit->bStayingAtHome)
		{
			const float MoodLost = Rabbit->ApplyAwayTimeMoodDecay(SkippedSeconds);
			RabbitOutcome = FString::Printf(TEXT(" 独自在家的女儿等太久，心情下降了 %.0f 点（现 %.0f%%），快回屋抱抱她吧！"),
				MoodLost, Rabbit->MoodPercent);
		}
		else if (Rabbit->GrowthStage != ERabbitGrowthStage::NotFound)
		{
			Rabbit->AddQuietCompanyTime(SkippedSeconds * 0.25f);
			RabbitOutcome = TEXT(" 小月兔乖乖蜷在副驾陪你听八音盒，一起随晨昏线平安晃回了家园！");
		}
	}

	const FVector HomeParkLoc(820.0f, 0.0f, 0.0f);
	Rover->SetActorLocation(HomeParkLoc);
	Rover->SetDriveMode(EVehicleDriveMode::Stopped);
	Rover->Refuel(100.0f);
	SetTerminatorCenter(480.0f);

	if (Player->bInRover) Player->ToggleEnterExitRover();
	Player->SetActorLocation(FVector(180.0f, -210.0f, 100.0f));
	Player->SuitComfortPercent = 100.0f;

	CompleteMoonCycle();

	const int32 Mins = FMath::FloorToInt(SkippedSeconds / 60.0f);
	const int32 Secs = FMath::FloorToInt(FMath::Fmod(SkippedSeconds, 60.0f));
	return FText::FromString(FString::Printf(
		TEXT("已跳过慢速随线跑圈 %d分%02d秒（剩余 %.0fm），平安回到家园并加满燃料！%s"),
		Mins, Secs, RemainingDist / 100.0f, *RabbitOutcome));
}

bool UTerminatorSubsystem::HasExistingSaveGame(FString& OutSummaryText) const
{
	if (!UGameplayStatics::DoesSaveGameExist(SaveSlotName, 0))
	{
		OutSummaryText = TEXT("暂无本地存档");
		return false;
	}
	if (UMoonTravelSaveGame* SaveObj = Cast<UMoonTravelSaveGame>(UGameplayStatics::LoadGameFromSlot(SaveSlotName, 0)))
	{
		const FString StageStr = MoonTravelText::GetGrowthStageDisplayName(SaveObj->RabbitStage).ToString();
		OutSummaryText = FString::Printf(TEXT("月球第 %d 日 | 家园 Lv.%d | 设施 %d 座 | %s"),
			SaveObj->CurrentCycle, SaveObj->HomeLevel, SaveObj->SavedFacilities.Num(), *StageStr);
		return true;
	}
	OutSummaryText = TEXT("本地存档可用");
	return true;
}

void UTerminatorSubsystem::StartFreshNewGame(AMoonTravelCharacter* Player)
{
	ResetSaveSlot();

	CurrentCycle = 1;
	TerminatorCenterX = 480.0f;
	bPauseTerminatorMotion = false;
	bPendingDepartureChoice = false;
	LastRecordedMood = EPlayerMoodTag::None;
	BambooStoriesUnlocked = 1;
	ReisenStoryProgress = 0;
	bMetSecretSealingClub = false;
	RadioArchive.Empty();
	JournalEntries.Empty();
	AddJournalEntry(
		FText::FromString(TEXT("启程 · 从月面家园出发")),
		FText::FromString(TEXT("今天整理好行囊，从家园穹顶启程追逐流动的晨昏线！车里还没装恒温保护带，得规划好燃料与收集节奏。"))
	);

	for (int32 i = RegisteredFacilities.Num() - 1; i >= 0; --i)
	{
		if (ARoadFacility* Fac = RegisteredFacilities[i].Get()) Fac->Destroy();
	}
	RegisteredFacilities.Empty();

	if (AHomeDomeBase* Dome = RegisteredHomeDome.Get()) Dome->ApplyLoadedHomeLevel(0);

	if (ALunarRover* Rover = RegisteredRover.Get())
	{
		Rover->SetActorLocation(FVector(820.0f, 0.0f, 0.0f));
		Rover->SetDriveMode(EVehicleDriveMode::Stopped);
		Rover->FuelPercent = 100.0f;
		Rover->bHasThermalField = false;
		Rover->ThermalFieldRadius = 0.0f;
		Rover->bHasTeruTeruCharm = false;
		Rover->bHasMiniBroomCharm = false;
		Rover->bHasWindChimeCharm = false;
		Rover->bHasLivingTrailer = false;
		Rover->bHasGreenhouseTrailer = false;
		Rover->UnlockedTapeCount = 5;
		Rover->CurrentTapeIndex = 0;
		Rover->RefreshCharmsAndThermalVisual();
	}

	if (AMoonRabbitCompanion* Rabbit = RegisteredCompanion.Get())
	{
		Rabbit->ResetToWildNotFound(FVector(2550.0f, 520.0f, 0.0f));
	}

	if (Player)
	{
		if (Player->bInRover) Player->ToggleEnterExitRover();
		Player->Inventory = FMoonInventory();
		Player->PolaroidAlbum.Empty();
		Player->SuitComfortPercent = 100.0f;
		Player->SetActorLocation(FVector(180.0f, -210.0f, 100.0f));
		Player->CloseMenuMode();
		Player->ShowNotice(FText::FromString(TEXT("新旅程开始！你正站在月面家园穹顶前，走去门口的月球车按 [E] 上车出发吧~")), 8.5f);
	}
}

FString UTerminatorSubsystem::GetMoonDayClockText() const
{
	const float Progress = GetLoopProgress(TerminatorCenterX);
	const int32 TotalMinutes = FMath::FloorToInt(Progress * 24.0f * 60.0f) % (24 * 60);
	const int32 Hours = TotalMinutes / 60;
	const int32 Mins = TotalMinutes % 60;
	return FString::Printf(TEXT("%02d:%02d"), Hours, Mins);
}

float UTerminatorSubsystem::GetRemainingSecondsBeforeNight(float WorldX) const
{
	const float DeltaX = GetWrappedSignedDeltaX(WorldX, TerminatorCenterX);
	const float DistToNightEdge = DeltaX + TerminatorSafeHalfWidthX; // >0 表示还在黑夜线前方
	if (TerminatorMoveSpeed <= KINDA_SMALL_NUMBER)
	{
		return 999.0f;
	}
	return DistToNightEdge / TerminatorMoveSpeed;
}

EMoonLoopSegment UTerminatorSubsystem::GetSegmentAtX(float WorldX) const
{
	const float Progress = GetLoopProgress(WorldX);
	if (Progress < 0.20f) return EMoonLoopSegment::QuietSeaPort;
	if (Progress < 0.42f) return EMoonLoopSegment::JadeRabbitRuins;
	if (Progress < 0.65f) return EMoonLoopSegment::GapDriftScrapyard;
	if (Progress < 0.84f) return EMoonLoopSegment::RainbowBayCliff;
	return EMoonLoopSegment::FrostyHomewardRoad;
}

float UTerminatorSubsystem::GetLoopProgress(float WorldX) const
{
	if (LoopLength <= KINDA_SMALL_NUMBER) return 0.0f;
	float Wrapped = FMath::Fmod(WorldX, LoopLength);
	if (Wrapped < 0.0f) Wrapped += LoopLength;
	return FMath::Clamp(Wrapped / LoopLength, 0.0f, 1.0f);
}

int32 UTerminatorSubsystem::CountFacilitiesOfType(EFacilityType Type) const
{
	int32 Count = 0;
	for (const TWeakObjectPtr<ARoadFacility>& WeakFac : RegisteredFacilities)
	{
		if (const ARoadFacility* Fac = WeakFac.Get())
		{
			if (Fac->FacilityType == Type) Count++;
		}
	}
	return Count;
}

void UTerminatorSubsystem::BroadcastRadioMessage(const FText& SenderName, const FText& MessageText)
{
	FRadioArchiveEntry Archive;
	Archive.CycleNumber = CurrentCycle;
	Archive.Sender = SenderName;
	Archive.Message = MessageText;
	RadioArchive.Insert(Archive, 0);
	if (RadioArchive.Num() > 40) RadioArchive.SetNum(40);
	OnRadioBroadcastReceived.Broadcast(SenderName, MessageText);
}

bool UTerminatorSubsystem::SaveJourneyToDisk(AMoonTravelCharacter* Player)
{
	UMoonTravelSaveGame* SaveObj = Cast<UMoonTravelSaveGame>(UGameplayStatics::CreateSaveGameObject(UMoonTravelSaveGame::StaticClass()));
	if (!SaveObj) return false;

	SaveObj->CurrentCycle = CurrentCycle;
	SaveObj->LastRecordedMood = LastRecordedMood;
	SaveObj->BambooStoriesUnlocked = BambooStoriesUnlocked;
	SaveObj->ReisenStoryProgress = ReisenStoryProgress;
	SaveObj->bMetSecretSealingClub = bMetSecretSealingClub;
	SaveObj->JournalEntries = JournalEntries;
	SaveObj->RadioArchive = RadioArchive;

	if (ALunarRover* Rover = RegisteredRover.Get())
	{
		SaveObj->RoverWorldX = Rover->GetActorLocation().X;
		SaveObj->RoverFuel = Rover->FuelPercent;
		SaveObj->RoverThermalRadius = Rover->HasThermalField() ? Rover->ThermalFieldRadius : 0.0f;
		SaveObj->CurrentTapeIndex = Rover->CurrentTapeIndex;
		SaveObj->UnlockedTapeCount = Rover->UnlockedTapeCount;
		SaveObj->bHasTeruTeruCharm = Rover->bHasTeruTeruCharm;
		SaveObj->bHasMiniBroomCharm = Rover->bHasMiniBroomCharm;
		SaveObj->bHasWindChimeCharm = Rover->bHasWindChimeCharm;
		SaveObj->bHasLivingTrailer = Rover->bHasLivingTrailer;
		SaveObj->bHasGreenhouseTrailer = Rover->bHasGreenhouseTrailer;
	}

	if (AHomeDomeBase* Dome = RegisteredHomeDome.Get())
	{
		SaveObj->HomeLevel = Dome->HomeLevel;
	}

	if (Player)
	{
		SaveObj->Inventory = Player->Inventory;
		SaveObj->PolaroidAlbum = Player->PolaroidAlbum;
	}

	if (AMoonRabbitCompanion* Rabbit = RegisteredCompanion.Get())
	{
		SaveObj->RabbitStage = Rabbit->GrowthStage;
		SaveObj->RabbitAffection = Rabbit->AffectionPoints;
		SaveObj->RabbitMoodPercent = Rabbit->MoodPercent;
		SaveObj->bRabbitStayingAtHome = Rabbit->bStayingAtHome;
		SaveObj->bPendingDepartureChoice = bPendingDepartureChoice;
		SaveObj->RabbitHeightCm = Rabbit->HeightCm;
		SaveObj->TalkCareScore = Rabbit->TalkCareScore;
		SaveObj->CoopExploreScore = Rabbit->CoopExploreScore;
		SaveObj->QuietCompanyScore = Rabbit->QuietCompanyScore;
		SaveObj->EquippedAccessory = Rabbit->EquippedAccessory;
		SaveObj->UnlockedAccessories = Rabbit->UnlockedAccessories;
		SaveObj->HeightMarks = Rabbit->HeightMarks;
	}

	SaveObj->SavedFacilities.Empty();
	for (const TWeakObjectPtr<ARoadFacility>& WeakFac : RegisteredFacilities)
	{
		if (const ARoadFacility* Fac = WeakFac.Get())
		{
			SaveObj->SavedFacilities.Add(Fac->ExportSaveData());
		}
	}

	return UGameplayStatics::SaveGameToSlot(SaveObj, SaveSlotName, 0);
}

bool UTerminatorSubsystem::LoadJourneyFromDisk(AMoonTravelCharacter* Player)
{
	if (!UGameplayStatics::DoesSaveGameExist(SaveSlotName, 0)) return false;

	UMoonTravelSaveGame* SaveObj = Cast<UMoonTravelSaveGame>(UGameplayStatics::LoadGameFromSlot(SaveSlotName, 0));
	if (!SaveObj) return false;

	CurrentCycle = FMath::Max(1, SaveObj->CurrentCycle);
	LastRecordedMood = SaveObj->LastRecordedMood;
	BambooStoriesUnlocked = FMath::Max(1, SaveObj->BambooStoriesUnlocked);
	ReisenStoryProgress = SaveObj->ReisenStoryProgress;
	bMetSecretSealingClub = SaveObj->bMetSecretSealingClub;
	if (SaveObj->JournalEntries.Num() > 0) JournalEntries = SaveObj->JournalEntries;
	RadioArchive = SaveObj->RadioArchive;

	if (ALunarRover* Rover = RegisteredRover.Get())
	{
		Rover->SetActorLocation(FVector(FMath::Clamp(SaveObj->RoverWorldX, 0.0f, LoopLength - 200.0f), 0.0f, 0.0f));
		Rover->FuelPercent = SaveObj->RoverFuel;
		if (SaveObj->HomeLevel >= 1 && SaveObj->RoverThermalRadius > 10.0f)
		{
			Rover->bHasThermalField = true;
			Rover->ThermalFieldRadius = SaveObj->RoverThermalRadius;
		}
		else
		{
			Rover->bHasThermalField = false;
			Rover->ThermalFieldRadius = 0.0f;
		}
		Rover->CurrentTapeIndex = SaveObj->CurrentTapeIndex;
		Rover->UnlockedTapeCount = FMath::Max(5, SaveObj->UnlockedTapeCount);
		Rover->bHasTeruTeruCharm = SaveObj->bHasTeruTeruCharm;
		Rover->bHasMiniBroomCharm = SaveObj->bHasMiniBroomCharm;
		Rover->bHasWindChimeCharm = SaveObj->bHasWindChimeCharm;
		Rover->bHasLivingTrailer = SaveObj->bHasLivingTrailer;
		Rover->bHasGreenhouseTrailer = SaveObj->bHasGreenhouseTrailer;
		Rover->RefreshCharmsAndThermalVisual();
		SetTerminatorCenter(Rover->GetActorLocation().X + 400.0f);
	}

	bPendingDepartureChoice = SaveObj->bPendingDepartureChoice;

	if (AHomeDomeBase* Dome = RegisteredHomeDome.Get())
	{
		Dome->ApplyLoadedHomeLevel(SaveObj->HomeLevel);
	}

	if (Player)
	{
		if (Player->bInRover) Player->ToggleEnterExitRover();
		Player->Inventory = SaveObj->Inventory;
		Player->PolaroidAlbum = SaveObj->PolaroidAlbum;
		if (ALunarRover* Rover = RegisteredRover.Get())
		{
			if (IsLocationAtHome(Rover->GetActorLocation()))
			{
				Player->SetActorLocation(FVector(180.0f, -210.0f, 100.0f));
			}
			else
			{
				Player->SetActorLocation(Rover->GetExitLocation());
			}
		}
	}

	if (AMoonRabbitCompanion* Rabbit = RegisteredCompanion.Get())
	{
		Rabbit->ApplyLoadedState(
			SaveObj->RabbitStage, SaveObj->RabbitAffection, SaveObj->RabbitHeightCm,
			SaveObj->TalkCareScore, SaveObj->CoopExploreScore, SaveObj->QuietCompanyScore,
			SaveObj->EquippedAccessory, SaveObj->UnlockedAccessories, SaveObj->HeightMarks,
			LastRecordedMood, SaveObj->RabbitMoodPercent, SaveObj->bRabbitStayingAtHome
		);
	}

	for (int32 i = RegisteredFacilities.Num() - 1; i >= 0; --i)
	{
		if (ARoadFacility* Existing = RegisteredFacilities[i].Get()) Existing->Destroy();
	}
	RegisteredFacilities.Empty();

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	for (const FSavedFacilityData& Data : SaveObj->SavedFacilities)
	{
		if (ARoadFacility* Fac = GetWorld()->SpawnActor<ARoadFacility>(ARoadFacility::StaticClass(), Data.WorldLocation, FRotator::ZeroRotator, Params))
		{
			Fac->ApplySaveData(Data);
		}
	}

	return true;
}

void UTerminatorSubsystem::ResetSaveSlot()
{
	if (UGameplayStatics::DoesSaveGameExist(SaveSlotName, 0))
	{
		UGameplayStatics::DeleteGameInSlot(SaveSlotName, 0);
	}
}
