// Copyright TouHou MoonTravel. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "MoonTravelGameMode.generated.h"

/**
 * 晨昏线环月公路 GameMode：
 * 自动配置玩家角色、控制器、Slate 情感 HUD，并在场景中启动 MoonLoopDirector 生成可玩环月世界。
 */
UCLASS()
class TOUHOUMOONTRAVEL_API AMoonTravelGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AMoonTravelGameMode();

	virtual void BeginPlay() override;
	virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;
};
