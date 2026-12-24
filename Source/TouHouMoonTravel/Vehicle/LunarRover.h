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

	/** 慢速伴行速度 (cm/s) —— 与 12 分钟月球日晨昏线 (50 cm/s) 1:1 完美同速！ */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rover|Drive")
	float SlowFollowSpeed = 50.0f;

	/** 正常巡航速度 (cm/s) —— 可迅速追上移动中的晨昏线或超前停在宜居带前缘慢慢收集 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rover|Drive")
	float CruiseSpeed = 540.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rover|Drive")
	float ManualThrottleInput = 0.0f;

	/** 是否已解锁车载外部温度带（最开始为 false，车不提供温度带！） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rover|Thermal")
	bool bHasThermalField = false;

	/** 解锁后的恒温保护带半径 (cm)，初始为 0 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rover|Thermal")
	float ThermalFieldRadius = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rover|Power")
	float BatteryPercent = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rover|Power")
	float MaxBatteryPercent = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rover|Power")
	float BatteryDrainPerSec = 0.22f;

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

	UFUNCTION(BlueprintCallable, Category = "Rover|Power")
	void RechargeBattery(float Amount = 100.0f);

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

	void UpdateVisuals(float DeltaTime);
};
