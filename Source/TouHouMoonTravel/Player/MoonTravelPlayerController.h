// Copyright TouHou MoonTravel. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "MoonTravelPlayerController.generated.h"

/**
 * 月面公路旅行玩家控制器：
 * 开箱即用绑定全套键位（无需额外 .uasset 输入映射即可立刻在 UE 编辑器中游玩），
 * 后续可随时扩展为 EnhancedInput DataAsset。
 */
UCLASS()
class TOUHOUMOONTRAVEL_API AMoonTravelPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AMoonTravelPlayerController();

	virtual void BeginPlay() override;
	virtual void PlayerTick(float DeltaTime) override;
	virtual void SetupInputComponent() override;

protected:
	void OnInteractPressed();
	void OnCycleDriveModePressed();
	void OnHornPressed();
	void OnPetRabbitPressed();
	void OnFeedDangoPressed();
	void OnToggleRabbitFollowPressed();
	void OnCycleFacilityPressed();
	void OnBuildFacilityPressed();
	void OnNextTapePressed();
	void OnPhotoPressed();
	void OnUpgradeHomePressed();
};
