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
 * 2D 娃娃屋双层剖面 + 可扩展模块化拖挂月球车：
 * - 外靠“纵向车顶外挂 + 横向挂接车厢”越扩越大（主车 -> +1号温馨生活挂车 -> +2号东方月见草温室燃料挂车）
 * - 内靠“外壳淡隐 = 暖木娃娃屋剖面（Cutaway View）”：
 *   下车拾荒时展示完整复古外观；上车或车厢互动时外壳自动隐去，无缝露出内部暖木壁板、身高刻痕尺、磁带机、
 *   驾驶座上的玩家、矮茶桌、女儿粉色软床、拍立得照片墙、发光月见草花盆，以及在整列小火车里自由走动的小月兔！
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

	/** 燃料余量（装上 2 号温室燃料挂车后上限提升至 160%） */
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

	/** 车顶 3 款可解锁东方挂件 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rover|Decoration")
	bool bHasTeruTeruCharm = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rover|Decoration")
	bool bHasMiniBroomCharm = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rover|Decoration")
	bool bHasWindChimeCharm = false;

	/** 横向可扩展挂车模块：1 号温馨生活起居挂车 & 2 号东方月见草温室燃料挂车 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rover|Trailers")
	bool bHasLivingTrailer = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rover|Trailers")
	bool bHasGreenhouseTrailer = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rover|Decoration")
	FText LatestWindowDoodle = FText::FromString(TEXT("空白雾气车窗"));

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rover|State")
	bool bPlayerInside = false;

	/** 当前是否处于“娃娃屋剖面模式”（隐藏车壳露出内部温暖车厢与家具） */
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

	/** 解锁或扩大车载恒温带（车顶旋转阴阳玉恒温核亮起！） */
	UFUNCTION(BlueprintCallable, Category = "Rover|Thermal")
	void UpgradeThermalField(float TargetOrBonusRadius);

	/** 解锁并挂接 1 号生活挂车 / 2 号温室燃料挂车 */
	UFUNCTION(BlueprintCallable, Category = "Rover|Trailers")
	void UnlockLivingTrailer();

	UFUNCTION(BlueprintCallable, Category = "Rover|Trailers")
	void UnlockGreenhouseTrailer();

	/** 同步外壳/剖面切换、挂车排布、身高刻痕标尺与照片墙拍立得数量 */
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

	/** 返回当前整列小火车内可供小月兔自由走动/休息的所有 2D 车厢活动点（含挂车茶桌、粉色软床、发光花盆！） */
	TArray<FVector> GetInteriorActivityWorldLocations() const;

	/** 获取小月兔盖毯子睡觉时的专属床位（有 1 号挂车睡粉色小床，否则靠在主车暖座） */
	FVector GetRabbitSleepWorldLocation() const;

	UFUNCTION(BlueprintPure, Category = "Rover|Drive")
	float GetCurrentSpeed() const { return CurrentSpeed; }

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> RootScene;

	// ---- 主车第 3 层：外壳层（下车显示，上车隐去露娃娃屋剖面） ----
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Exterior")
	TObjectPtr<USceneComponent> MainExteriorRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Exterior")
	TObjectPtr<UStaticMeshComponent> BodySprite2D;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Exterior")
	TObjectPtr<UStaticMeshComponent> RoofWindow2D;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Exterior")
	TObjectPtr<UStaticMeshComponent> Windshield2D;

	// ---- 主车第 1 层：暖木娃娃屋剖面内饰层 ----
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Interior")
	TObjectPtr<USceneComponent> MainInteriorRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Interior")
	TObjectPtr<UStaticMeshComponent> InteriorWall2D;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Interior")
	TObjectPtr<UStaticMeshComponent> InteriorFloor2D;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Interior")
	TObjectPtr<UStaticMeshComponent> InteriorLamp2D;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Interior")
	TObjectPtr<UStaticMeshComponent> InteriorWindowSky2D;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Interior")
	TObjectPtr<UStaticMeshComponent> HeightRuler2D;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Interior")
	TObjectPtr<UStaticMeshComponent> HeightMarkPin2D;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Interior")
	TObjectPtr<UStaticMeshComponent> CassetteDeck2D;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Interior")
	TObjectPtr<UStaticMeshComponent> DriverSeat2D;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Interior")
	TObjectPtr<UStaticMeshComponent> SeatedDriver2D;

	// ---- 主车常驻车架、轮子、车顶恒温核与 3 款东方挂件 ----
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Frame")
	TObjectPtr<UStaticMeshComponent> RoofRail2D;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Frame")
	TObjectPtr<UStaticMeshComponent> YinYangSpare2D;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Frame")
	TObjectPtr<UStaticMeshComponent> FrontWheel2D;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Frame")
	TObjectPtr<UStaticMeshComponent> RearWheel2D;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Frame")
	TObjectPtr<UStaticMeshComponent> HeadlightBeam2D;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Frame")
	TObjectPtr<UStaticMeshComponent> ThermalCore2D;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Frame")
	TObjectPtr<UStaticMeshComponent> TeruTeruCharm2D;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Frame")
	TObjectPtr<UStaticMeshComponent> MiniBroomCharm2D;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Frame")
	TObjectPtr<UStaticMeshComponent> WindChimeCharm2D;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Frame")
	TObjectPtr<UStaticMeshComponent> ThermalRing2D;

	// ---- 1 号拖挂车厢：温馨生活起居舱（茶桌 / 软床 / 拍立得照片墙） ----
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Trailer1")
	TObjectPtr<USceneComponent> Trailer1Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Trailer1")
	TObjectPtr<UStaticMeshComponent> Trailer1Coupler2D;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Trailer1")
	TObjectPtr<UStaticMeshComponent> Trailer1ExteriorBody2D;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Trailer1")
	TObjectPtr<UStaticMeshComponent> Trailer1ExteriorStripe2D;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Trailer1")
	TObjectPtr<UStaticMeshComponent> Trailer1InteriorWall2D;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Trailer1")
	TObjectPtr<UStaticMeshComponent> Trailer1Floor2D;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Trailer1")
	TObjectPtr<UStaticMeshComponent> Trailer1TeaTable2D;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Trailer1")
	TObjectPtr<UStaticMeshComponent> Trailer1PinkBed2D;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Trailer1")
	TObjectPtr<UStaticMeshComponent> Trailer1PhotoWall2D;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Trailer1")
	TObjectPtr<UStaticMeshComponent> Trailer1WheelA2D;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Trailer1")
	TObjectPtr<UStaticMeshComponent> Trailer1WheelB2D;

	// ---- 2 号拖挂车厢：东方月见草温室燃料舱（玻璃顶 / 3株发光花盆 / 大燃料罐） ----
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Trailer2")
	TObjectPtr<USceneComponent> Trailer2Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Trailer2")
	TObjectPtr<UStaticMeshComponent> Trailer2Coupler2D;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Trailer2")
	TObjectPtr<UStaticMeshComponent> Trailer2ExteriorGlass2D;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Trailer2")
	TObjectPtr<UStaticMeshComponent> Trailer2InteriorBase2D;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Trailer2")
	TObjectPtr<UStaticMeshComponent> Trailer2FlowerA2D;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Trailer2")
	TObjectPtr<UStaticMeshComponent> Trailer2FlowerB2D;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Trailer2")
	TObjectPtr<UStaticMeshComponent> Trailer2FuelTank2D;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Trailer2")
	TObjectPtr<UStaticMeshComponent> Trailer2WheelA2D;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Trailer2")
	TObjectPtr<UStaticMeshComponent> Trailer2WheelB2D;

	float CurrentSpeed = 0.0f;
	float HornFlashTimer = 0.0f;
	float AnimTime = 0.0f;
	int32 DoodleCounter = 0;
	float CompanionSupplyTimer = 0.0f;
	bool bNotifiedOutOfFuel = false;

	void UpdateVisuals(float DeltaTime);
	void SetColor(UStaticMeshComponent* Comp, const FLinearColor& Color);
};
