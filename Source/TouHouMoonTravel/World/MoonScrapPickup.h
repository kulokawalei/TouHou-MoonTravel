// Copyright TouHou MoonTravel. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/MoonTravelTypes.h"
#include "MoonScrapPickup.generated.h"

class UStaticMeshComponent;
class UProceduralMeshComponent;
class UPointLightComponent;

/**
 * 月面路侧可拾取的垃圾/月都旧遗物/幻想乡漂流物
 */
UCLASS()
class TOUHOUMOONTRAVEL_API AMoonScrapPickup : public AActor
{
	GENERATED_BODY()

public:
	AMoonScrapPickup();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Scrap")
	EScrapCategory Category = EScrapCategory::BasicAlloy;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Scrap")
	FText ItemName = FText::FromString(TEXT("旧宇航板材"));

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Scrap")
	FText RabbitComment = FText::FromString(TEXT("亮晶晶的，拿回去可以补房子！"));

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Scrap")
	int32 Quantity = 1;

	/** 配置拾荒物内容并自动刷新外观配色 */
	UFUNCTION(BlueprintCallable, Category = "Scrap")
	void ConfigureScrap(EScrapCategory InCategory, const FText& InName, const FText& InComment, int32 InQuantity = 1);

	/** 被玩家拾取后隐藏等待下圈再生或销毁 */
	UFUNCTION(BlueprintCallable, Category = "Scrap")
	void Collect();

	UFUNCTION(BlueprintPure, Category = "Scrap")
	bool IsCollected() const { return bCollected; }

	/** 跨圈时重新激活（让环月旅程每圈都有新废品可捡） */
	UFUNCTION(BlueprintCallable, Category = "Scrap")
	void RespawnForNewCycle();

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> RootScene;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> VisualMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UProceduralMeshComponent> ScrapPixelSprite;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UPointLightComponent> GlowLight;

	bool bCollected = false;
	float FloatTime = 0.0f;
	float BaseZ = 35.0f;

	void RefreshVisualColor();
};
