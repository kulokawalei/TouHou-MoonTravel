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

/** 载具巡航档位（燃料消耗越快，车速越快；无燃料时仅能保持与晨昏线同速跑圈） */
UENUM(BlueprintType)
enum class EVehicleDriveMode : uint8
{
	Stopped          UMETA(DisplayName = "停车驻扎 (0速/0油耗)"),
	SyncTerminator   UMETA(DisplayName = "随线同速 (50cm/s · 0油耗)"),
	Cruise           UMETA(DisplayName = "标准巡航 (360cm/s · 中油耗)"),
	Boost            UMETA(DisplayName = "全速疾驰 (640cm/s · 高油耗)")
};

/** 拾荒物资分类 */
UENUM(BlueprintType)
enum class EScrapCategory : uint8
{
	BasicAlloy       UMETA(DisplayName = "月面合金废料"),
	MoonCapitalRelic UMETA(DisplayName = "月之都旧遗物"),
	GensokyoDrift    UMETA(DisplayName = "幻想乡漂流物")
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

/** 小月兔可穿戴的东方风味头饰/配件 */
UENUM(BlueprintType)
enum class ERabbitAccessory : uint8
{
	None            UMETA(DisplayName = "自然兔耳"),
	ReimuRibbon     UMETA(DisplayName = "博丽红白蝴蝶结"),
	MarisaStarClip  UMETA(DisplayName = "魔理沙星星发卡"),
	ReisenEarpiece  UMETA(DisplayName = "铃仙波动耳饰"),
	HecatiaCrown    UMETA(DisplayName = "月面三色小发冠")
};

/** 情绪树洞心情标签（用于长期记忆系统） */
UENUM(BlueprintType)
enum class EPlayerMoodTag : uint8
{
	None            UMETA(DisplayName = "未倾诉"),
	TiredNeedRest   UMETA(DisplayName = "有点累，想放空"),
	HappyLittleThing UMETA(DisplayName = "遇到开心的小事"),
	AnxiousNeedTalk UMETA(DisplayName = "有点烦心事"),
	QuietCompany    UMETA(DisplayName = "只想安静看地球")
};

/** 环月路侧 11 种永久设施类型（完整对应策划案第 5 章） */
UENUM(BlueprintType)
enum class EFacilityType : uint8
{
	ThermalBeacon    UMETA(DisplayName = "暖阳恒温灯塔"),
	SolarCharger     UMETA(DisplayName = "月昼蓄能桩"),
	MagneticBin      UMETA(DisplayName = "磁力拾荒箱"),
	LowGravityPad    UMETA(DisplayName = "低重力弹射滑索垫"),
	PhotoStand       UMETA(DisplayName = "同机位合影架"),
	StargazeBench    UMETA(DisplayName = "观星长椅"),
	GraffitiSignpost UMETA(DisplayName = "涂鸦里程碑路牌"),
	GlowFlowerBed    UMETA(DisplayName = "微型恒温花坛"),
	MiniTorii        UMETA(DisplayName = "微型月面鸟居"),
	RadioRelay       UMETA(DisplayName = "月兔波动中继天线"),
	DangoExchangeBox UMETA(DisplayName = "无人团子交换箱")
};

/** 当前打开的模态交互面板 */
UENUM(BlueprintType)
enum class EMoonMenuMode : uint8
{
	None,
	TitleScreen,     // 开始场景：新游戏 / 继续游戏
	DepartureChoice, // 回家后再次启程前：选择让小月兔留在家里或跟着出去
	CampTreehole,    // 露营篝火与情绪树洞面板
	JournalAlbum,    // 环月手账、拍立得相册与身高刻痕
	DangoShop,       // 铃瑚 & 清兰玉兔团子补给站
	CabinInteract    // 车厢内高频微交互（盖毯/换发饰/涂鸦/挂件/应急加油）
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

/** 身高刻痕记录 */
USTRUCT(BlueprintType)
struct FHeightMarkRecord
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rabbit")
	int32 CycleNumber = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rabbit")
	float HeightCm = 76.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rabbit")
	FText Remark;
};

/** 环月手账日记条目 */
USTRUCT(BlueprintType)
struct FJournalEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Journal")
	int32 CycleNumber = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Journal")
	FText Title;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Journal")
	FText Content;
};

/** 电波与月光竹简归档记录 */
USTRUCT(BlueprintType)
struct FRadioArchiveEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Radio")
	int32 CycleNumber = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Radio")
	FText Sender;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Radio")
	FText Message;
};

/** 路侧永久设施持久化快照（用于本地存档恢复） */
USTRUCT(BlueprintType)
struct FSavedFacilityData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Save")
	EFacilityType FacilityType = EFacilityType::ThermalBeacon;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Save")
	FVector WorldLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Save")
	int32 BuiltAtCycle = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Save")
	bool bHasPendingReward = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Save")
	bool bHasMoonDust = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Save")
	int32 GrowthLevel = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Save")
	int32 PhotoCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Save")
	FString CustomNote;
};

/** 玩家资源背包 */
USTRUCT(BlueprintType)
struct FMoonInventory
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory")
	int32 BasicAlloy = 8;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory")
	int32 MoonCapitalRelic = 3;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory")
	int32 GensokyoDrift = 2;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory")
	int32 DangoCount = 4;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory")
	int32 MoonHerbCount = 2;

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
	static constexpr int32 TotalFacilityCount = 11;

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
		case EVehicleDriveMode::Stopped:        return FText::FromString(TEXT("停车驻扎 (0速)"));
		case EVehicleDriveMode::SyncTerminator: return FText::FromString(TEXT("随线同速 (0油耗)"));
		case EVehicleDriveMode::Cruise:         return FText::FromString(TEXT("标准巡航 (中油耗)"));
		case EVehicleDriveMode::Boost:          return FText::FromString(TEXT("全速疾驰 (高油耗)"));
		default:                                return FText::FromString(TEXT("未知"));
		}
	}

	inline FText GetGrowthStageDisplayName(ERabbitGrowthStage Stage)
	{
		switch (Stage)
		{
		case ERabbitGrowthStage::NotFound:      return FText::FromString(TEXT("尚未相遇（去静海旧港废墟看看吧）"));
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

	inline FText GetAccessoryDisplayName(ERabbitAccessory Acc)
	{
		switch (Acc)
		{
		case ERabbitAccessory::ReimuRibbon:    return FText::FromString(TEXT("博丽红白蝴蝶结"));
		case ERabbitAccessory::MarisaStarClip: return FText::FromString(TEXT("魔理沙星星发卡"));
		case ERabbitAccessory::ReisenEarpiece: return FText::FromString(TEXT("铃仙波动耳饰"));
		case ERabbitAccessory::HecatiaCrown:   return FText::FromString(TEXT("月面三色小发冠"));
		default:                               return FText::FromString(TEXT("自然兔耳"));
		}
	}

	inline FText GetMoodDisplayName(EPlayerMoodTag Mood)
	{
		switch (Mood)
		{
		case EPlayerMoodTag::TiredNeedRest:    return FText::FromString(TEXT("有点累，想放空"));
		case EPlayerMoodTag::HappyLittleThing: return FText::FromString(TEXT("遇到件开心小事"));
		case EPlayerMoodTag::AnxiousNeedTalk:  return FText::FromString(TEXT("有点烦心事"));
		case EPlayerMoodTag::QuietCompany:     return FText::FromString(TEXT("只想安静被陪着"));
		default:                               return FText::FromString(TEXT("平静日常"));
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
			R.AccentColor = FLinearColor(0.55f, 0.90f, 0.45f, 1.0f);
			break;
		case EFacilityType::LowGravityPad:
			R.DisplayName = FText::FromString(TEXT("低重力弹射滑索垫"));
			R.Description = FText::FromString(TEXT("建在远端深坑，按 [E] 一键低重力弹射飞回月球车旁！"));
			R.AlloyCost = 2; R.RelicCost = 1; R.DriftCost = 0;
			R.AccentColor = FLinearColor(0.32f, 0.96f, 0.85f, 1.0f);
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
		case EFacilityType::GraffitiSignpost:
			R.DisplayName = FText::FromString(TEXT("涂鸦里程碑路牌"));
			R.Description = FText::FromString(TEXT("留下女儿当时的歪扭蜡笔画与心情留言，做活生生的公路日记"));
			R.AlloyCost = 1; R.RelicCost = 0; R.DriftCost = 0;
			R.AccentColor = FLinearColor(1.0f, 0.88f, 0.45f, 1.0f);
			break;
		case EFacilityType::GlowFlowerBed:
			R.DisplayName = FText::FromString(TEXT("微型恒温花坛"));
			R.Description = FText::FromString(TEXT("种下发光月见草，每经过一圈都会越开越盛，把月球种成花路"));
			R.AlloyCost = 1; R.RelicCost = 1; R.DriftCost = 0;
			R.AccentColor = FLinearColor(0.45f, 1.0f, 0.62f, 1.0f);
			break;
		case EFacilityType::MiniTorii:
			R.DisplayName = FText::FromString(TEXT("微型月面鸟居"));
			R.Description = FText::FromString(TEXT("稳固隙间波动，下圈直接在周围生成新的稀有幻想乡漂流物"));
			R.AlloyCost = 2; R.RelicCost = 1; R.DriftCost = 1;
			R.AccentColor = FLinearColor(0.92f, 0.18f, 0.16f, 1.0f);
			break;
		case EFacilityType::RadioRelay:
			R.DisplayName = FText::FromString(TEXT("月兔波动中继天线"));
			R.Description = FText::FromString(TEXT("增强跨星球信号，解锁永远亭(铃仙)与秘封俱乐部深层电波剧情"));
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
