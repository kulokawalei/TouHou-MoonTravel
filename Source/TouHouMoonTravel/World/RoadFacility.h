// Copyright TouHou MoonTravel. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/MoonTravelTypes.h"
#include "RoadFacility.generated.h"

class UStaticMeshComponent;
class UPointLightComponent;
class AMoonTravelCharacter;

/**
 * 环月路侧永久设施：
 * 玩家在公路上下两侧亲手建造后永久留存，并在每一次绕月跨圈时自动触发收获/充能/回信演变！
 */
UCLASS()
class TOUHOUMOONTRAVEL_API ARoadFacility : public AActor
{
	GENERATED_BODY()

public:
	ARoadFacility();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Facility")
	EFacilityType FacilityType = EFacilityType::ThermalBeacon;

	/** 生效半径（如暖阳恒温灯塔的保护圈、蓄能桩充能范围） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Facility")
	float EffectRadius = 720.0f;

	/** 建造时的圈数 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Facility")
	int32 BuiltAtCycle = 1;

	/** 跨圈收获状态：蓄能桩是否蓄满电 / 磁力箱是否装满废品 / 交换箱是否收到铃瑚清兰回信 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Facility")
	bool bHasPendingReward = false;

	/** 该合影架已拍摄的合影次数 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Facility")
	int32 PhotoCount = 0;

	/** 初始化设施类型并生成对应外观 */
	UFUNCTION(BlueprintCallable, Category = "Facility")
	void InitializeFacility(EFacilityType InType, int32 InBuiltCycle);

	/** 每跑完一圈回到家园时，由 TerminatorSubsystem 自动调用 */
	UFUNCTION(BlueprintCallable, Category = "Facility")
	void OnNewCyclePassed(int32 NewCycleNumber);

	/** 玩家靠近按 [E] 与该永久设施交互 */
	UFUNCTION(BlueprintCallable, Category = "Facility")
	FText InteractWithFacility(AMoonTravelCharacter* Player);

	/** 获取 HUD 上下文提示 */
	UFUNCTION(BlueprintPure, Category = "Facility")
	FText GetInteractPrompt() const;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> RootScene;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> BaseMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> TopAccentMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> AreaRingMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UPointLightComponent> FacilityLight;

	void RebuildVisualForType();
};
