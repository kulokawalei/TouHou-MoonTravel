// Copyright TouHou MoonTravel. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MoonLoopDirector.generated.h"

class UStaticMeshComponent;
class UDirectionalLightComponent;

/**
 * 环月晨昏线关卡导演：
 * - 自动铺设月面跑道、双红线载具轨道、双白线地图边界、蓝色地球
 * - 动态可视化“白昼烈日带（前方）”与“黑夜极寒带（后方）”随晨昏线平滑推进！
 * - 搭建 5 大特色路段东方地标（玉兔石柱与巨臼、八云紫紫光隙间裂缝、虹湾秘封俱乐部星光残影、铃瑚清兰团子补给站）
 * - 开局自动尝试恢复本地存档，并启动柔和东方五声八音盒音频流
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
	TObjectPtr<UStaticMeshComponent> BlueEarthMesh;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> DayHeatZoneVisual;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> NightFreezeZoneVisual;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> GapRiftVisual;

	UPROPERTY()
	TObjectPtr<UDirectionalLightComponent> TerminatorSunLight;

	bool bTriggeredDangoStallEvent = false;
	bool bTriggeredMaribelCliffEvent = false;
	bool bTriedAutoLoad = false;
	float RiftAnimTime = 0.0f;

	UFUNCTION()
	void HandleCycleCompleted(int32 NewCycleNumber);

	void BuildMoonSurfaceAndLines();
	void SpawnCoreActors();
	void SpawnSegmentScrapsAndLandmarks();
	UStaticMeshComponent* AddColoredBox(const FName& Name, const FVector& Loc, const FVector& Scale, const FLinearColor& Color, bool bEnableCollision);
	UStaticMeshComponent* AddColoredCylinder(const FName& Name, const FVector& Loc, const FVector& Scale, const FLinearColor& Color);
};
