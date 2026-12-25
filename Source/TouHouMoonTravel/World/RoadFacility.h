// Copyright TouHou MoonTravel. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/MoonTravelTypes.h"
#include "RoadFacility.generated.h"

class UStaticMeshComponent;
class UProceduralMeshComponent;
class UPointLightComponent;
class AMoonTravelCharacter;

/**
 * 环月路侧 11 种永久设施：
 * 建造后永久留存于月球上（支持完整本地存档），每一圈经过都会触发跨圈演变：
 * - 暖阳恒温灯塔 / 月昼蓄能桩 / 磁力拾荒箱 / 低重力弹射滑索垫
 * - 同机位合影架 / 观星长椅 / 涂鸦里程碑路牌 / 微型恒温花坛（逐圈盛放发光）
 * - 微型月面鸟居（跨圈实景刷新幻想乡漂流物）/ 月兔中继天线 / 无人团子交换箱
 * - 零焦虑维护：跨圈仅落一层薄月尘，交互或女儿经过时顺手拂去并增进感情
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

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Facility")
	float EffectRadius = 760.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Facility")
	int32 BuiltAtCycle = 1;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Facility")
	bool bHasPendingReward = false;

	/** 跨圈后表面落下的薄薄月尘（女儿可以拿小扫帚温柔扫干净） */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Facility")
	bool bHasMoonDust = false;

	/** 发光月见草花坛的跨圈盛放等级 (1~5) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Facility")
	int32 GrowthLevel = 1;

	/** 合影架累计拍摄次数 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Facility")
	int32 PhotoCount = 0;

	/** 涂鸦路牌上留下的女儿涂鸦/留言内容 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Facility")
	FString CustomNote;

	UFUNCTION(BlueprintCallable, Category = "Facility")
	void InitializeFacility(EFacilityType InType, int32 InBuiltCycle, const FString& InCustomNote = TEXT(""));

	UFUNCTION(BlueprintCallable, Category = "Facility")
	void OnNewCyclePassed(int32 NewCycleNumber);

	UFUNCTION(BlueprintCallable, Category = "Facility")
	FText InteractWithFacility(AMoonTravelCharacter* Player);

	UFUNCTION(BlueprintPure, Category = "Facility")
	FText GetInteractPrompt() const;

	/** 存档导出 / 还原 */
	FSavedFacilityData ExportSaveData() const;
	void ApplySaveData(const FSavedFacilityData& Data);

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> RootScene;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> BaseMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> TopAccentMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> SecondaryDecorMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> AreaRingMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UProceduralMeshComponent> FacilityPixelSprite;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UPointLightComponent> FacilityLight;

	void RebuildVisualForType();
};
