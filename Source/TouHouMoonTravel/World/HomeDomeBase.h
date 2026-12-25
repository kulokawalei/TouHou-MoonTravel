// Copyright TouHou MoonTravel. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/MoonTravelTypes.h"
#include "HomeDomeBase.generated.h"

class UStaticMeshComponent;
class UProceduralMeshComponent;
class UPointLightComponent;
class AMoonTravelCharacter;

/**
 * 位于环月起点/终点 (X = 0) 的月面家园穹顶：
 * - 支持 4 级建设：扩展恒温核心 -> 女儿温馨卧室 -> 月见草发光温室 -> 地球观景茶室
 * - 支持跨圈温室收获、家园小茶会（招待铃瑚与清兰来串门！）、以及读档恢复
 */
UCLASS()
class TOUHOUMOONTRAVEL_API AHomeDomeBase : public AActor
{
	GENERATED_BODY()

public:
	AHomeDomeBase();

	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Home")
	int32 HomeLevel = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Home")
	float SafeRadius = 1150.0f;

	/** 本圈温室是否已长出新的发光月见草与团子原料 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Home")
	bool bGreenhouseHarvestReady = false;

	UFUNCTION(BlueprintPure, Category = "Home")
	float GetSafeRadius() const { return SafeRadius; }

	UFUNCTION(BlueprintPure, Category = "Home")
	FText GetCurrentHomeTitle() const;

	UFUNCTION(BlueprintPure, Category = "Home")
	FText GetNextUpgradePrompt() const;

	UFUNCTION(BlueprintCallable, Category = "Home")
	FText TryUpgradeHome(AMoonTravelCharacter* Player);

	/** 在家园附近按 [E] 举办家园小茶会 / 采收月见草温室 */
	UFUNCTION(BlueprintCallable, Category = "Home")
	FText InteractHomeTeaParty(AMoonTravelCharacter* Player);

	/** 每圈归家时刷新温室产出 */
	void OnNewCycleHomeRefresh(int32 NewCycleNumber);

	/** 读档还原等级与模块外观 */
	void ApplyLoadedHomeLevel(int32 LoadedLevel);

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> RootScene;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> MainDomeMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> RabbitBedroomMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> GreenhouseMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> TeaRoomMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UProceduralMeshComponent> HomePixelSprite;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UPointLightComponent> WarmHomeLight;

	void RefreshHomeModules();
};
