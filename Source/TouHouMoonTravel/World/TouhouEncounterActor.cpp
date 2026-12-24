// Copyright TouHou MoonTravel. All Rights Reserved.

#include "World/TouhouEncounterActor.h"
#include "Player/MoonTravelCharacter.h"
#include "Systems/TerminatorSubsystem.h"
#include "Systems/MoonAudioManager.h"
#include "Vehicle/LunarRover.h"
#include "Companion/MoonRabbitCompanion.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/World.h"

ATouhouEncounterActor::ATouhouEncounterActor()
{
	PrimaryActorTick.bCanEverTick = true;

	RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	SetRootComponent(RootScene);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MatFinder(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	StallBaseMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("StallBaseMesh"));
	StallBaseMesh->SetupAttachment(RootScene);
	StallBaseMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (CubeFinder.Succeeded()) StallBaseMesh->SetStaticMesh(CubeFinder.Object);
	if (MatFinder.Succeeded()) StallBaseMesh->SetMaterial(0, MatFinder.Object);

	StallRoofMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("StallRoofMesh"));
	StallRoofMesh->SetupAttachment(RootScene);
	StallRoofMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (CubeFinder.Succeeded()) StallRoofMesh->SetStaticMesh(CubeFinder.Object);
	if (MatFinder.Succeeded()) StallRoofMesh->SetMaterial(0, MatFinder.Object);

	CharAMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CharAMesh"));
	CharAMesh->SetupAttachment(RootScene);
	CharAMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (CylFinder.Succeeded()) CharAMesh->SetStaticMesh(CylFinder.Object);
	if (MatFinder.Succeeded()) CharAMesh->SetMaterial(0, MatFinder.Object);

	CharBMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CharBMesh"));
	CharBMesh->SetupAttachment(RootScene);
	CharBMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (CylFinder.Succeeded()) CharBMesh->SetStaticMesh(CylFinder.Object);
	if (MatFinder.Succeeded()) CharBMesh->SetMaterial(0, MatFinder.Object);

	EncounterLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("EncounterLight"));
	EncounterLight->SetupAttachment(RootScene);
	EncounterLight->SetRelativeLocation(FVector(0.0f, 0.0f, 260.0f));
	EncounterLight->SetIntensity(16000.0f);
	EncounterLight->SetAttenuationRadius(1200.0f);
}

void ATouhouEncounterActor::BeginPlay()
{
	Super::BeginPlay();
	BuildVisuals();
}

void ATouhouEncounterActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	AnimTime += DeltaTime;

	// 轻微呼吸/星光悬浮动画
	const float Bob = FMath::Sin(AnimTime * 2.5f) * 8.0f;
	CharAMesh->SetRelativeLocation(FVector(-65.0f, 40.0f, 75.0f + Bob));
	CharBMesh->SetRelativeLocation(FVector(65.0f, 40.0f, 75.0f - Bob));
}

void ATouhouEncounterActor::SetupEncounter(ETouhouEncounterKind InKind)
{
	EncounterKind = InKind;
	BuildVisuals();
}

FText ATouhouEncounterActor::GetInteractPrompt() const
{
	if (EncounterKind == ETouhouEncounterKind::RingoSeiranDangoStall)
	{
		return FText::FromString(TEXT("[E] 逛一逛 · 铃瑚 & 清兰的玉兔团子补给站（兑换团子/女儿发饰/车内挂件）"));
	}
	return FText::FromString(TEXT("[E] 靠近星光残影 · 与秘封俱乐部（莲子 & 梅莉）对话"));
}

void ATouhouEncounterActor::InteractWithEncounter(AMoonTravelCharacter* Player)
{
	if (!Player) return;

	UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>();
	if (UMoonAudioSubsystem* Audio = GetWorld()->GetSubsystem<UMoonAudioSubsystem>())
	{
		Audio->PlayPetChime();
	}

	if (EncounterKind == ETouhouEncounterKind::RingoSeiranDangoStall)
	{
		// 打开铃瑚 & 清兰玉兔团子商店 UI！
		Player->OpenMenuMode(EMoonMenuMode::DangoShop);
		if (Sub && Sub->GetCompanion() && Sub->GetCompanion()->GrowthStage != ERabbitGrowthStage::NotFound)
		{
			Sub->GetCompanion()->SayBubble(FText::FromString(TEXT("铃瑚姐姐、清兰姐姐！团子好香呀——欸嘿嘿别捏我脸啦！")), 6.5f);
		}
		return;
	}

	// 秘封俱乐部（莲子 & 梅莉）多轮观星对话 + 赠送隐藏磁带
	static const TCHAR* Lines[3] = {
		TEXT("莲子：“不可思议呢，梅莉！我们真的透过境界看到了正在月球晨昏线上旅行的房车！”\n梅莉：“而且车里还坐着一只满眼都是星光的小月兔呢。”"),
		TEXT("梅莉：“把这盘我们在京都旧书店咖啡馆录下的磁带送给你们吧。在无声的月面上，有音乐和彼此陪伴就不孤单了。”"),
		TEXT("莲子：“每当我们在地球上抬头看满月，就知道晨昏线上有一辆温暖的车正载着你们回家。下次有空再一起看星星吧！”")
	};

	const int32 Idx = FMath::Min(DialogueStep, 2);
	DialogueStep++;

	if (Sub)
	{
		Sub->bMetSecretSealingClub = true;
		Sub->BroadcastRadioMessage(FText::FromString(TEXT("【秘封俱乐部 · 宇佐见莲子 & 玛艾露贝莉】")), FText::FromString(Lines[Idx]));

		if (DialogueStep == 2)
		{
			if (ALunarRover* Rover = Sub->GetRover())
			{
				const FText NewTape = Rover->UnlockNextHiddenTape();
				if (!NewTape.IsEmpty())
				{
					Player->ShowNotice(FText::FromString(FString::Printf(TEXT("获得秘封俱乐部赠礼！解锁新磁带：《%s》！"), *NewTape.ToString())), 7.0f);
				}
			}
			Sub->AddJournalEntry(
				FText::FromString(TEXT("虹湾观星崖的星光邂逅")),
				FText::FromString(TEXT("在悬崖边的旧观测站遇见了自称‘秘封俱乐部’的两位少女残影，她们送了我们一盘带着地球咖啡馆气息的磁带。"))
			);
		}
	}
}

void ATouhouEncounterActor::BuildVisuals()
{
	if (EncounterKind == ETouhouEncounterKind::RingoSeiranDangoStall)
	{
		// 暖橙色温控团子摊 + 铃瑚（暖橙）& 清兰（淡蓝）
		StallBaseMesh->SetRelativeLocation(FVector(0.0f, -60.0f, 65.0f));
		StallBaseMesh->SetRelativeScale3D(FVector(2.8f, 1.3f, 1.3f));
		StallRoofMesh->SetRelativeLocation(FVector(0.0f, -60.0f, 195.0f));
		StallRoofMesh->SetRelativeScale3D(FVector(3.4f, 2.0f, 0.28f));

		CharAMesh->SetRelativeScale3D(FVector(0.45f, 0.45f, 1.15f));
		CharBMesh->SetRelativeScale3D(FVector(0.45f, 0.45f, 1.15f));

		if (auto* M1 = StallBaseMesh->CreateAndSetMaterialInstanceDynamic(0)) M1->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.86f, 0.54f, 0.26f, 1.0f));
		if (auto* M2 = StallRoofMesh->CreateAndSetMaterialInstanceDynamic(0)) M2->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.98f, 0.85f, 0.36f, 1.0f));
		if (auto* M3 = CharAMesh->CreateAndSetMaterialInstanceDynamic(0))     M3->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.98f, 0.58f, 0.22f, 1.0f)); // 铃瑚暖橙
		if (auto* M4 = CharBMesh->CreateAndSetMaterialInstanceDynamic(0))     M4->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.32f, 0.58f, 0.96f, 1.0f)); // 清兰苍蓝
		EncounterLight->SetLightColor(FLinearColor(1.0f, 0.78f, 0.38f));
	}
	else
	{
		// 虹湾观星台星光残影 + 莲子（深紫金）& 梅莉（淡紫粉）
		StallBaseMesh->SetRelativeLocation(FVector(0.0f, -70.0f, 35.0f));
		StallBaseMesh->SetRelativeScale3D(FVector(2.6f, 2.6f, 0.4f));
		StallRoofMesh->SetRelativeLocation(FVector(0.0f, -70.0f, 220.0f));
		StallRoofMesh->SetRelativeScale3D(FVector(0.35f, 0.35f, 2.6f)); // 观星望远镜塔柱

		CharAMesh->SetRelativeScale3D(FVector(0.42f, 0.42f, 1.25f));
		CharBMesh->SetRelativeScale3D(FVector(0.42f, 0.42f, 1.22f));

		if (auto* M1 = StallBaseMesh->CreateAndSetMaterialInstanceDynamic(0)) M1->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.28f, 0.25f, 0.48f, 1.0f));
		if (auto* M2 = StallRoofMesh->CreateAndSetMaterialInstanceDynamic(0)) M2->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.65f, 0.72f, 0.98f, 1.0f));
		if (auto* M3 = CharAMesh->CreateAndSetMaterialInstanceDynamic(0))     M3->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.46f, 0.32f, 0.78f, 1.0f)); // 莲子深紫
		if (auto* M4 = CharBMesh->CreateAndSetMaterialInstanceDynamic(0))     M4->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.92f, 0.64f, 0.96f, 1.0f)); // 梅莉梦幻紫粉
		EncounterLight->SetLightColor(FLinearColor(0.64f, 0.56f, 1.0f));
	}
}
