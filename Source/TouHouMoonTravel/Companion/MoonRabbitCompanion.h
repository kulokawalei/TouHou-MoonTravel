// Copyright TouHou MoonTravel. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/MoonTravelTypes.h"
#include "MoonRabbitCompanion.generated.h"

class UStaticMeshComponent;
class UProceduralMeshComponent;
class UPointLightComponent;
class UMaterialInstanceDynamic;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRabbitStageChanged, ERabbitGrowthStage, NewStage);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRabbitSpoke, FText, DialogueText);

/**
 * 小月兔女儿（核心情感陪伴与成长映射角色）：
 * - 三阶段成长：幼兔期 -> 成长期 -> 少女期（体型、耳朵比例、服饰配色真实变化）
 * - 车厢身高刻痕记录、副驾打瞌睡与盖毛毯守候、4 种东方头饰穿戴可视化
 * - 情绪树洞深度回应 + 跨圈/跨次登录长期情绪记忆
 * - 隐性性格塑形（温柔倾听 / 元气巧手 / 沉静守候）
 */
UCLASS()
class TOUHOUMOONTRAVEL_API AMoonRabbitCompanion : public AActor
{
	GENERATED_BODY()

public:
	AMoonRabbitCompanion();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rabbit|Identity")
	FText RabbitName = FText::FromString(TEXT("小月兔 · 露娜"));

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rabbit|Growth")
	ERabbitGrowthStage GrowthStage = ERabbitGrowthStage::NotFound;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rabbit|Growth")
	int32 AffectionPoints = 0;

	/** 小月兔当前心情值 (0~100)：独自留在家里会随玩家外出时间逐渐下降，陪她出门/摸头/喂团子恢复 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rabbit|Emotion")
	float MoodPercent = 100.0f;

	/** 独自留守在家时，玩家每外出 60 秒扣除的心情点数 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rabbit|Emotion")
	float AwayMoodDecayPerMinute = 7.5f;

	/** 当前是否被安排留在家里看家（true=留在家园穹顶守候省油但会想念掉心情；false=跟着出去增油耗与补给消耗） */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rabbit|State")
	bool bStayingAtHome = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rabbit|Growth")
	float HeightCm = 72.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rabbit|Growth")
	TArray<FHeightMarkRecord> HeightMarks;

	/** 隐性情感需求映射分值 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rabbit|Personality")
	float TalkCareScore = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rabbit|Personality")
	float CoopExploreScore = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rabbit|Personality")
	float QuietCompanyScore = 0.0f;

	/** 当前穿戴与已解锁的东方风味头饰 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rabbit|Outfit")
	ERabbitAccessory EquippedAccessory = ERabbitAccessory::None;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rabbit|Outfit")
	TArray<ERabbitAccessory> UnlockedAccessories;

	/** 巡航久了会进入副驾打瞌睡状态，等待玩家轻手轻脚帮她盖上毛毯 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rabbit|State")
	bool bIsSleepy = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rabbit|State")
	bool bBlanketTucked = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rabbit|State")
	bool bStayingInRover = true;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rabbit|Dialogue")
	FText LatestBubbleText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rabbit|Dialogue")
	float BubbleDisplayTimer = 0.0f;

	UPROPERTY(BlueprintAssignable, Category = "Rabbit|Events")
	FOnRabbitStageChanged OnStageChanged;

	UPROPERTY(BlueprintAssignable, Category = "Rabbit|Events")
	FOnRabbitSpoke OnRabbitSpoke;

	UFUNCTION(BlueprintCallable, Category = "Rabbit|Interaction")
	void AdoptRabbit();

	UFUNCTION(BlueprintCallable, Category = "Rabbit|Interaction")
	FText PetAndChat(bool bFeedDango);

	/** 车厢微交互：给打瞌睡或休息中的小月兔盖上毛毯（进入安静守候模式） */
	UFUNCTION(BlueprintCallable, Category = "Rabbit|Interaction")
	FText TuckBlanket();

	/** 解锁并穿戴东方风味头饰 */
	UFUNCTION(BlueprintCallable, Category = "Rabbit|Outfit")
	void UnlockAccessory(ERabbitAccessory Acc);

	UFUNCTION(BlueprintCallable, Category = "Rabbit|Outfit")
	FText EquipNextUnlockedAccessory();

	UFUNCTION(BlueprintCallable, Category = "Rabbit|Outfit")
	void EquipAccessory(ERabbitAccessory Acc);

	/** 露营情绪树洞：回应玩家的真实心情并记住它 */
	UFUNCTION(BlueprintCallable, Category = "Rabbit|Emotion")
	FText RespondToPlayerMood(EPlayerMoodTag Mood);

	/** 露营睡前故事：讲一段《竹取物语》或永远亭月光竹简故事 */
	UFUNCTION(BlueprintCallable, Category = "Rabbit|Emotion")
	FText ListenToBedtimeStory(int32 StoryIndex);

	UFUNCTION(BlueprintCallable, Category = "Rabbit|Interaction")
	bool ToggleFollowPlayer();

	UFUNCTION(BlueprintCallable, Category = "Rabbit|Growth")
	void NotifyCoopAction(const FString& ActionName);

	void AddQuietCompanyTime(float DeltaSeconds);

	UFUNCTION(BlueprintCallable, Category = "Rabbit|Growth")
	void OnCycleCompleted(int32 NewCycleNumber);

	UFUNCTION(BlueprintPure, Category = "Rabbit|Personality")
	ERabbitPersonalityBias GetPersonalityBias() const;

	UFUNCTION(BlueprintPure, Category = "Rabbit|Dialogue")
	FText GetOffscreenCalloutText(float DistanceToRover, float PlayerTempC) const;

	UFUNCTION(BlueprintCallable, Category = "Rabbit|Dialogue")
	FText GenerateHornReply();

	UFUNCTION(BlueprintPure, Category = "Rabbit|Dialogue")
	FText GeneratePhotoNote(EMoonLoopSegment Segment, bool bFromStand) const;

	UFUNCTION(BlueprintCallable, Category = "Rabbit|Dialogue")
	void SayBubble(const FText& Text, float Duration = 6.5f);

	/** 启程前选择：安排小月兔留在家里，或带着她一起出门旅行 */
	UFUNCTION(BlueprintCallable, Category = "Rabbit|State")
	FText SetStayingAtHome(bool bStayHome);

	/** 调整小月兔心情值 */
	UFUNCTION(BlueprintCallable, Category = "Rabbit|Emotion")
	void AdjustMood(float DeltaMood);

	/** 根据玩家外出持续秒数（含跳过慢速跑圈的耗时）扣减留家小月兔的心情值，返回本次扣除点数 */
	UFUNCTION(BlueprintCallable, Category = "Rabbit|Emotion")
	float ApplyAwayTimeMoodDecay(float AwaySeconds);

	/** 点【新游戏】时重置小月兔回静海旧港废墟等待初遇 */
	UFUNCTION(BlueprintCallable, Category = "Rabbit|State")
	void ResetToWildNotFound(const FVector& WildLocation);

	/** 从存档恢复全部成长与情绪记忆状态 */
	void ApplyLoadedState(
		ERabbitGrowthStage InStage,
		int32 InAffection,
		float InHeightCm,
		float InTalk,
		float InCoop,
		float InQuiet,
		ERabbitAccessory InEquipped,
		const TArray<ERabbitAccessory>& InUnlocked,
		const TArray<FHeightMarkRecord>& InMarks,
		EPlayerMoodTag LastMood,
		float InMoodPercent = 100.0f,
		bool bInStayingAtHome = false
	);

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> RootScene;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> BodyMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> HeadMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> LeftEarMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> RightEarMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> AccessoryMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> BlanketMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UProceduralMeshComponent> RabbitPixelSprite;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UPointLightComponent> SoftAuraLight;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> BodyMatInst;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> AccessoryMatInst;

	float HopAnimTime = 0.0f;
	float IdleChatterTimer = 18.0f;
	float SleepyAccumSec = 0.0f;
	bool bGreetedReturningPlayer = false;
	int32 CurrentInteriorSpotIndex = 0;
	float InteriorWanderTimer = 9.0f;
	float InteriorLocalOffsetX = 455.0f;
	float InteriorLocalOffsetZ = 232.0f;
	float FacingSignX = 1.0f;

	void RefreshAppearanceForStage();
	void RefreshAccessoryVisual();
	void TryAdvanceGrowthStage(int32 CurrentCycle);
	void RecordHeightMark(int32 CycleNum, const FString& RemarkStr);
};
