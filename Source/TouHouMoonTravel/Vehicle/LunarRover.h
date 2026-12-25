// Copyright TouHou MoonTravel. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/MoonTravelTypes.h"
#include "LunarRover.generated.h"

class UStaticMeshComponent;
class UProceduralMeshComponent;
class UPointLightComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRoverDriveModeChanged, EVehicleDriveMode, NewMode);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRoverHornHonked, FText, CompanionReply);

/**
 * 巨型双层月面履带陆行舰（1:1 忠实还原手绘侧视图比例与空间结构，并为后续像素风 Sprite 替换做好分层架构）：
 * - 外部特征（下车拾荒时可见）：
 *   * 底盘：前/中/后 3 组大型三角形履带轮（每组 3 只滚动负重轮）+ 亮蓝弧形防尘护板 + 贯通霓虹蓝导轨线
 *   * 入口：前中履带之间可液压伸缩的【人员梯】 + 1F 浅灰气闸装甲区与弧顶侧舱门
 *   * 舰桥：右侧前倾折角巨型全透明冰蓝全景驾驶玻璃（通高 1.5 层）+ 顶部【逃生口】
 *   * 1F/2F 外壳：1F 后段 3 扇蓝窗（工坊动力室）+ 2F 整排 6 扇蓝窗（生活甲板，随装修亮起暖光！）
 *   * 尾部：3 道散热百叶格栅 + 实时状态【红/黄/绿三色指示灯】 + 上下双层带 X 加强筋的【储藏货箱】
 *   * 顶部：3 组斜倾式【太阳能板】（支撑无油时 0 油耗随晨昏线同速爬行！）+ 高耸 T 型【天线阵列】与顶端红警示灯
 * - 内部双层娃娃屋剖面（上车 [E] 或打开车厢面板 [C] 时外壳自动隐去，展开极致反差的暖木小家！）：
 *   * 前部全景舰桥：驾驶台、坐在方向盘前的玩家身影、副驾高脚观景座
 *   * 1F 甲板：气闸室、宇航服架、室内斜向楼梯、燃料提炼炉、Lv.1 阴阳玉恒温核
 *   * 2F 甲板：暖木茶室（矮桌/磁带机/身高刻痕尺）+ 女儿成长卧室（樱粉软床/照片墙）+ 月见草温室与铃仙波动电台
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
	float SyncSpeed = 50.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rover|Drive")
	float CruiseSpeed = 360.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rover|Drive")
	float BoostSpeed = 640.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rover|Drive")
	float ManualThrottleInput = 0.0f;

	/** 是否已解锁车载外部温度带（最开始为 false，车不提供温度带！） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rover|Thermal")
	bool bHasThermalField = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rover|Thermal")
	float ThermalFieldRadius = 0.0f;

	/** 燃料余量（装上 2F 温室与大容量燃料改装后上限升至 160%） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rover|Fuel")
	float FuelPercent = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rover|Fuel")
	float MaxFuelPercent = 100.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rover|Fuel")
	float CurrentFuelBurnRate = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rover|Fuel")
	float RabbitCompanionFuelMultiplier = 1.45f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rover|Fuel")
	float CompanionSupplyIntervalSec = 45.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rover|Radio")
	int32 CurrentTapeIndex = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rover|Radio")
	int32 UnlockedTapeCount = 5;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rover|Radio")
	TArray<FText> TapePlaylist;

	/** 车顶/天线横杆 3 款东方挂件 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rover|Decoration")
	bool bHasTeruTeruCharm = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rover|Decoration")
	bool bHasMiniBroomCharm = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rover|Decoration")
	bool bHasWindChimeCharm = false;

	/** 舰内 2F 两大核心舱室扩建（复用原存档字段实现完美兼容）：
	 *  - bHasLivingTrailer     => 2F 中段【女儿专属樱粉成长卧室 & 拍立得照片墙】装修落成（降低随行油耗至 ×1.25）
	 *  - bHasGreenhouseTrailer => 2F 后段【车载月见草温室、波动电台 & 扩充燃料舱】落成（燃料上限升至 160%） */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rover|Upgrades")
	bool bHasLivingTrailer = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rover|Upgrades")
	bool bHasGreenhouseTrailer = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rover|Decoration")
	FText LatestWindowDoodle = FText::FromString(TEXT("空白雾气舰桥玻璃"));

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rover|State")
	bool bPlayerInside = false;

	/** 是否展开 1F/2F 双层娃娃屋剖面视角 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rover|State")
	bool bCutawayInteriorOpen = false;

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

	UFUNCTION(BlueprintPure, Category = "Rover|Fuel")
	bool IsCarryingRabbitOutdoors() const;

	UFUNCTION(BlueprintCallable, Category = "Rover|Thermal")
	void UpgradeThermalField(float TargetOrBonusRadius);

	UFUNCTION(BlueprintCallable, Category = "Rover|Upgrades")
	void UnlockLivingTrailer();

	UFUNCTION(BlueprintCallable, Category = "Rover|Upgrades")
	void UnlockGreenhouseTrailer();

	UFUNCTION(BlueprintCallable, Category = "Rover|Decoration")
	void RefreshCharmsAndThermalVisual();

	UFUNCTION(BlueprintPure, Category = "Rover|Thermal")
	bool HasThermalField() const { return bHasThermalField && ThermalFieldRadius > 1.0f; }

	UFUNCTION(BlueprintPure, Category = "Rover|Thermal")
	float GetThermalFieldRadius() const { return bHasThermalField ? ThermalFieldRadius : 0.0f; }

	/** 玩家登车/下车精确锚点（正对前中履带之间的人员梯！） */
	UFUNCTION(BlueprintPure, Category = "Rover|Interaction")
	FVector GetExitLocation() const;

	/** 人员梯的世界坐标（用于判定玩家靠近人员梯上车距离） */
	UFUNCTION(BlueprintPure, Category = "Rover|Interaction")
	FVector GetLadderWorldLocation() const;

	/** 舰桥巨型全景蓝玻璃副驾位置（外壳合上时小月兔趴在这里挥手！） */
	UFUNCTION(BlueprintPure, Category = "Rover|Interaction")
	FVector GetPassengerSeatWorldLocation() const;

	/** 返回 1F / 2F / 全景舰桥内所有可供小月兔立体走动的 2D 活动点 */
	TArray<FVector> GetInteriorActivityWorldLocations() const;

	/** 返回小月兔打瞌睡/盖毛毯时的床位（2F 卧室软床或舰桥软座） */
	FVector GetRabbitSleepWorldLocation() const;

	UFUNCTION(BlueprintPure, Category = "Rover|Drive")
	float GetCurrentSpeed() const { return CurrentSpeed; }

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> RootScene;

	// ---- A. 外壳装甲层（下车显示，上车/车厢互动隐去展开双层剖面） ----
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Exterior")
	TObjectPtr<USceneComponent> MainExteriorRoot;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Floor2Windows2D; // 2F 整排 6 扇小蓝窗（装修后透出暖光！）

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Floor1Windows2D; // 1F 后段 3 扇小蓝窗

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> BridgeGlassExterior2D; // 巨型前倾全景蓝玻璃

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> AirlockDoor2D; // 1F 弧顶侧气闸门

	// ---- B. 内部双层娃娃屋剖面层（1F 工坊气闸 + 2F 暖木三室 + 全景舰桥） ----
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Interior")
	TObjectPtr<USceneComponent> MainInteriorRoot;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> SeatedDriver2D;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> HeightMarkPin2D;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> InteriorThermalCore2D; // 1F 恒温核心（Lv.1 装入发光！）

	UPROPERTY()
	TObjectPtr<USceneComponent> LivingBedroomModuleRoot; // 2F 中段：女儿樱粉卧室 & 照片墙

	UPROPERTY()
	TObjectPtr<USceneComponent> GreenhouseModuleRoot; // 2F 后段：发光月见草微温室 & 电台 & 扩容燃料罐

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> GreenhouseFlowerA2D;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> GreenhouseFlowerB2D;

	// ---- C. 常驻底盘行走部、伸缩人员梯、太阳能板、天线阵列、红黄绿状态灯与尾部储藏箱 ----
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> PersonnelLadder2D; // 可液压伸缩人员梯

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> ChassisNeonRail2D; // 贯通车身侧裙亮蓝导轨（解锁恒温带变暖橙！）

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> StatusRedLamp2D;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> StatusYellowLamp2D;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> StatusGreenLamp2D;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> AntennaBeaconLight2D; // 天线阵列顶端闪烁红色警示灯

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> HeadlightBeam2D;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> ThermalRing2D;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> TeruTeruCharm2D;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> MiniBroomCharm2D;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> WindChimeCharm2D;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> CargoOverflowDecor2D; // 货箱满载时顶部冒出的漂流物小道具

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> BogieWheels2D; // 3 组三角履带内的 9 只滚动负重轮

	// ---- D. 统一像素风双层陆行舰精灵层（自动替换占位方块，保留红黄绿指示灯/天线红灯/恒温环/东方挂件！）----
	UPROPERTY()
	TObjectPtr<UProceduralMeshComponent> ExteriorPixelSprite;

	UPROPERTY()
	TObjectPtr<UProceduralMeshComponent> InteriorPixelSprite;

	UPROPERTY()
	TObjectPtr<UProceduralMeshComponent> SeatedDriverPixelSprite;

	// ---- E. HD-2D 陆行舰真实动态点光源（暖木车厢灯 / 车头大灯 / 阴阳玉恒温暖光）----
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Lighting")
	TObjectPtr<UPointLightComponent> RoverCabinWarmLight;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Lighting")
	TObjectPtr<UPointLightComponent> RoverHeadlightPoint;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Lighting")
	TObjectPtr<UPointLightComponent> RoverThermalCoreLight;

	bool bUsingPixelSprites = false;

	float CurrentSpeed = 0.0f;
	float HornFlashTimer = 0.0f;
	float AnimTime = 0.0f;
	float LadderDeployAlpha = 1.0f; // 1=完全放下接地，0=行车收起
	int32 DoodleCounter = 0;
	float CompanionSupplyTimer = 0.0f;
	bool bNotifiedOutOfFuel = false;

	UStaticMeshComponent* MakeRectPart(const FName& Name, USceneComponent* Parent, const FVector& Loc, const FVector& Scale, const FLinearColor& Color, const FRotator& Rot = FRotator::ZeroRotator);
	UStaticMeshComponent* MakeCirclePart(const FName& Name, USceneComponent* Parent, const FVector& Loc, const FVector& Scale, const FLinearColor& Color);
	void SetColor(UStaticMeshComponent* Comp, const FLinearColor& Color);
	void UpdateVisuals(float DeltaTime);
};
