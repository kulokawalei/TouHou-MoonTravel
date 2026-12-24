// Copyright TouHou MoonTravel. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/MoonTravelTypes.h"
#include "MoonRabbitCompanion.generated.h"

class UStaticMeshComponent;
class UPointLightComponent;
class UMaterialInstanceDynamic;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRabbitStageChanged, ERabbitGrowthStage, NewStage);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRabbitSpoke, FText, DialogueText);

/**
 * 小月兔女儿（核心情感陪伴与成长映射角色）
 * - 第 1 圈在静海旧港/玉兔遗迹路边等待被玩家发现并收养
 * - 随着环月圈数与陪伴互动，经历 幼兔期 -> 成长期 -> 少女期 三阶段真实成长
 * - 根据玩家的日常互动方式隐性塑造性格倾向（温柔倾听 / 元气巧手 / 沉静守候）
 * - 视野外时在指示箭头旁展示动态情感气泡，随成长阶段与距离产生不同台词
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

	/** 车厢墙壁上的身高刻痕 (cm) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rabbit|Growth")
	float HeightCm = 72.0f;

	/** 情感需求映射隐性分值 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rabbit|Personality")
	float TalkCareScore = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rabbit|Personality")
	float CoopExploreScore = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rabbit|Personality")
	float QuietCompanyScore = 0.0f;

	/** 当前是否在月球车里休息/看家（false 表示下车跟随玩家拾荒） */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rabbit|State")
	bool bStayingInRover = true;

	/** 最近一次说出的气泡台词 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rabbit|Dialogue")
	FText LatestBubbleText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rabbit|Dialogue")
	float BubbleDisplayTimer = 0.0f;

	UPROPERTY(BlueprintAssignable, Category = "Rabbit|Events")
	FOnRabbitStageChanged OnStageChanged;

	UPROPERTY(BlueprintAssignable, Category = "Rabbit|Events")
	FOnRabbitSpoke OnRabbitSpoke;

	/** 在路边废墟收养小月兔 */
	UFUNCTION(BlueprintCallable, Category = "Rabbit|Interaction")
	void AdoptRabbit();

	/** 摸耳朵 / 聊天 / 喂团子微交互（提升亲密度并偏向“温柔倾听”） */
	UFUNCTION(BlueprintCallable, Category = "Rabbit|Interaction")
	FText PetAndChat(bool bFeedDango);

	/** 切换跟随玩家下车拾荒 vs 留在车里泡茶看家（成长期起支持下车） */
	UFUNCTION(BlueprintCallable, Category = "Rabbit|Interaction")
	bool ToggleFollowPlayer();

	/** 记录共同拾荒/建造永久设施的经历（偏向“元气巧手”） */
	UFUNCTION(BlueprintCallable, Category = "Rabbit|Growth")
	void NotifyCoopAction(const FString& ActionName);

	/** 记录安静陪伴巡航的时间（偏向“沉静守候”） */
	void AddQuietCompanyTime(float DeltaSeconds);

	/** 绕月一圈回到家园时触发：量身高、检查是否进入下一成长阶段 */
	UFUNCTION(BlueprintCallable, Category = "Rabbit|Growth")
	void OnCycleCompleted(int32 NewCycleNumber);

	/** 获取当前主导的情感映射性格倾向 */
	UFUNCTION(BlueprintPure, Category = "Rabbit|Personality")
	ERabbitPersonalityBias GetPersonalityBias() const;

	/** 根据玩家与月球车的距离 + 小月兔当前阶段，生成视野外箭头的情感提示气泡 */
	UFUNCTION(BlueprintPure, Category = "Rabbit|Dialogue")
	FText GetOffscreenCalloutText(float DistanceToRover, float PlayerTempC) const;

	/** 响应玩家按下呼唤键（喇叭回应） */
	UFUNCTION(BlueprintCallable, Category = "Rabbit|Dialogue")
	FText GenerateHornReply();

	/** 生成拍立得背面的小月兔手写批注 */
	UFUNCTION(BlueprintPure, Category = "Rabbit|Dialogue")
	FText GeneratePhotoNote(EMoonLoopSegment Segment, bool bFromStand) const;

	/** 主动弹出一条气泡台词 */
	UFUNCTION(BlueprintCallable, Category = "Rabbit|Dialogue")
	void SayBubble(const FText& Text, float Duration = 6.5f);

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
	TObjectPtr<UStaticMeshComponent> RibbonMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UPointLightComponent> SoftAuraLight;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> BodyMatInst;

	float HopAnimTime = 0.0f;
	float IdleChatterTimer = 18.0f;

	void RefreshAppearanceForStage();
	void TryAdvanceGrowthStage(int32 CurrentCycle);
};
