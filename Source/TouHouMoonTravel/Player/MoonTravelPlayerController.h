// Copyright TouHou MoonTravel. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "MoonTravelPlayerController.generated.h"

/**
 * 月面公路旅行玩家控制器：
 * 绑定完整策划案所有快捷交互键位与面板呼出，开箱即玩零外部资产依赖。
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
	void OnCabinMenuPressed();
	void OnCampTentPressed();
	void OnJournalMenuPressed();
	void OnAmbientCruisePressed();
	void OnMuteAudioPressed();
	void OnQuickSavePressed();
	void OnQuickLoadPressed();
	void OnSkipLoopPressed();
	void OnDepartureChoicePressed();
	void OnCloseMenuPressed();
};
