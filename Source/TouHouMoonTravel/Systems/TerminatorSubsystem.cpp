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
	TerminatorCenterX = 800.0f;

	AddJournalEntry(
		FText::FromString(TEXT("启程 · 晨昏线上的第一道车辙")),
		FText::FromString(TEXT("月球白昼 +120°C，黑夜 -180°C，唯有这条窄窄的晨昏线温柔如春。今天我发动了恒温探索车，沿着静海旧港的红线出发。"))
	);
}

void UTerminatorSubsystem::RegisterRover(ALunarRover* InRover)
{
	RegisteredRover = InRover;
	if (InRover)
	{
		TerminatorCenterX = InRover->GetActorLocation().X;
	}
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

void UTerminatorSubsystem::UpdateTerminatorCenter(float NewCenterX)
{
	TerminatorCenterX = FMath::Clamp(NewCenterX, 0.0f, LoopLength);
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

	// 1. 触发所有路侧永久设施的“跨圈收获/生长/积尘演变”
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

	// 2. 推进小月兔成长状态与身高刻痕
	if (AMoonRabbitCompanion* Companion = RegisteredCompanion.Get())
	{
		Companion->OnCycleCompleted(CurrentCycle);
	}

	// 3. 刷新家园温室月见草产出（若已建温室）
	if (AHomeDomeBase* Dome = RegisteredHomeDome.Get())
	{
		Dome->OnNewCycleHomeRefresh(CurrentCycle);
	}

	// 4. 自动生成本圈环月手账日记
	GenerateCycleJournalEntry(JustCompletedCycle);

	OnCycleCompleted.Broadcast(CurrentCycle);

	// 5. 推进铃仙跨星球电波剧情链或发放彩蛋回信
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

	// 6. 自动持久化存档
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
		Body = FString::Printf(TEXT("独自完成了第 %d 圈环月晨昏线之旅，沿途已留下 %d 座永久设施，家园目前 Lv.%d。听说静海旧港废墟里还有一只迷途小月兔在等我。"),
			CompletedCycle, FacCount, HomeLv);
	}
	else
	{
		const ERabbitPersonalityBias Bias = Rabbit->GetPersonalityBias();
		if (Bias == ERabbitPersonalityBias::GentleListener)
		{
			Body = FString::Printf(TEXT("和%s一起绕完第 %d 圈回家啦！她现在长到了 %.1f cm，总爱靠在副驾轻声听我聊地球上的事。一路上我们亲手留下了 %d 座灯火设施。"),
				*Rabbit->RabbitName.ToString(), CompletedCycle, Rabbit->HeightCm, FacCount);
		}
		else if (Bias == ERabbitPersonalityBias::EnergeticTinker)
		{
			Body = FString::Printf(TEXT("第 %d 圈大丰收！%s（身高 %.1f cm）干劲满满，和我一起把 %d 座设施扎在了月面上，家园已经建设到 Lv.%d 啦！"),
				CompletedCycle, *Rabbit->RabbitName.ToString(), Rabbit->HeightCm, FacCount, HomeLv);
		}
		else
		{
			Body = FString::Printf(TEXT("第 %d 圈平安归家。车厢里放着东方八音盒磁带，%s（%.1f cm）安静地陪我看过整片蓝地球与 %d 座路侧灯塔，什么都不用说也很治愈。"),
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
	JournalEntries.Insert(Entry, 0); // 最新手账排在最前
	if (JournalEntries.Num() > 40)
	{
		JournalEntries.SetNum(40);
	}
}

float UTerminatorSubsystem::EvaluateTemperatureAtLocation(const FVector& WorldLocation, bool& bOutProtected, FString& OutProtectionSource) const
{
	bOutProtected = false;
	OutProtectionSource.Empty();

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

	if (const ALunarRover* Rover = RegisteredRover.Get())
	{
		const float DistToRover = FVector::Dist2D(WorldLocation, Rover->GetActorLocation());
		if (DistToRover <= Rover->GetThermalFieldRadius())
		{
			bOutProtected = true;
			OutProtectionSource = TEXT("月球车恒温罩");
			return ComfortableTempC;
		}
	}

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

	const float DeltaX = WorldLocation.X - TerminatorCenterX;
	float TempC = ComfortableTempC;

	if (FMath::Abs(DeltaX) > TerminatorSafeHalfWidthX)
	{
		const float ExcessX = FMath::Abs(DeltaX) - TerminatorSafeHalfWidthX;
		const float AlphaX = FMath::Clamp(ExcessX / 3000.0f, 0.0f, 1.0f);
		if (DeltaX > 0.0f)
		{
			TempC = FMath::Lerp(ComfortableTempC, DayExtremeTempC, AlphaX);
		}
		else
		{
			TempC = FMath::Lerp(ComfortableTempC, NightExtremeTempC, AlphaX);
		}
	}

	const float AbsY = FMath::Abs(WorldLocation.Y);
	if (AbsY > BaseSafeRangeY)
	{
		const float AlphaY = FMath::Clamp((AbsY - BaseSafeRangeY) / FMath::Max(1.0f, MapHalfWidthY - BaseSafeRangeY), 0.0f, 1.0f);
		TempC -= AlphaY * 85.0f;
	}

	return FMath::Clamp(TempC, NightExtremeTempC, DayExtremeTempC);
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
	if (LoopLength <= KINDA_SMALL_NUMBER)
	{
		return 0.0f;
	}
	return FMath::Clamp(WorldX / LoopLength, 0.0f, 1.0f);
}

int32 UTerminatorSubsystem::CountFacilitiesOfType(EFacilityType Type) const
{
	int32 Count = 0;
	for (const TWeakObjectPtr<ARoadFacility>& WeakFac : RegisteredFacilities)
	{
		if (const ARoadFacility* Fac = WeakFac.Get())
		{
			if (Fac->FacilityType == Type)
			{
				Count++;
			}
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
	if (RadioArchive.Num() > 40)
	{
		RadioArchive.SetNum(40);
	}

	OnRadioBroadcastReceived.Broadcast(SenderName, MessageText);
}

bool UTerminatorSubsystem::SaveJourneyToDisk(AMoonTravelCharacter* Player)
{
	UMoonTravelSaveGame* SaveObj = Cast<UMoonTravelSaveGame>(UGameplayStatics::CreateSaveGameObject(UMoonTravelSaveGame::StaticClass()));
	if (!SaveObj)
	{
		return false;
	}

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
		SaveObj->RoverBattery = Rover->BatteryPercent;
		SaveObj->RoverThermalRadius = Rover->ThermalFieldRadius;
		SaveObj->CurrentTapeIndex = Rover->CurrentTapeIndex;
		SaveObj->UnlockedTapeCount = Rover->UnlockedTapeCount;
		SaveObj->bHasTeruTeruCharm = Rover->bHasTeruTeruCharm;
		SaveObj->bHasMiniBroomCharm = Rover->bHasMiniBroomCharm;
		SaveObj->bHasWindChimeCharm = Rover->bHasWindChimeCharm;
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

	const bool bOk = UGameplayStatics::SaveGameToSlot(SaveObj, SaveSlotName, 0);
	UE_LOG(LogMoonTravel, Log, TEXT("存档%s（第 %d 圈，永久设施 %d 座）"), bOk ? TEXT("成功") : TEXT("失败"), CurrentCycle, SaveObj->SavedFacilities.Num());
	return bOk;
}

bool UTerminatorSubsystem::LoadJourneyFromDisk(AMoonTravelCharacter* Player)
{
	if (!UGameplayStatics::DoesSaveGameExist(SaveSlotName, 0))
	{
		return false;
	}

	UMoonTravelSaveGame* SaveObj = Cast<UMoonTravelSaveGame>(UGameplayStatics::LoadGameFromSlot(SaveSlotName, 0));
	if (!SaveObj)
	{
		return false;
	}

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
		Rover->BatteryPercent = SaveObj->RoverBattery;
		Rover->ThermalFieldRadius = SaveObj->RoverThermalRadius;
		Rover->CurrentTapeIndex = SaveObj->CurrentTapeIndex;
		Rover->UnlockedTapeCount = FMath::Max(5, SaveObj->UnlockedTapeCount);
		Rover->bHasTeruTeruCharm = SaveObj->bHasTeruTeruCharm;
		Rover->bHasMiniBroomCharm = SaveObj->bHasMiniBroomCharm;
		Rover->bHasWindChimeCharm = SaveObj->bHasWindChimeCharm;
		Rover->RefreshCharmsAndThermalVisual();
		UpdateTerminatorCenter(Rover->GetActorLocation().X);
	}

	if (AHomeDomeBase* Dome = RegisteredHomeDome.Get())
	{
		Dome->ApplyLoadedHomeLevel(SaveObj->HomeLevel);
	}

	if (Player)
	{
		Player->Inventory = SaveObj->Inventory;
		Player->PolaroidAlbum = SaveObj->PolaroidAlbum;
		if (ALunarRover* Rover = RegisteredRover.Get())
		{
			Player->SetActorLocation(Rover->GetExitLocation());
		}
	}

	if (AMoonRabbitCompanion* Rabbit = RegisteredCompanion.Get())
	{
		Rabbit->ApplyLoadedState(
			SaveObj->RabbitStage,
			SaveObj->RabbitAffection,
			SaveObj->RabbitHeightCm,
			SaveObj->TalkCareScore,
			SaveObj->CoopExploreScore,
			SaveObj->QuietCompanyScore,
			SaveObj->EquippedAccessory,
			SaveObj->UnlockedAccessories,
			SaveObj->HeightMarks,
			LastRecordedMood
		);
	}

	// 清除已有设施后完整还原玩家沿途建好的每一座永久设施！
	for (int32 i = RegisteredFacilities.Num() - 1; i >= 0; --i)
	{
		if (ARoadFacility* Existing = RegisteredFacilities[i].Get())
		{
			Existing->Destroy();
		}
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

	UE_LOG(LogMoonTravel, Log, TEXT("读档成功！已恢复第 %d 圈进度与 %d 座永久路侧设施。"), CurrentCycle, SaveObj->SavedFacilities.Num());
	return true;
}

void UTerminatorSubsystem::ResetSaveSlot()
{
	if (UGameplayStatics::DoesSaveGameExist(SaveSlotName, 0))
	{
		UGameplayStatics::DeleteGameInSlot(SaveSlotName, 0);
	}
}
