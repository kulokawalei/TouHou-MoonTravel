// Copyright TouHou MoonTravel. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/MoonTravelTypes.h"
#include "LunarRover.generated.h"

class UStaticMeshComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRoverDriveModeChanged, EVehicleDriveMode, NewMode);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRoverHornHonked, FText, CompanionReply);

/**
 * 2D 扁平占位美术月面探索车（对应手绘概念图中的青蓝色载具）：
 * - 沿红线 (Y=0) 行驶，慢速伴行正好与移动中的晨昏线同速！
 * - 初始不提供外部温度带 (bHasThermalField = false)，需回家园建设 Lv.1 恒温核心后解锁车载温度带！
 * - 驶过 LoopLength 后绕回 X=0 家园穹顶，触发完成一圈事件
 */
UCLASS()
class TOUHOUMOONTRAVEL_API ALunarRover : public AActor
{
	GENERATED_BODY()

public:
	ALunarRover();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rover|Drive")
	EVehicleDriveMode DriveMode = EVehicleDriveMode::Stopped;

	/** 随线同速 (cm/s) —— 无燃料时的保底速度，与晨昏线移速 (50 cm/s) 完全一致且 0 油耗 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rover|Drive")
	float SyncSpeed = 50.0f;

	/** 标准巡航速度 (cm/s) —— 中等油耗 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rover|Drive")
	float CruiseSpeed = 360.0f;

	/** 全速疾驰速度 (cm/s) —— 高油耗、跑得最快 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rover|Drive")
	float BoostSpeed = 640.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rover|Drive")
	float ManualThrottleInput = 0.0f;

	/** 是否已解锁车载外部温度带（最开始为 false，车不提供温度带！） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rover|Thermal")
	bool bHasThermalField = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rover|Thermal")
	float ThermalFieldRadius = 0.0f;

	/** 燃料余量 (0~100)：燃料消耗越快跑得越快；燃料归 0 时强制只能保持与晨昏线同速 (50 cm/s) 跑圈 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rover|Fuel")
	float FuelPercent = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rover|Fuel")
	float MaxFuelPercent = 100.0f;

	/** 当前实时燃料消耗速率 (单位/秒)，供 HUD 直观展示 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rover|Fuel")
	float CurrentFuelBurnRate = 0.0f;

	/** 带着小月兔出门时的燃料消耗倍率 (+45% 车厢维生与载重消耗) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rover|Fuel")
	float RabbitCompanionFuelMultiplier = 1.45f;

	/** 带着小月兔出门时，每隔多少秒消耗 1 份旅途补给资源（优先吃 1 颗月见团子，其次 1 份合金维护） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rover|Fuel")
	float CompanionSupplyIntervalSec = 45.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rover|Radio")
	int32 CurrentTapeIndex = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rover|Radio")
	int32 UnlockedTapeCount = 5;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rover|Radio")
	TArray<FText> TapePlaylist;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rover|Decoration")
	bool bHasTeruTeruCharm = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rover|Decoration")
	bool bHasMiniBroomCharm = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rover|Decoration")
	bool bHasWindChimeCharm = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rover|Decoration")
	FText LatestWindowDoodle = FText::FromString(TEXT("空白雾气车窗"));

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rover|State")
	bool bPlayerInside = false;

	UPROPERTY(BlueprintAssignable, Category = "Rover|Events")
	FOnRoverDriveModeChanged OnDriveModeChanged;

	UPROPERTY(BlueprintAssignable, Category = "Rover|Events")
	FOnRoverHornHonked OnHornHonked;

	UFUNCTION(BlueprintCallable, Category = "Rover|Drive")
	void SetDriveMode(EVehicleDriveMode NewMode);

	UFUNCTION(BlueprintCallable, Category = "Rover|Drive")
	void CycleDriveMode();

	UFUNCTION(BlueprintCallable, Category = "Rover|Radio")
	FText NextCassetteTape();

	UFUNCTION(BlueprintCallable, Category = "Rover|Radio")
	FText UnlockNextHiddenTape();

	UFUNCTION(BlueprintPure, Category = "Rover|Radio")
	FText GetCurrentTapeTitle() const;

	UFUNCTION(BlueprintCallable, Category = "Rover|Interaction")
	void TriggerHornCall();

	UFUNCTION(BlueprintCallable, Category = "Rover|Interaction")
	FText DoodleOnFoggyWindow();

	UFUNCTION(BlueprintCallable, Category = "Rover|Fuel")
	void Refuel(float Amount = 100.0f);

	UFUNCTION(BlueprintPure, Category = "Rover|Fuel")
	bool IsOutOfFuel() const { return FuelPercent <= 0.1f; }

	/** 带着小月兔出门时是否处于额外油耗/补给消耗状态 */
	UFUNCTION(BlueprintPure, Category = "Rover|Fuel")
	bool IsCarryingRabbitOutdoors() const;

	/** 解锁或扩大车载恒温保护带（家园升级后才开始提供温度带！） */
	UFUNCTION(BlueprintCallable, Category = "Rover|Thermal")
	void UpgradeThermalField(float TargetOrBonusRadius);

	UFUNCTION(BlueprintCallable, Category = "Rover|Decoration")
	void RefreshCharmsAndThermalVisual();

	UFUNCTION(BlueprintPure, Category = "Rover|Thermal")
	bool HasThermalField() const { return bHasThermalField && ThermalFieldRadius > 1.0f; }

	UFUNCTION(BlueprintPure, Category = "Rover|Thermal")
	float GetThermalFieldRadius() const { return bHasThermalField ? ThermalFieldRadius : 0.0f; }

	UFUNCTION(BlueprintPure, Category = "Rover|Interaction")
	FVector GetExitLocation() const;

	UFUNCTION(BlueprintPure, Category = "Rover|Interaction")
	FVector GetPassengerSeatWorldLocation() const;

	UFUNCTION(BlueprintPure, Category = "Rover|Drive")
	float GetCurrentSpeed() const { return CurrentSpeed; }

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> RootScene;

	/** 2D 扁平占位美术组件（顶视极简剪影） */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> BodySprite2D;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> RoofWindow2D;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Windshield2D;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> YinYangSpare2D;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> HeadlightBeam2D;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> TeruTeruCharm2D;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> MiniBroomCharm2D;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> WindChimeCharm2D;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> FrontWheel2D;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> RearWheel2D;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> ThermalRing2D;

	float CurrentSpeed = 0.0f;
	float HornFlashTimer = 0.0f;
	int32 DoodleCounter = 0;
	float CompanionSupplyTimer = 0.0f;
	bool bNotifiedOutOfFuel = false;

	void UpdateVisuals(float DeltaTime);
};
