// Copyright TouHou MoonTravel. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Core/MoonTravelTypes.h"
#include "MoonTravelSaveGame.generated.h"

/**
 * 晨昏线环月旅行持久化存档：
 * 完整保存环月圈数、家园等级、月球车改装与挂件、小月兔成长/身高刻痕/情绪记忆、
 * 玩家沿途建造的所有永久设施、拍立得相册、手账日记与东方电波归档。
 */
UCLASS()
class TOUHOUMOONTRAVEL_API UMoonTravelSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY(VisibleAnywhere, Category = "Save")
	int32 SaveVersion = 1;

	UPROPERTY(VisibleAnywhere, Category = "Save|Loop")
	int32 CurrentCycle = 1;

	UPROPERTY(VisibleAnywhere, Category = "Save|Loop")
	float RoverWorldX = 780.0f;

	UPROPERTY(VisibleAnywhere, Category = "Save|Home")
	int32 HomeLevel = 0;

	UPROPERTY(VisibleAnywhere, Category = "Save|Rover")
	float RoverFuel = 100.0f;

	UPROPERTY(VisibleAnywhere, Category = "Save|Rover")
	float RoverThermalRadius = 0.0f;

	UPROPERTY(VisibleAnywhere, Category = "Save|Rover")
	int32 CurrentTapeIndex = 0;

	UPROPERTY(VisibleAnywhere, Category = "Save|Rover")
	int32 UnlockedTapeCount = 5;

	UPROPERTY(VisibleAnywhere, Category = "Save|Rover")
	bool bHasTeruTeruCharm = false; // 灵梦晴天娃娃车内挂件

	UPROPERTY(VisibleAnywhere, Category = "Save|Rover")
	bool bHasMiniBroomCharm = false; // 魔理沙迷你扫帚挂件

	UPROPERTY(VisibleAnywhere, Category = "Save|Rover")
	bool bHasWindChimeCharm = false; // 雾之湖风铃挂件

	UPROPERTY(VisibleAnywhere, Category = "Save|Rover")
	bool bHasLivingTrailer = false; // 1 号挂车：温馨生活起居舱（茶桌/软床/照片墙）

	UPROPERTY(VisibleAnywhere, Category = "Save|Rover")
	bool bHasGreenhouseTrailer = false; // 2 号挂车：东方月见草温室燃料舱

	UPROPERTY(VisibleAnywhere, Category = "Save|Player")
	FMoonInventory Inventory;

	UPROPERTY(VisibleAnywhere, Category = "Save|Player")
	EPlayerMoodTag LastRecordedMood = EPlayerMoodTag::None;

	UPROPERTY(VisibleAnywhere, Category = "Save|Player")
	int32 BambooStoriesUnlocked = 1;

	UPROPERTY(VisibleAnywhere, Category = "Save|Rabbit")
	ERabbitGrowthStage RabbitStage = ERabbitGrowthStage::NotFound;

	UPROPERTY(VisibleAnywhere, Category = "Save|Rabbit")
	int32 RabbitAffection = 0;

	UPROPERTY(VisibleAnywhere, Category = "Save|Rabbit")
	float RabbitMoodPercent = 100.0f;

	UPROPERTY(VisibleAnywhere, Category = "Save|Rabbit")
	bool bRabbitStayingAtHome = false;

	UPROPERTY(VisibleAnywhere, Category = "Save|Rabbit")
	bool bPendingDepartureChoice = false;

	UPROPERTY(VisibleAnywhere, Category = "Save|Rabbit")
	float RabbitHeightCm = 72.0f;

	UPROPERTY(VisibleAnywhere, Category = "Save|Rabbit")
	float TalkCareScore = 0.0f;

	UPROPERTY(VisibleAnywhere, Category = "Save|Rabbit")
	float CoopExploreScore = 0.0f;

	UPROPERTY(VisibleAnywhere, Category = "Save|Rabbit")
	float QuietCompanyScore = 0.0f;

	UPROPERTY(VisibleAnywhere, Category = "Save|Rabbit")
	ERabbitAccessory EquippedAccessory = ERabbitAccessory::None;

	UPROPERTY(VisibleAnywhere, Category = "Save|Rabbit")
	TArray<ERabbitAccessory> UnlockedAccessories;

	UPROPERTY(VisibleAnywhere, Category = "Save|Rabbit")
	TArray<FHeightMarkRecord> HeightMarks;

	UPROPERTY(VisibleAnywhere, Category = "Save|World")
	TArray<FSavedFacilityData> SavedFacilities;

	UPROPERTY(VisibleAnywhere, Category = "Save|Journal")
	TArray<FPolaroidRecord> PolaroidAlbum;

	UPROPERTY(VisibleAnywhere, Category = "Save|Journal")
	TArray<FJournalEntry> JournalEntries;

	UPROPERTY(VisibleAnywhere, Category = "Save|Journal")
	TArray<FRadioArchiveEntry> RadioArchive;

	UPROPERTY(VisibleAnywhere, Category = "Save|Radio")
	int32 ReisenStoryProgress = 0;

	UPROPERTY(VisibleAnywhere, Category = "Save|Radio")
	bool bMetSecretSealingClub = false;
};
