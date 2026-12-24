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

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMoonCycleCompleted, int32, NewCycleNumber);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnRadioBroadcastReceived, FText, SenderName, FText, MessageText);

/**
 * 月球晨昏线全局子系统：
 * 管理环月闭环长度、晨昏线温度场分布、5大特色路段、圈数循环及沿途永久设施注册。
 */
UCLASS()
class TOUHOUMOONTRAVEL_API UTerminatorSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/** 环月一周总长度 (cm)，MVP 默认 25000 (250m) 方便在编辑器内快速体验完整闭环 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MoonLoop")
	float LoopLength = 25000.0f;

	/** 地图上下纵深半宽 (cm)，概念图中白线范围为 [-MapHalfWidthY, +MapHalfWidthY] */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MoonLoop")
	float MapHalfWidthY = 2600.0f;

	/** 晨昏线沿 X 轴的宜居带半宽 (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terminator")
	float TerminatorSafeHalfWidthX = 1800.0f;

	/** 晨昏线沿 Y 轴无灯塔覆盖时的默认安全距离 (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terminator")
	float BaseSafeRangeY = 1250.0f;

	/** 当前完成的环月圈数（从第 1 圈开始） */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "MoonLoop")
	int32 CurrentCycle = 1;

	/** 当前晨昏线中心 X 坐标（跟随载具并保持在环月范围内） */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Terminator")
	float TerminatorCenterX = 800.0f;

	/** 舒适温度 (°C) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terminator")
	float ComfortableTempC = 22.0f;

	/** 太阳直射白昼极限温度 (°C) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terminator")
	float DayExtremeTempC = 120.0f;

	/** 黑夜阴影极限温度 (°C) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terminator")
	float NightExtremeTempC = -180.0f;

	/** 每跑完一圈回到家园时广播 */
	UPROPERTY(BlueprintAssignable, Category = "MoonLoop")
	FOnMoonCycleCompleted OnCycleCompleted;

	/** 接收到东方角色电波（铃仙/秘封俱乐部/铃瑚清兰）时广播 */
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

	/** 更新晨昏线中心位置 */
	UFUNCTION(BlueprintCallable, Category = "Terminator")
	void UpdateTerminatorCenter(float NewCenterX);

	/** 完成一圈环月回归家园 */
	UFUNCTION(BlueprintCallable, Category = "MoonLoop")
	void CompleteMoonCycle();

	/** 计算任意世界坐标处的环境温度 (°C)，同时返回是否受载具/家园/灯塔恒温保护 */
	UFUNCTION(BlueprintPure, Category = "Terminator")
	float EvaluateTemperatureAtLocation(const FVector& WorldLocation, bool& bOutProtected, FString& OutProtectionSource) const;

	/** 判断给定 X 坐标属于 5 大环月路段中的哪一段 */
	UFUNCTION(BlueprintPure, Category = "MoonLoop")
	EMoonLoopSegment GetSegmentAtX(float WorldX) const;

	/** 获取环月进度 [0.0, 1.0] */
	UFUNCTION(BlueprintPure, Category = "MoonLoop")
	float GetLoopProgress(float WorldX) const;

	/** 获取当前已建造的特定类型设施数量 */
	UFUNCTION(BlueprintPure, Category = "Facility")
	int32 CountFacilitiesOfType(EFacilityType Type) const;

	/** 发送一条跨星球/路侧电波消息到 HUD */
	UFUNCTION(BlueprintCallable, Category = "Radio")
	void BroadcastRadioMessage(const FText& SenderName, const FText& MessageText);

private:
	UPROPERTY()
	TWeakObjectPtr<ALunarRover> RegisteredRover;

	UPROPERTY()
	TWeakObjectPtr<AMoonRabbitCompanion> RegisteredCompanion;

	UPROPERTY()
	TWeakObjectPtr<AHomeDomeBase> RegisteredHomeDome;

	TArray<TWeakObjectPtr<ARoadFacility>> RegisteredFacilities;
};
