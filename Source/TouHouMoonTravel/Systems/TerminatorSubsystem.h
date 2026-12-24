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
class AOrionTouhouEncounter;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMoonCycleCompleted, int32, NewCycleNumber);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnRadioBroadcastReceived, FText, SenderName, FText, MessageText);

/**
 * 月球晨昏线全局子系统：
 * - 管理环月闭环长度、晨昏线温度场分布、5大特色路段、圈数循环
 * - 管理永久路侧设施注册与跨圈收获
 * - 管理铃仙 5 幕跨星球电波剧情链、秘封俱乐部电波与所有电波归档
 * - 管理自动生成环月手账、情绪长期记忆与完整本地存档/读档
 */
UCLASS()
class TOUHOUMOONTRAVEL_API UTerminatorSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MoonLoop")
	float LoopLength = 25000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MoonLoop")
	float MapHalfWidthY = 2600.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terminator")
	float TerminatorSafeHalfWidthX = 1800.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terminator")
	float BaseSafeRangeY = 1250.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "MoonLoop")
	int32 CurrentCycle = 1;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Terminator")
	float TerminatorCenterX = 800.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terminator")
	float ComfortableTempC = 22.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terminator")
	float DayExtremeTempC = 120.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terminator")
	float NightExtremeTempC = -180.0f;

	/** 玩家上一次在情绪树洞倾诉的心情（跨圈/跨次登录持久记忆！） */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Memory")
	EPlayerMoodTag LastRecordedMood = EPlayerMoodTag::None;

	/** 已解锁的《竹取物语》等月光竹简睡前故事数 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Story")
	int32 BambooStoriesUnlocked = 1;

	/** 铃仙 5 幕跨星球电波剧情进度 (0~5) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Story")
	int32 ReisenStoryProgress = 0;

	/** 是否已邂逅秘封俱乐部残影 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Story")
	bool bMetSecretSealingClub = false;

	/** 环月成长手账日记 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Journal")
	TArray<FJournalEntry> JournalEntries;

	/** 所有已收到的东方跨星球电波/便签归档 */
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

	UFUNCTION(BlueprintCallable, Category = "Terminator")
	void UpdateTerminatorCenter(float NewCenterX);

	UFUNCTION(BlueprintCallable, Category = "MoonLoop")
	void CompleteMoonCycle();

	UFUNCTION(BlueprintPure, Category = "Terminator")
	float EvaluateTemperatureAtLocation(const FVector& WorldLocation, bool& bOutProtected, FString& OutProtectionSource) const;

	UFUNCTION(BlueprintPure, Category = "MoonLoop")
	EMoonLoopSegment GetSegmentAtX(float WorldX) const;

	UFUNCTION(BlueprintPure, Category = "MoonLoop")
	float GetLoopProgress(float WorldX) const;

	UFUNCTION(BlueprintPure, Category = "Facility")
	int32 CountFacilitiesOfType(EFacilityType Type) const;

	UFUNCTION(BlueprintCallable, Category = "Radio")
	void BroadcastRadioMessage(const FText& SenderName, const FText& MessageText);

	/** 推进下一幕铃仙跨星球电波剧情（共 5 幕，可由圈数或中继天线触发） */
	UFUNCTION(BlueprintCallable, Category = "Radio")
	bool TryAdvanceReisenStory(bool bForceByRelay = false);

	/** 记录一条手账日记 */
	UFUNCTION(BlueprintCallable, Category = "Journal")
	void AddJournalEntry(const FText& Title, const FText& Content);

	/** 持久化存档 / 读档 / 重置 */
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
