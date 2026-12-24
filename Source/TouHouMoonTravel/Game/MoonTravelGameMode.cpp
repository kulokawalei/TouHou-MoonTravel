// Copyright TouHou MoonTravel. All Rights Reserved.

#include "Game/MoonTravelGameMode.h"
#include "Player/MoonTravelCharacter.h"
#include "Player/MoonTravelPlayerController.h"
#include "UI/MoonTravelHUD.h"
#include "World/MoonLoopDirector.h"
#include "GameFramework/PlayerStart.h"
#include "EngineUtils.h"
#include "Engine/World.h"

AMoonTravelGameMode::AMoonTravelGameMode()
{
	DefaultPawnClass = AMoonTravelCharacter::StaticClass();
	PlayerControllerClass = AMoonTravelPlayerController::StaticClass();
	HUDClass = AMoonTravelHUD::StaticClass();
}

void AMoonTravelGameMode::BeginPlay()
{
	Super::BeginPlay();

	// 如果当前打开的是空白默认关卡，自动生成 MoonLoopDirector 搭建完整可玩环月晨昏线原型！
	AMoonLoopDirector* ExistingDirector = nullptr;
	for (TActorIterator<AMoonLoopDirector> It(GetWorld()); It; ++It)
	{
		ExistingDirector = *It;
		break;
	}

	if (!ExistingDirector)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		GetWorld()->SpawnActor<AMoonLoopDirector>(AMoonLoopDirector::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, Params);
	}
}

AActor* AMoonTravelGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
	// 始终确保玩家出生在起点家园旁（靠近月球车，站在平坦月面上）
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	APlayerStart* Start = GetWorld()->SpawnActor<APlayerStart>(APlayerStart::StaticClass(), FVector(520.0f, 300.0f, 110.0f), FRotator::ZeroRotator, Params);
	return Start ? Start : Super::ChoosePlayerStart_Implementation(Player);
}
