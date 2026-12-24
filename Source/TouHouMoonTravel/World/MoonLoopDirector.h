// Copyright TouHou MoonTravel. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MoonLoopDirector.generated.h"

class UStaticMeshComponent;
class UDirectionalLightComponent;

/**
 * 环月晨昏线关卡导演：
 * 在开局自动搭建整条 2.5D 横版纵深月面跑道（含红线载具轨道、白线地图边界、蓝色地球、家园穹顶、月球车、待收养的小月兔、
 * 铃瑚清兰团子补给站地标以及 5 大路段的废品/月都遗物/幻想乡漂流物），
 * 确保打开 UE 编辑器直接点 Play 就能立即体验完整闭环！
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
	TObjectPtr<UDirectionalLightComponent> TerminatorSunLight;

	bool bTriggeredDangoStallEvent = false;
	bool bTriggeredMaribelCliffEvent = false;

	UFUNCTION()
	void HandleCycleCompleted(int32 NewCycleNumber);

	void BuildMoonSurfaceAndLines();
	void SpawnCoreActors();
	void SpawnSegmentScrapsAndLandmarks();
	UStaticMeshComponent* AddColoredBox(const FName& Name, const FVector& Loc, const FVector& Scale, const FLinearColor& Color, bool bEnableCollision);
};
