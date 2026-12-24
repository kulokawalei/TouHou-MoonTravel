// Copyright TouHou MoonTravel. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "MoonTravelTypes.generated.h"

/** 环月晨昏线 5 大特色路段 */
UENUM(BlueprintType)
enum class EMoonLoopSegment : uint8
{
	QuietSeaPort        UMETA(DisplayName = "静海旧港"),
	JadeRabbitRuins     UMETA(DisplayName = "玉兔捣药场遗迹"),
	GapDriftScrapyard   UMETA(DisplayName = "隙间漂流带"),
	RainbowBayCliff     UMETA(DisplayName = "虹湾观星崖"),
	FrostyHomewardRoad  UMETA(DisplayName = "寒霜归途")
};

/** 载具巡航档位 */
UENUM(BlueprintType)
enum class EVehicleDriveMode : uint8
{
	Stopped     UMETA(DisplayName = "停车驻扎"),
	SlowFollow  UMETA(DisplayName = "慢速伴行"),
	Cruise      UMETA(DisplayName = "正常巡航")
};

/** 拾荒物资分类 */
UENUM(BlueprintType)
enum class EScrapCategory : uint8
{
	BasicAlloy      UMETA(DisplayName = "月面合金废料"),
	MoonCapitalRelic UMETA(DisplayName = "月之都旧遗物"),
	GensokyoDrift   UMETA(DisplayName = "幻想乡漂流物")
};

/** 小月兔三阶段成长状态 */
UENUM(BlueprintType)
enum class ERabbitGrowthStage : uint8
{
	NotFound        UMETA(DisplayName = "尚未相遇"),
	BabyRabbit      UMETA(DisplayName = "幼兔期（依恋与守护）"),
	GrowingRabbit   UMETA(DisplayName = "成长期（好奇与共鸣）"),
	MaidenRabbit    UMETA(DisplayName = "少女期（理解与反哺）")
};

/** 小月兔的情感映射性格倾向 */
UENUM(BlueprintType)
enum class ERabbitPersonalityBias : uint8
{
	Balanced        UMETA(DisplayName = "纯真成长中"),
	GentleListener  UMETA(DisplayName = "温柔倾听者"),
	EnergeticTinker UMETA(DisplayName = "元气巧手搭档"),
	QuietGuardian   UMETA(DisplayName = "沉静守候者")
};

/** 环月路侧永久设施类型 */
UENUM(BlueprintType)
enum class EFacilityType : uint8
{
	ThermalBeacon   UMETA(DisplayName = "暖阳恒温灯塔"),
	SolarCharger    UMETA(DisplayName = "月昼蓄能桩"),
	MagneticBin     UMETA(DisplayName = "磁力拾荒箱"),
	PhotoStand      UMETA(DisplayName = "同机位合影架"),
	StargazeBench   UMETA(DisplayName = "观星长椅"),
	MiniTorii       UMETA(DisplayName = "微型月面鸟居"),
	RadioRelay      UMETA(DisplayName = "月兔波动中继天线"),
	DangoExchangeBox UMETA(DisplayName = "无人团子交换箱")
};

/** 设施建造配方与说明 */
USTRUCT(BlueprintType)
struct FFacilityRecipe
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Facility")
	EFacilityType Type = EFacilityType::ThermalBeacon;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Facility")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Facility")
	FText Description;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Facility")
	int32 AlloyCost = 2;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Facility")
	int32 RelicCost = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Facility")
	int32 DriftCost = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Facility")
	FLinearColor AccentColor = FLinearColor(1.0f, 0.55f, 0.15f, 1.0f);
};

/** 拍立得纪念照片记录 */
USTRUCT(BlueprintType)
struct FPolaroidRecord
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Photo")
	int32 CycleNumber = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Photo")
	EMoonLoopSegment Segment = EMoonLoopSegment::QuietSeaPort;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Photo")
	ERabbitGrowthStage RabbitStage = ERabbitGrowthStage::NotFound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Photo")
	FText RabbitHandwrittenNote;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Photo")
	bool bFromPhotoStand = false;
};

/** 玩家资源背包 */
USTRUCT(BlueprintType)
struct FMoonInventory
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory")
	int32 BasicAlloy = 6;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory")
	int32 MoonCapitalRelic = 2;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory")
	int32 GensokyoDrift = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory")
	int32 DangoCount = 3;

	bool CanAfford(int32 InAlloy, int32 InRelic, int32 InDrift) const
	{
		return BasicAlloy >= InAlloy && MoonCapitalRelic >= InRelic && GensokyoDrift >= InDrift;
	}

	bool Spend(int32 InAlloy, int32 InRelic, int32 InDrift)
	{
		if (!CanAfford(InAlloy, InRelic, InDrift))
		{
			return false;
		}
		BasicAlloy -= InAlloy;
		MoonCapitalRelic -= InRelic;
		GensokyoDrift -= InDrift;
		return true;
	}
};

/** 静态文本与配方辅助工具 */
namespace MoonTravelText
{
	inline FText GetSegmentDisplayName(EMoonLoopSegment Segment)
	{
		switch (Segment)
		{
		case EMoonLoopSegment::QuietSeaPort:       return FText::FromString(TEXT("静海旧港"));
		case EMoonLoopSegment::JadeRabbitRuins:    return FText::FromString(TEXT("玉兔捣药场遗迹"));
		case EMoonLoopSegment::GapDriftScrapyard:  return FText::FromString(TEXT("隙间漂流带"));
		case EMoonLoopSegment::RainbowBayCliff:    return FText::FromString(TEXT("虹湾观星崖"));
		case EMoonLoopSegment::FrostyHomewardRoad: return FText::FromString(TEXT("寒霜归途"));
		default:                                   return FText::FromString(TEXT("月面晨昏线"));
		}
	}

	inline FText GetDriveModeDisplayName(EVehicleDriveMode Mode)
	{
		switch (Mode)
		{
		case EVehicleDriveMode::Stopped:    return FText::FromString(TEXT("停车驻扎"));
		case EVehicleDriveMode::SlowFollow: return FText::FromString(TEXT("慢速伴行"));
		case EVehicleDriveMode::Cruise:     return FText::FromString(TEXT("正常巡航"));
		default:                            return FText::FromString(TEXT("未知"));
		}
	}

	inline FText GetGrowthStageDisplayName(ERabbitGrowthStage Stage)
	{
		switch (Stage)
		{
		case ERabbitGrowthStage::NotFound:      return FText::FromString(TEXT("尚未相遇（去静海旧港看看吧）"));
		case ERabbitGrowthStage::BabyRabbit:    return FText::FromString(TEXT("幼兔期 · 依恋与守护"));
		case ERabbitGrowthStage::GrowingRabbit: return FText::FromString(TEXT("成长期 · 好奇与共鸣"));
		case ERabbitGrowthStage::MaidenRabbit:  return FText::FromString(TEXT("少女期 · 理解与反哺"));
		default:                                return FText::FromString(TEXT("小月兔"));
		}
	}

	inline FText GetPersonalityDisplayName(ERabbitPersonalityBias Bias)
	{
		switch (Bias)
		{
		case ERabbitPersonalityBias::GentleListener:  return FText::FromString(TEXT("温柔倾听者"));
		case ERabbitPersonalityBias::EnergeticTinker: return FText::FromString(TEXT("元气巧手搭档"));
		case ERabbitPersonalityBias::QuietGuardian:   return FText::FromString(TEXT("沉静守候者"));
		default:                                      return FText::FromString(TEXT("纯真成长中"));
		}
	}

	inline FFacilityRecipe GetFacilityRecipe(EFacilityType Type)
	{
		FFacilityRecipe R;
		R.Type = Type;
		switch (Type)
		{
		case EFacilityType::ThermalBeacon:
			R.DisplayName = FText::FromString(TEXT("暖阳恒温灯塔"));
			R.Description = FText::FromString(TEXT("在路侧撑起一圈温暖的恒温区，放心深入白线边缘拾荒"));
			R.AlloyCost = 2; R.RelicCost = 0; R.DriftCost = 0;
			R.AccentColor = FLinearColor(1.0f, 0.55f, 0.12f, 1.0f);
			break;
		case EFacilityType::SolarCharger:
			R.DisplayName = FText::FromString(TEXT("月昼蓄能桩"));
			R.Description = FText::FromString(TEXT("在漫长月昼自动晒太阳蓄电，下圈路过为月球车满电补能"));
			R.AlloyCost = 2; R.RelicCost = 1; R.DriftCost = 0;
			R.AccentColor = FLinearColor(0.25f, 0.85f, 1.0f, 1.0f);
			break;
		case EFacilityType::MagneticBin:
			R.DisplayName = FText::FromString(TEXT("磁力拾荒箱"));
			R.Description = FText::FromString(TEXT("利用低重力自动吸附零散废品，下圈经过直接收获零件"));
			R.AlloyCost = 3; R.RelicCost = 0; R.DriftCost = 0;
			R.AccentColor = FLinearColor(0.55f, 0.9f, 0.45f, 1.0f);
			break;
		case EFacilityType::PhotoStand:
			R.DisplayName = FText::FromString(TEXT("同机位合影架"));
			R.Description = FText::FromString(TEXT("固定机位，每圈在同角度与小月兔拍一张成长纪念拍立得"));
			R.AlloyCost = 1; R.RelicCost = 0; R.DriftCost = 1;
			R.AccentColor = FLinearColor(1.0f, 0.78f, 0.85f, 1.0f);
			break;
		case EFacilityType::StargazeBench:
			R.DisplayName = FText::FromString(TEXT("观星长椅"));
			R.Description = FText::FromString(TEXT("停下来吃团子看蓝色地球的专属据点，见证她脚尖够到地面"));
			R.AlloyCost = 2; R.RelicCost = 0; R.DriftCost = 0;
			R.AccentColor = FLinearColor(0.82f, 0.68f, 0.42f, 1.0f);
			break;
		case EFacilityType::MiniTorii:
			R.DisplayName = FText::FromString(TEXT("微型月面鸟居"));
			R.Description = FText::FromString(TEXT("稳固隙间波动，下圈在周围吸引更多稀有幻想乡漂流物"));
			R.AlloyCost = 2; R.RelicCost = 1; R.DriftCost = 1;
			R.AccentColor = FLinearColor(0.92f, 0.18f, 0.16f, 1.0f);
			break;
		case EFacilityType::RadioRelay:
			R.DisplayName = FText::FromString(TEXT("月兔波动中继天线"));
			R.Description = FText::FromString(TEXT("增强跨星球信号，解锁更多永远亭(铃仙)与秘封俱乐部电波"));
			R.AlloyCost = 2; R.RelicCost = 2; R.DriftCost = 0;
			R.AccentColor = FLinearColor(0.72f, 0.45f, 1.0f, 1.0f);
			break;
		case EFacilityType::DangoExchangeBox:
			R.DisplayName = FText::FromString(TEXT("无人团子交换箱"));
			R.Description = FText::FromString(TEXT("留给铃瑚与清兰的兔耳信箱，下圈收获新鲜团子与手写便签"));
			R.AlloyCost = 2; R.RelicCost = 0; R.DriftCost = 1;
			R.AccentColor = FLinearColor(1.0f, 0.82f, 0.35f, 1.0f);
			break;
		}
		return R;
	}
}
