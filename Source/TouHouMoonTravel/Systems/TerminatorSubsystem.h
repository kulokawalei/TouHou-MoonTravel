// Copyright TouHou MoonTravel. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Core/MoonTravelTypes.h"
#include "TerminatorSubsystem.generated.h"

class ALunarRover;
class AMoonRabbitCompanion;
class ARoadFacility;
class AHomeDomeBase;
class AMoonTravelCharacter;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMoonCycleCompleted, int32, NewCycleNumber);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnRadioBroadcastReceived, FText, SenderName, FText, MessageText);

/**
 * 月球晨昏线全局子系统 (Tickable)：
 * - 晨昏线宜居带始终自主匀速沿 +X 方向环月移动（模拟真实月球自转）
 * - 在宜居带内（无论 Y 轴上下走到地图白线的哪一端）温度均完全适宜，玩家可随意走动拾荒
 * - 落后进入黑夜极寒带 (-180°C) 或超前进入白昼灼热带 (+120°C) 时温度骤变
 * - 月球车初始不提供外部温度带，需回家园建设升级后才解锁车载恒温保护罩
 */
UCLASS()
class TOUHOUMOONTRAVEL_API UTerminatorSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	/** 环月一周总长度 (cm)：360m（5 大特色路段每段 72m，宽敞舒展） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MoonLoop")
	float LoopLength = 36000.0f;

	/** 跑完一整圈对应的“1 个月球日 (00:00~24:00)”现实游玩时长（秒）：默认 720s = 12 分钟，推荐 12~15 分钟 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MoonLoop")
	float MoonDayDurationSeconds = 720.0f;

	/** 地图上下纵深半宽 (cm)，概念图白线为 [-MapHalfWidthY, +MapHalfWidthY] */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MoonLoop")
	float MapHalfWidthY = 2400.0f;

	/** 晨昏线自主移动速度 (cm/s) —— 自动等于 LoopLength / MoonDayDurationSeconds = 50 cm/s，慢而温柔 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terminator")
	float TerminatorMoveSpeed = 50.0f;

	/** 宜居带沿 X 轴的半宽 (cm)：总宽 72m，原地停在前缘可安心拾荒长达 2 分 24 秒！ */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terminator")
	float TerminatorSafeHalfWidthX = 3600.0f;

	/** 是否暂停晨昏线移动（仅在打开情绪树洞/手账/商店等模态面板时温柔暂停，避免聊天时被甩出宜居带） */
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Terminator")
	bool bPauseTerminatorMotion = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "MoonLoop")
	int32 CurrentCycle = 1;

	/** 当前移动中的晨昏线宜居带中心 X 坐标 [0, LoopLength) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Terminator")
	float TerminatorCenterX = 1200.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terminator")
	float ComfortableTempC = 22.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terminator")
	float DayExtremeTempC = 120.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terminator")
	float NightExtremeTempC = -180.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Memory")
	EPlayerMoodTag LastRecordedMood = EPlayerMoodTag::None;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Story")
	int32 BambooStoriesUnlocked = 1;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Story")
	int32 ReisenStoryProgress = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Story")
	bool bMetSecretSealingClub = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Journal")
	TArray<FJournalEntry> JournalEntries;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Journal")
	TArray<FRadioArchiveEntry> RadioArchive;

	UPROPERTY(BlueprintAssignable, Category = "MoonLoop")
	FOnMoonCycleCompleted OnCycleCompleted;

	UPROPERTY(BlueprintAssignable, Category = "Radio")
	FOnRadioBroadcastReceived OnRadioBroadcastReceived;

	// ---- 注册核心场景实体 ----
	void RegisterRover(ALunarRover* InRover);
	void RegisterCompanion(AMoonRabbitCompanion* InCompanion);
	void RegisterHomeDome(AHomeDomeBase* InHomeDome);
	void RegisterFacility(ARoadFacility* InFacility);
	void UnregisterFacility(ARoadFacility* InFacility);

	UFUNCTION(BlueprintPure, Category = "MoonLoop")
	ALunarRover* GetRover() const { return RegisteredRover.Get(); }

	UFUNCTION(BlueprintPure, Category = "MoonLoop")
	AMoonRabbitCompanion* GetCompanion() const { return RegisteredCompanion.Get(); }

	UFUNCTION(BlueprintPure, Category = "MoonLoop")
	AHomeDomeBase* GetHomeDome() const { return RegisteredHomeDome.Get(); }

	const TArray<TWeakObjectPtr<ARoadFacility>>& GetFacilities() const { return RegisteredFacilities; }

	/** 计算环月闭环上 TargetX 相对于 OriginX 的有符号最短水平差值（正值=偏前/白昼，负值=偏后/黑夜） */
	UFUNCTION(BlueprintPure, Category = "Terminator")
	float GetWrappedSignedDeltaX(float TargetX, float OriginX) const;

	/** 判断给定 X 坐标是否处于当前移动中的晨昏线宜居带内 */
	UFUNCTION(BlueprintPure, Category = "Terminator")
	bool IsInsideHabitableBand(float WorldX) const;

	/** 手动重设晨昏线中心（仅用于读档恢复或急救复位） */
	UFUNCTION(BlueprintCallable, Category = "Terminator")
	void SetTerminatorCenter(float NewCenterX);

	/** 本圈已回到家园，下一次准备开车出去前需要选择让小月兔留在家里还是跟着出去 */
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "MoonLoop")
	bool bPendingDepartureChoice = false;

	/** 当前玩家是否在家园安全范围内 */
	UFUNCTION(BlueprintPure, Category = "MoonLoop")
	bool IsLocationAtHome(const FVector& WorldLocation) const;

	/** 燃料耗尽（或想直接随晨昏线跑完本圈）时：一键跳过剩余随线跑圈时间回到家园！
	 *  会自动折算跳过的时长，影响独自留守在家的小月兔心情。 */
	UFUNCTION(BlueprintCallable, Category = "MoonLoop")
	FText SkipRemainingLoopAtTerminatorSpeed(AMoonTravelCharacter* Player);

	/** 检查本地是否存在可继续的存档，并返回摘要文字供开始场景显示 */
	UFUNCTION(BlueprintPure, Category = "Save")
	bool HasExistingSaveGame(FString& OutSummaryText) const;

	/** 重置当前世界为全新的第 1 日（点击【新游戏】时调用） */
	UFUNCTION(BlueprintCallable, Category = "Save")
	void StartFreshNewGame(AMoonTravelCharacter* Player);

	/** 计算任意世界坐标的温度：宜居带内随意走动恒为 22°C；超出宜居带按白昼(+120°C)/黑夜(-180°C)变化 */
	UFUNCTION(BlueprintPure, Category = "Terminator")
	float EvaluateTemperatureAtLocation(const FVector& WorldLocation, bool& bOutProtected, FString& OutProtectionSource) const;

	UFUNCTION(BlueprintCallable, Category = "MoonLoop")
	void CompleteMoonCycle();

	/** 获取当前环月对应的“月球日时刻 (00:00 ~ 24:00)”格式化文本 */
	UFUNCTION(BlueprintPure, Category = "MoonLoop")
	FString GetMoonDayClockText() const;

	/** 计算在给定位置原地不动时，距离后方黑夜边界追上还剩多少秒（<=0 表示已落入黑夜） */
	UFUNCTION(BlueprintPure, Category = "Terminator")
	float GetRemainingSecondsBeforeNight(float WorldX) const;

	UFUNCTION(BlueprintPure, Category = "MoonLoop")
	EMoonLoopSegment GetSegmentAtX(float WorldX) const;

	UFUNCTION(BlueprintPure, Category = "MoonLoop")
	float GetLoopProgress(float WorldX) const;

	UFUNCTION(BlueprintPure, Category = "Facility")
	int32 CountFacilitiesOfType(EFacilityType Type) const;

	UFUNCTION(BlueprintCallable, Category = "Radio")
	void BroadcastRadioMessage(const FText& SenderName, const FText& MessageText);

	UFUNCTION(BlueprintCallable, Category = "Radio")
	bool TryAdvanceReisenStory(bool bForceByRelay = false);

	UFUNCTION(BlueprintCallable, Category = "Journal")
	void AddJournalEntry(const FText& Title, const FText& Content);

	UFUNCTION(BlueprintCallable, Category = "Save")
	bool SaveJourneyToDisk(AMoonTravelCharacter* Player);

	UFUNCTION(BlueprintCallable, Category = "Save")
	bool LoadJourneyFromDisk(AMoonTravelCharacter* Player);

	UFUNCTION(BlueprintCallable, Category = "Save")
	void ResetSaveSlot();

	static const FString SaveSlotName;

private:
	UPROPERTY()
	TWeakObjectPtr<ALunarRover> RegisteredRover;

	UPROPERTY()
	TWeakObjectPtr<AMoonRabbitCompanion> RegisteredCompanion;

	UPROPERTY()
	TWeakObjectPtr<AHomeDomeBase> RegisteredHomeDome;

	TArray<TWeakObjectPtr<ARoadFacility>> RegisteredFacilities;

	void GenerateCycleJournalEntry(int32 CompletedCycle);
};
