// Copyright TouHou MoonTravel. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/MoonTravelTypes.h"
#include "LunarRover.generated.h"

class UStaticMeshComponent;
class UPointLightComponent;
class USpotLightComponent;
class UMaterialInstanceDynamic;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRoverDriveModeChanged, EVehicleDriveMode, NewMode);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRoverHornHonked, FText, CompanionReply);

/**
 * 月面恒温探索车（沿概念图中“红线”行驶的移动小家）
 * 特点：
 * - 严格沿 Y=0 环月轨道行驶，支持 停车/慢速伴行/正常巡航 三档状态
 * - 自带恒温保护力场、蓄电池与东方风格磁带机
 * - 驶过 LoopLength 后无缝绕回 X=0 家园穹顶，触发完成一圈事件
 */
UCLASS()
class TOUHOUMOONTRAVEL_API ALunarRover : public AActor
{
	GENERATED_BODY()

public:
	ALunarRover();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	/** 当前巡航档位 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rover|Drive")
	EVehicleDriveMode DriveMode = EVehicleDriveMode::Stopped;

	/** 慢速伴行速度 (cm/s) —— 方便玩家下车边走边拾荒 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rover|Drive")
	float SlowFollowSpeed = 240.0f;

	/** 正常巡航速度 (cm/s) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rover|Drive")
	float CruiseSpeed = 680.0f;

	/** 玩家亲自驾驶时的手动加速倍率 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rover|Drive")
	float ManualThrottleInput = 0.0f;

	/** 恒温保护力场半径 (cm)，可通过家园升级扩大 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rover|Thermal")
	float ThermalFieldRadius = 760.0f;

	/** 当前电量 (0~100) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rover|Power")
	float BatteryPercent = 100.0f;

	/** 最大电量 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rover|Power")
	float MaxBatteryPercent = 100.0f;

	/** 巡航每秒耗电（极低，主打治愈而非折磨） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rover|Power")
	float BatteryDrainPerSec = 0.25f;

	/** 当前磁带索引 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rover|Radio")
	int32 CurrentTapeIndex = 0;

	/** 车载东方改编磁带歌单 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rover|Radio")
	TArray<FText> TapePlaylist;

	/** 玩家当前是否在车内 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rover|State")
	bool bPlayerInside = false;

	UPROPERTY(BlueprintAssignable, Category = "Rover|Events")
	FOnRoverDriveModeChanged OnDriveModeChanged;

	UPROPERTY(BlueprintAssignable, Category = "Rover|Events")
	FOnRoverHornHonked OnHornHonked;

	/** 设置巡航档位 */
	UFUNCTION(BlueprintCallable, Category = "Rover|Drive")
	void SetDriveMode(EVehicleDriveMode NewMode);

	/** 循环切换三档模式（停车 -> 慢速伴行 -> 正常巡航） */
	UFUNCTION(BlueprintCallable, Category = "Rover|Drive")
	void CycleDriveMode();

	/** 切换下一盘东方风格车载磁带 */
	UFUNCTION(BlueprintCallable, Category = "Rover|Radio")
	FText NextCassetteTape();

	UFUNCTION(BlueprintPure, Category = "Rover|Radio")
	FText GetCurrentTapeTitle() const;

	/** 响应玩家的【呼唤键】：闪烁温暖车灯并让小月兔回复 */
	UFUNCTION(BlueprintCallable, Category = "Rover|Interaction")
	void TriggerHornCall();

	/** 充能（如经过月昼蓄能桩或回到家园） */
	UFUNCTION(BlueprintCallable, Category = "Rover|Power")
	void RechargeBattery(float Amount = 100.0f);

	/** 扩大恒温罩半径（家园科技升级） */
	UFUNCTION(BlueprintCallable, Category = "Rover|Thermal")
	void UpgradeThermalField(float BonusRadius);

	UFUNCTION(BlueprintPure, Category = "Rover|Thermal")
	float GetThermalFieldRadius() const { return ThermalFieldRadius; }

	/** 获取玩家下车位置（车门南侧） */
	UFUNCTION(BlueprintPure, Category = "Rover|Interaction")
	FVector GetExitLocation() const;

	/** 获取小月兔在车内的副驾锚点 */
	UFUNCTION(BlueprintPure, Category = "Rover|Interaction")
	FVector GetPassengerSeatWorldLocation() const;

	/** 获取当前瞬时行驶速度 */
	UFUNCTION(BlueprintPure, Category = "Rover|Drive")
	float GetCurrentSpeed() const { return CurrentSpeed; }

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> RootScene;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> ChassisMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> CabinMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> YinYangSpareTireMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> ThermalRingMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UPointLightComponent> WarmCabinLight;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UPointLightComponent> HeadlightGlow;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> WheelMeshes;

	float CurrentSpeed = 0.0f;
	float HornFlashTimer = 0.0f;

	void UpdateVisuals(float DeltaTime);
};
