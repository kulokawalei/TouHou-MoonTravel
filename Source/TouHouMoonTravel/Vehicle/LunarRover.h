// Copyright TouHou MoonTravel. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/MoonTravelTypes.h"
#include "LunarRover.generated.h"

class UStaticMeshComponent;
class UPointLightComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRoverDriveModeChanged, EVehicleDriveMode, NewMode);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRoverHornHonked, FText, CompanionReply);

/**
 * 月面恒温探索车（沿概念图中“红线”行驶的移动小家）
 * - 严格沿 Y=0 环月轨道行驶，支持 停车/慢速伴行/正常巡航 三档状态
 * - 自带恒温保护力场、蓄电池、8 盘可解锁东方改编磁带机、车内 3 种东方挂件可视化与车窗涂鸦互动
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

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rover|Drive")
	EVehicleDriveMode DriveMode = EVehicleDriveMode::Stopped;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rover|Drive")
	float SlowFollowSpeed = 240.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rover|Drive")
	float CruiseSpeed = 680.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rover|Drive")
	float ManualThrottleInput = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rover|Thermal")
	float ThermalFieldRadius = 760.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rover|Power")
	float BatteryPercent = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rover|Power")
	float MaxBatteryPercent = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rover|Power")
	float BatteryDrainPerSec = 0.25f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rover|Radio")
	int32 CurrentTapeIndex = 0;

	/** 当前已解锁磁带数（初始 5 盘，通过邂逅秘封俱乐部/拾荒解锁至 8 盘） */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rover|Radio")
	int32 UnlockedTapeCount = 5;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rover|Radio")
	TArray<FText> TapePlaylist;

	/** 车内/车顶东方挂件装饰（实体模型可见！） */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rover|Decoration")
	bool bHasTeruTeruCharm = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rover|Decoration")
	bool bHasMiniBroomCharm = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rover|Decoration")
	bool bHasWindChimeCharm = false;

	/** 最近一次在起雾车窗上的涂鸦名称 */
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

	/** 解锁隐藏东方磁带（如秘封俱乐部观测站磁带） */
	UFUNCTION(BlueprintCallable, Category = "Rover|Radio")
	FText UnlockNextHiddenTape();

	UFUNCTION(BlueprintPure, Category = "Rover|Radio")
	FText GetCurrentTapeTitle() const;

	UFUNCTION(BlueprintCallable, Category = "Rover|Interaction")
	void TriggerHornCall();

	/** 在起雾车窗上涂鸦（毛玉 / 阴阳玉 / 蓝地球 / 兔耳），触发女儿可爱评价 */
	UFUNCTION(BlueprintCallable, Category = "Rover|Interaction")
	FText DoodleOnFoggyWindow();

	UFUNCTION(BlueprintCallable, Category = "Rover|Power")
	void RechargeBattery(float Amount = 100.0f);

	UFUNCTION(BlueprintCallable, Category = "Rover|Thermal")
	void UpgradeThermalField(float BonusRadius);

	/** 刷新车内挂件与恒温罩视觉 */
	UFUNCTION(BlueprintCallable, Category = "Rover|Decoration")
	void RefreshCharmsAndThermalVisual();

	UFUNCTION(BlueprintPure, Category = "Rover|Thermal")
	float GetThermalFieldRadius() const { return ThermalFieldRadius; }

	UFUNCTION(BlueprintPure, Category = "Rover|Interaction")
	FVector GetExitLocation() const;

	UFUNCTION(BlueprintPure, Category = "Rover|Interaction")
	FVector GetPassengerSeatWorldLocation() const;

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
	TObjectPtr<UStaticMeshComponent> TeruTeruCharmMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> MiniBroomCharmMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> WindChimeCharmMesh;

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
	int32 DoodleCounter = 0;

	void UpdateVisuals(float DeltaTime);
};
