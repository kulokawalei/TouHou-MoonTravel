// Copyright TouHou MoonTravel. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Core/MoonTravelTypes.h"
#include "MoonTravelCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UStaticMeshComponent;
class ALunarRover;

/**
 * 玩家角色（月面晨昏线拾荒者 / 房车司机）
 * - 镜头始终以玩家为中心（俯斜横版卷轴视角，上车平滑拉远，下车拉近）
 * - 可自由上下车，在公路上下两侧（白线范围内）探索拾荒、建造永久设施
 * - 实时检测晨昏线温度，离开载具或灯塔太远会触发温和的低温/高温提示
 */
UCLASS()
class TOUHOUMOONTRAVEL_API AMoonTravelCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AMoonTravelCharacter();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	/** 玩家物资背包 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Player|Inventory")
	FMoonInventory Inventory;

	/** 玩家当前是否在月球车内 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Player|State")
	bool bInRover = false;

	/** 当前所处位置的环境温度 (°C) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Player|Thermal")
	float CurrentAmbientTempC = 22.0f;

	/** 当前是否处于恒温保护圈内（家园/月球车/暖阳灯塔） */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Player|Thermal")
	bool bInThermalProtection = true;

	/** 保护源名称 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Player|Thermal")
	FString ThermalProtectionSource = TEXT("家园恒温穹顶");

	/** 宇航服热舒适度 (0~100，离开宜居带缓慢下降，回保护圈迅速回满) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Player|Thermal")
	float SuitComfortPercent = 100.0f;

	/** 当前选中的待建路侧设施类型 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Player|Build")
	EFacilityType SelectedFacilityType = EFacilityType::ThermalBeacon;

	/** 旅途拍立得手账照片记录 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Player|Journal")
	TArray<FPolaroidRecord> PolaroidAlbum;

	/** 最近一条系统/拾荒/建造提示消息 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Player|UI")
	FText LatestNoticeText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Player|UI")
	float NoticeTimer = 0.0f;

	/** 当前最靠近的可交互提示文本（显示在屏幕正下方） */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Player|UI")
	FText ContextInteractPrompt;

	/** 移动输入（屏幕方向：Right = +X 沿公路向右，Up = -Y 向地图上方） */
	void ApplyPlanarMoveInput(float RightX, float UpNegY);

	/** 上下文交互 [E]：按优先级依次检测 收养小月兔 -> 拾取附近废品 -> 设施交互 -> 上下月球车 */
	UFUNCTION(BlueprintCallable, Category = "Player|Action")
	void PrimaryInteract();

	/** 切换上下月球车 */
	UFUNCTION(BlueprintCallable, Category = "Player|Action")
	void ToggleEnterExitRover();

	/** 切换待建造的永久路侧设施 [Tab] */
	UFUNCTION(BlueprintCallable, Category = "Player|Build")
	void CycleSelectedFacility();

	/** 在当前位置建造选中的路侧永久设施 [F] */
	UFUNCTION(BlueprintCallable, Category = "Player|Build")
	void BuildSelectedFacility();

	/** 拍一张拍立得照片 [P] */
	UFUNCTION(BlueprintCallable, Category = "Player|Journal")
	void TakePolaroidPhoto(bool bFromStand = false);

	/** 尝试在家园穹顶附近升级家园 [U] */
	UFUNCTION(BlueprintCallable, Category = "Player|Home")
	void TryUpgradeHomeBase();

	/** 呼唤键 [H]：触发月球车闪灯鸣笛与小月兔回应 */
	UFUNCTION(BlueprintCallable, Category = "Player|Action")
	void CallRoverHorn();

	/** 抚摸/聊天 [T] 或喂食月见团子 [Y] */
	UFUNCTION(BlueprintCallable, Category = "Player|Companion")
	void InteractWithRabbit(bool bFeedDango);

	/** 切换小月兔下车伴行 / 车内看家 [G] */
	UFUNCTION(BlueprintCallable, Category = "Player|Companion")
	void ToggleRabbitFollow();

	/** 切换载具三档巡航 [Q] */
	UFUNCTION(BlueprintCallable, Category = "Player|Rover")
	void CycleRoverDriveMode();

	/** 切换东方车载磁带 [R] */
	UFUNCTION(BlueprintCallable, Category = "Player|Rover")
	void NextRoverTape();

	/** 弹出一条提示消息 */
	void ShowNotice(const FText& Msg, float Duration = 5.0f);

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UCameraComponent> FollowCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> SuitBodyMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> HelmetMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> BackpackMesh;

	void UpdateThermalState(float DeltaTime);
	void UpdateContextPrompt();
};
