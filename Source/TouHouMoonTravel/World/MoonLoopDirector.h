// Copyright TouHou MoonTravel. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MoonLoopDirector.generated.h"

class UStaticMeshComponent;
class UProceduralMeshComponent;
class UDirectionalLightComponent;

/**
 * 2D 纯正交横版环月晨昏线关卡导演：
 * - 1:1 还原手绘概念图：双白线地图边界、中央双红线载具轨道、2D 扁平蓝色地球
 * - 实时渲染持续向右自主移动的【宜居带 / 金橙白昼灼热带 / 深蓝黑夜极寒带】及两条醒目移动边界线！
 * - 自动铺设 2D 扁平占位美术的家园、月球车、小月兔、铃瑚清兰团子摊、秘封俱乐部残影与 5 路段拾荒物
 */
UCLASS()
class TOUHOUMOONTRAVEL_API AMoonLoopDirector : public AActor
{
	GENERATED_BODY()

public:
	AMoonLoopDirector();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> RootScene;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> BlueEarth2D;

	UPROPERTY()
	TObjectPtr<UProceduralMeshComponent> BlueEarthPixel2D;

	/** 持续自主移动的 2D 晨昏线色带与高亮前后边界线 */
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> HabitableBand2D;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> DayHeatZone2D;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> DayEdgeLine2D;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> NightFreezeZone2D;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> NightEdgeLine2D;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> GapRift2D;

	UPROPERTY()
	TObjectPtr<UProceduralMeshComponent> GapRiftPixel2D;

	UPROPERTY()
	TObjectPtr<UDirectionalLightComponent> Flat2DLight;

	/** HD-2D 冷暖背光柔补光（确保像素法线背光面呈梦幻紫蓝而非死黑！） */
	UPROPERTY()
	TObjectPtr<UDirectionalLightComponent> NightFillLight;

	bool bTriggeredDangoStallEvent = false;
	bool bTriggeredMaribelCliffEvent = false;
	bool bTriedAutoLoad = false;
	float RiftAnimTime = 0.0f;

	UFUNCTION()
	void HandleCycleCompleted(int32 NewCycleNumber);

	void BuildMoonSurfaceAndLines();
	void SpawnCoreActors();
	void SpawnSegmentScrapsAndLandmarks();
	UStaticMeshComponent* AddFlatRect2D(const FName& Name, const FVector& Loc, const FVector& Scale, const FLinearColor& Color, bool bEnableCollision = false);
	UStaticMeshComponent* AddFlatCircle2D(const FName& Name, const FVector& Loc, const FVector& Scale, const FLinearColor& Color);
};
