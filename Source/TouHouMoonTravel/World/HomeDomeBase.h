// Copyright TouHou MoonTravel. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/MoonTravelTypes.h"
#include "HomeDomeBase.generated.h"

class UStaticMeshComponent;
class UPointLightComponent;
class AMoonTravelCharacter;

/**
 * 位于环月起点/终点 (X = 0) 的月面家园穹顶：
 * 跑完一圈回到家，用捡来的废品一步步把简陋避难所建设成属于你和女儿的温馨月面之家！
 */
UCLASS()
class TOUHOUMOONTRAVEL_API AHomeDomeBase : public AActor
{
	GENERATED_BODY()

public:
	AHomeDomeBase();

	virtual void BeginPlay() override;

	/** 家园建设等级 (0~4)：
	 * 0: 简陋避难所
	 * 1: 扩展恒温核心（月球车恒温罩扩大）
	 * 2: 女儿的温馨卧室（挂满星图与布偶）
	 * 3: 月见草发光温室（每日产出暖心团子素材）
	 * 4: 地球观景茶室（温馨满级家园）
	 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Home")
	int32 HomeLevel = 0;

	/** 家园恒温穹顶安全半径 (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Home")
	float SafeRadius = 1150.0f;

	UFUNCTION(BlueprintPure, Category = "Home")
	float GetSafeRadius() const { return SafeRadius; }

	UFUNCTION(BlueprintPure, Category = "Home")
	FText GetCurrentHomeTitle() const;

	UFUNCTION(BlueprintPure, Category = "Home")
	FText GetNextUpgradePrompt() const;

	/** 消耗背包物资升级家园，并在场景中可视化长出新的建筑模块！ */
	UFUNCTION(BlueprintCallable, Category = "Home")
	FText TryUpgradeHome(AMoonTravelCharacter* Player);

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
	TObjectPtr<UPointLightComponent> WarmHomeLight;

	void RefreshHomeModules();
};
