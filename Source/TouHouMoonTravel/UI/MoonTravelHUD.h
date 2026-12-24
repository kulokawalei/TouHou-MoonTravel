// Copyright TouHou MoonTravel. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "MoonTravelHUD.generated.h"

class SMoonTravelOverlay;

/**
 * 晨昏线情感陪伴 HUD：
 * 挂载纯 C++ Slate 覆盖层，原生完美支持中文显示，并精确实现概念图中的
 * “载具超出视窗范围时的屏幕边缘箭头 + 小月兔动态情感呼唤气泡”！
 */
UCLASS()
class TOUHOUMOONTRAVEL_API AMoonTravelHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

protected:
	TSharedPtr<SMoonTravelOverlay> OverlayWidget;

	UFUNCTION()
	void HandleRadioBroadcast(FText SenderName, FText MessageText);
};
