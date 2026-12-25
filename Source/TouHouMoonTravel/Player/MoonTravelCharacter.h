// Copyright TouHou MoonTravel. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Core/MoonTravelTypes.h"
#include "MoonTravelCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UStaticMeshComponent;
class UProceduralMeshComponent;
class ACampTentActor;

/**
 * 玩家角色（月面晨昏线拾荒者 / 房车司机）
 * 完整支持：
 * - 俯斜 2.5D 横版自由探索、上下车、拾荒、11 种路侧永久设施建造
 * - 驻车露营支帐篷 + 烤团子 + 情绪树洞倾诉 + 讲月光竹简故事
 * - 车厢微交互（盖毯子 / 换东方发饰 / 起雾车窗涂鸦）
 * - 铃瑚 & 清兰玉兔团子补给站兑换商店
 * - 一键“沉浸巡航挂机陪伴模式” & 本地存档/读档
 */
UCLASS()
class TOUHOUMOONTRAVEL_API AMoonTravelCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AMoonTravelCharacter();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Player|Inventory")
	FMoonInventory Inventory;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Player|State")
	bool bInRover = false;

	/** 沉浸式桌面挂机巡航陪伴模式 [Z] */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Player|State")
	bool bAmbientCruiseMode = false;

	/** 当前打开的交互菜单模式（情绪树洞 / 环月手账 / 团子商店 / 车厢微交互） */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Player|UI")
	EMoonMenuMode CurrentMenuMode = EMoonMenuMode::None;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Player|Thermal")
	float CurrentAmbientTempC = 22.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Player|Thermal")
	bool bInThermalProtection = true;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Player|Thermal")
	FString ThermalProtectionSource = TEXT("家园恒温穹顶");

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Player|Thermal")
	float SuitComfortPercent = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Player|Build")
	EFacilityType SelectedFacilityType = EFacilityType::ThermalBeacon;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Player|Journal")
	TArray<FPolaroidRecord> PolaroidAlbum;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Player|UI")
	FText LatestNoticeText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Player|UI")
	float NoticeTimer = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Player|UI")
	FText ContextInteractPrompt;

	void ApplyPlanarMoveInput(float RightX, float UpNegY);

	// ---- 核心交互动作 ----
	UFUNCTION(BlueprintCallable, Category = "Player|Action")
	void PrimaryInteract();

	UFUNCTION(BlueprintCallable, Category = "Player|Action")
	void ToggleEnterExitRover();

	UFUNCTION(BlueprintCallable, Category = "Player|Build")
	void CycleSelectedFacility();

	UFUNCTION(BlueprintCallable, Category = "Player|Build")
	void BuildSelectedFacility();

	UFUNCTION(BlueprintCallable, Category = "Player|Journal")
	void TakePolaroidPhoto(bool bFromStand = false);

	UFUNCTION(BlueprintCallable, Category = "Player|Home")
	void TryUpgradeHomeBase();

	UFUNCTION(BlueprintCallable, Category = "Player|Action")
	void CallRoverHorn();

	UFUNCTION(BlueprintCallable, Category = "Player|Companion")
	void InteractWithRabbit(bool bFeedDango);

	UFUNCTION(BlueprintCallable, Category = "Player|Companion")
	void ToggleRabbitFollow();

	UFUNCTION(BlueprintCallable, Category = "Player|Rover")
	void CycleRoverDriveMode();

	UFUNCTION(BlueprintCallable, Category = "Player|Rover")
	void NextRoverTape();

	// ---- 完整策划案进阶陪伴交互 ----
	/** 打开/关闭模态面板（自动切换鼠标显示与输入模式） */
	UFUNCTION(BlueprintCallable, Category = "Player|UI")
	void OpenMenuMode(EMoonMenuMode NewMode);

	UFUNCTION(BlueprintCallable, Category = "Player|UI")
	void CloseMenuMode();

	UFUNCTION(BlueprintCallable, Category = "Player|UI")
	void ToggleMenuMode(EMoonMenuMode TargetMode);

	/** 驻车露营 [V]：支起实体恒温帐篷 + 打开情绪树洞面板 */
	UFUNCTION(BlueprintCallable, Category = "Player|Camp")
	void ToggleCampTent();

	/** 在露营炉火上烤制月见团子（零惩罚治愈小料理） */
	UFUNCTION(BlueprintCallable, Category = "Player|Camp")
	void CookCampfireDango();

	/** 在情绪树洞倾诉玩家今日心情 */
	UFUNCTION(BlueprintCallable, Category = "Player|Camp")
	void ShareMoodAtCamp(EPlayerMoodTag Mood);

	/** 给小月兔讲一段月光竹简睡前故事 */
	UFUNCTION(BlueprintCallable, Category = "Player|Camp")
	void ReadBedtimeStoryAtCamp();

	/** 车厢微交互：帮小月兔盖毛毯 / 起雾车窗涂鸦 / 切换女儿头饰 */
	UFUNCTION(BlueprintCallable, Category = "Player|Cabin")
	void CabinTuckBlanket();

	UFUNCTION(BlueprintCallable, Category = "Player|Cabin")
	void CabinDoodleWindow();

	UFUNCTION(BlueprintCallable, Category = "Player|Cabin")
	void CabinCycleRabbitAccessory();

	/** 铃瑚 & 清兰玉兔团子补给站兑换接口 */
	UFUNCTION(BlueprintCallable, Category = "Player|Shop")
	void ShopBuyDangoPack();

	UFUNCTION(BlueprintCallable, Category = "Player|Shop")
	void ShopBuyAccessory(ERabbitAccessory Acc, int32 AlloyCost, int32 DriftCost);

	UFUNCTION(BlueprintCallable, Category = "Player|Shop")
	void ShopBuyRoverCharm(int32 CharmSlot);

	/** 开始场景按钮：新游戏 / 继续游戏 */
	UFUNCTION(BlueprintCallable, Category = "Player|System")
	void StartNewGameFromTitle();

	UFUNCTION(BlueprintCallable, Category = "Player|System")
	void ContinueGameFromTitle();

	/** 回家后再次出发前：选择让小月兔留在家里或跟着出去 */
	UFUNCTION(BlueprintCallable, Category = "Player|Companion")
	void ChooseRabbitOuting(bool bStayAtHome);

	/** 在家园范围内主动打开/切换启程安排面板 [K] */
	UFUNCTION(BlueprintCallable, Category = "Player|Companion")
	void OpenDepartureChoiceAtHome();

	/** 没有燃料（或想直接随晨昏线跑完本圈）时：一键跳过这段慢速跑圈时间回到家园 [X] */
	UFUNCTION(BlueprintCallable, Category = "Player|Rover")
	void SkipSlowLoopTime();

	/** 应急提炼燃料：消耗 1 份合金补充 +30% 燃料 */
	UFUNCTION(BlueprintCallable, Category = "Player|Rover")
	void RefuelFromAlloy();

	/** 在车厢面板直接加挂 1 号生活车厢 / 2 号温室燃料车厢 */
	UFUNCTION(BlueprintCallable, Category = "Player|Rover")
	void CraftAndAttachTrailer(int32 TrailerIndex);

	/** 一键切换“沉浸挂机巡航陪伴模式” [Z] */
	UFUNCTION(BlueprintCallable, Category = "Player|Ambient")
	void ToggleAmbientCruiseMode();

	/** 静音切换 [M] & 手动存档 [F5] / 读档 [F9] */
	UFUNCTION(BlueprintCallable, Category = "Player|System")
	void ToggleAudioMute();

	UFUNCTION(BlueprintCallable, Category = "Player|System")
	void ManualSaveGame();

	UFUNCTION(BlueprintCallable, Category = "Player|System")
	void ManualLoadGame();

	void ShowNotice(const FText& Msg, float Duration = 5.5f);

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UCameraComponent> FollowCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> PaperVisualRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> GroundShadowMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> SuitBodyMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> HelmetMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> BackpackMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UProceduralMeshComponent> PlayerPixelSprite;

	float FacingSignX = 1.0f;
	float WalkBobTime = 0.0f;

	UPROPERTY()
	TObjectPtr<ACampTentActor> ActiveCampTent;

	int32 StoryCursor = 0;

	void UpdateThermalState(float DeltaTime);
	void UpdateContextPrompt();
};
