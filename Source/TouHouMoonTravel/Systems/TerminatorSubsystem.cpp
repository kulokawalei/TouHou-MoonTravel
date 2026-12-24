// Copyright TouHou MoonTravel. All Rights Reserved.

#include "Systems/TerminatorSubsystem.h"
#include "Vehicle/LunarRover.h"
#include "Companion/MoonRabbitCompanion.h"
#include "World/HomeDomeBase.h"
#include "World/RoadFacility.h"
#include "TouHouMoonTravel.h"

void UTerminatorSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	CurrentCycle = 1;
	TerminatorCenterX = 800.0f;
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
	CurrentCycle++;
	UE_LOG(LogMoonTravel, Log, TEXT("完成一圈环月旅行！当前进入第 %d 圈。"), CurrentCycle);

	// 清理失效指针并触发所有永久路侧设施的“跨圈收获/演变”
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

	// 推进小月兔成长状态
	if (AMoonRabbitCompanion* Companion = RegisteredCompanion.Get())
	{
		Companion->OnCycleCompleted(CurrentCycle);
	}

	OnCycleCompleted.Broadcast(CurrentCycle);

	// 根据圈数与中继天线数量，发送温暖的跨星球电波彩蛋
	const int32 RelayCount = CountFacilitiesOfType(EFacilityType::RadioRelay);
	if (CurrentCycle == 2)
	{
		BroadcastRadioMessage(
			FText::FromString(TEXT("【月兔电波 · 铃仙】")),
			FText::FromString(TEXT("喂喂，听得到吗？我从永远亭测到了月面的温暖波动…听说你捡到了一只掉队的小同族？请好好照顾她哦！"))
		);
	}
	else if (CurrentCycle == 4)
	{
		BroadcastRadioMessage(
			FText::FromString(TEXT("【玉兔团子摊 · 铃瑚】")),
			FText::FromString(TEXT("欢迎回到起点！下圈路过玉兔捣药场遗迹时记得来吃新出炉的月见团子呀，给你家小丫头留了一串特大号的~"))
		);
	}
	else if (RelayCount > 0 && CurrentCycle % 2 == 1)
	{
		BroadcastRadioMessage(
			FText::FromString(TEXT("【秘封俱乐部 · 莲子】")),
			FText::FromString(TEXT("梅莉说她透过境界看见月球晨昏线上多了一排发光的小灯塔和花坛——原来是你们留下的呀，真浪漫呢！"))
		);
	}
}

float UTerminatorSubsystem::EvaluateTemperatureAtLocation(const FVector& WorldLocation, bool& bOutProtected, FString& OutProtectionSource) const
{
	bOutProtected = false;
	OutProtectionSource.Empty();

	// 1. 家园穹顶保护圈（起点/终点 X=0 与 X=LoopLength 附近）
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

	// 2. 月球车恒温保护罩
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

	// 3. 玩家沿途建造的“暖阳恒温灯塔”保护圈
	for (const TWeakObjectPtr<ARoadFacility>& WeakFac : RegisteredFacilities)
	{
		if (const ARoadFacility* Fac = WeakFac.Get())
		{
			if (Fac->FacilityType == EFacilityType::ThermalBeacon)
			{
				if (FVector::Dist2D(WorldLocation, Fac->GetActorLocation()) <= Fac->EffectRadius)
				{
					bOutProtected = true;
					OutProtectionSource = TEXT("暖阳恒温灯塔");
					return ComfortableTempC + 2.0f;
				}
			}
		}
	}

	// 4. 计算相对晨昏线中心 X 的纵向冷热梯度（前热后冷）
	const float DeltaX = WorldLocation.X - TerminatorCenterX;
	float TempC = ComfortableTempC;

	if (FMath::Abs(DeltaX) > TerminatorSafeHalfWidthX)
	{
		const float ExcessX = FMath::Abs(DeltaX) - TerminatorSafeHalfWidthX;
		const float AlphaX = FMath::Clamp(ExcessX / 3000.0f, 0.0f, 1.0f);
		if (DeltaX > 0.0f)
		{
			// 偏向白昼侧：温度飙升至 +120°C
			TempC = FMath::Lerp(ComfortableTempC, DayExtremeTempC, AlphaX);
		}
		else
		{
			// 偏向黑夜侧：温度骤降至 -180°C
			TempC = FMath::Lerp(ComfortableTempC, NightExtremeTempC, AlphaX);
		}
	}

	// 5. 深入公路上下纵深（Y 轴）远离公路热反射带时，月面阴影会逐渐变冷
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
	OnRadioBroadcastReceived.Broadcast(SenderName, MessageText);
}
