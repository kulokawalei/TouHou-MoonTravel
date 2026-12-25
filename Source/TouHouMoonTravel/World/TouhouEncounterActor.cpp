// Copyright TouHou MoonTravel. All Rights Reserved.

#include "World/TouhouEncounterActor.h"
#include "Core/MoonPixelArtSubsystem.h"
#include "ProceduralMeshComponent.h"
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
	StallBaseMesh->SetCastShadow(false);
	if (CubeFinder.Succeeded()) StallBaseMesh->SetStaticMesh(CubeFinder.Object);
	if (MatFinder.Succeeded()) StallBaseMesh->SetMaterial(0, MatFinder.Object);

	StallRoofMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("StallRoofMesh"));
	StallRoofMesh->SetupAttachment(RootScene);
	StallRoofMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	StallRoofMesh->SetCastShadow(false);
	if (CubeFinder.Succeeded()) StallRoofMesh->SetStaticMesh(CubeFinder.Object);
	if (MatFinder.Succeeded()) StallRoofMesh->SetMaterial(0, MatFinder.Object);

	CharAMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CharAMesh"));
	CharAMesh->SetupAttachment(RootScene);
	CharAMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	CharAMesh->SetCastShadow(false);
	if (CylFinder.Succeeded()) CharAMesh->SetStaticMesh(CylFinder.Object);
	if (MatFinder.Succeeded()) CharAMesh->SetMaterial(0, MatFinder.Object);

	CharBMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CharBMesh"));
	CharBMesh->SetupAttachment(RootScene);
	CharBMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	CharBMesh->SetCastShadow(false);
	if (CylFinder.Succeeded()) CharBMesh->SetStaticMesh(CylFinder.Object);
	if (MatFinder.Succeeded()) CharBMesh->SetMaterial(0, MatFinder.Object);

	EncounterLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("EncounterLight"));
	EncounterLight->SetupAttachment(RootScene);
	EncounterLight->SetRelativeLocation(FVector(0.0f, 120.0f, 195.0f));
	EncounterLight->bUseInverseSquaredFalloff = false;
	EncounterLight->LightFalloffExponent = 2.0f;
	EncounterLight->SetAttenuationRadius(980.0f);
	EncounterLight->SetLightColor(FLinearColor(1.0f, 0.74f, 0.38f));
	EncounterLight->SetIntensity(7.2f);
	EncounterLight->SetCastShadows(false);
	EncounterLight->SetVisibility(true);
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

	// 像素风客串立牌温柔呼吸浮律（未接入贴图时保留旧蹦跳）
	if (EncounterPixelSprite)
	{
		const float GentleBreath = 1.0f + 0.014f * FMath::Sin(AnimTime * 2.4f);
		EncounterPixelSprite->SetRelativeScale3D(FVector(1.0f, 1.0f, GentleBreath));
	}
	else
	{
		const float Bob = FMath::Abs(FMath::Sin(AnimTime * 2.6f)) * 14.0f;
		CharAMesh->SetRelativeLocation(FVector(-75.0f, 45.0f, 75.0f + Bob));
		CharBMesh->SetRelativeLocation(FVector(75.0f, 45.0f, 75.0f + (14.0f - Bob)));
	}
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
	if (UWorld* World = GetWorld())
	{
		if (UMoonPixelArtSubsystem* PixelSub = World->GetSubsystem<UMoonPixelArtSubsystem>())
		{
			const bool bIsDango = (EncounterKind == ETouhouEncounterKind::RingoSeiranDangoStall);
			const FString PngFile = bIsDango ? TEXT("dango_stall.png") : TEXT("secret_sealing_club.png");
			const float TargetW = bIsDango ? 540.0f : 660.0f;

			if (!EncounterPixelSprite)
			{
				EncounterPixelSprite = PixelSub->CreatePixelSpriteQuad(
					this, RootScene, TEXT("EncounterPixelSprite"),
					PngFile, TargetW, 0.0f, true, false, FVector(0.0f, -20.0f, 10.0f));
			}
			else
			{
				PixelSub->UpdatePixelSpriteQuad(EncounterPixelSprite, PngFile, TargetW, 0.0f, true, false);
			}

			if (EncounterPixelSprite)
			{
				StallBaseMesh->SetVisibility(false);
				StallRoofMesh->SetVisibility(false);
				CharAMesh->SetVisibility(false);
				CharBMesh->SetVisibility(false);
				if (EncounterLight)
				{
					EncounterLight->SetLightColor(bIsDango ? FLinearColor(1.0f, 0.72f, 0.34f) : FLinearColor(0.92f, 0.76f, 0.98f));
					EncounterLight->SetIntensity(bIsDango ? 7.6f : 6.4f);
				}
				return;
			}
		}
	}

	if (EncounterKind == ETouhouEncounterKind::RingoSeiranDangoStall)
	{
		StallBaseMesh->SetRelativeLocation(FVector(0.0f, -55.0f, 80.0f));
		StallBaseMesh->SetRelativeScale3D(FVector(3.2f, 0.14f, 1.6f));
		StallRoofMesh->SetRelativeLocation(FVector(0.0f, -45.0f, 195.0f));
		StallRoofMesh->SetRelativeScale3D(FVector(3.8f, 0.16f, 0.45f));

		CharAMesh->SetRelativeScale3D(FVector(0.62f, 0.10f, 1.45f));
		CharBMesh->SetRelativeScale3D(FVector(0.62f, 0.10f, 1.45f));

		if (auto* M1 = StallBaseMesh->CreateAndSetMaterialInstanceDynamic(0)) M1->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.86f, 0.54f, 0.26f, 1.0f));
		if (auto* M2 = StallRoofMesh->CreateAndSetMaterialInstanceDynamic(0)) M2->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.98f, 0.85f, 0.36f, 1.0f));
		if (auto* M3 = CharAMesh->CreateAndSetMaterialInstanceDynamic(0))     M3->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.98f, 0.58f, 0.22f, 1.0f));
		if (auto* M4 = CharBMesh->CreateAndSetMaterialInstanceDynamic(0))     M4->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.32f, 0.58f, 0.96f, 1.0f));
	}
	else
	{
		StallBaseMesh->SetRelativeLocation(FVector(0.0f, -65.0f, 55.0f));
		StallBaseMesh->SetRelativeScale3D(FVector(3.2f, 0.14f, 1.1f));
		StallRoofMesh->SetRelativeLocation(FVector(0.0f, -55.0f, 200.0f));
		StallRoofMesh->SetRelativeScale3D(FVector(0.45f, 0.14f, 2.5f));

		CharAMesh->SetRelativeScale3D(FVector(0.58f, 0.10f, 1.55f));
		CharBMesh->SetRelativeScale3D(FVector(0.58f, 0.10f, 1.50f));

		if (auto* M1 = StallBaseMesh->CreateAndSetMaterialInstanceDynamic(0)) M1->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.28f, 0.25f, 0.48f, 1.0f));
		if (auto* M2 = StallRoofMesh->CreateAndSetMaterialInstanceDynamic(0)) M2->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.65f, 0.72f, 0.98f, 1.0f));
		if (auto* M3 = CharAMesh->CreateAndSetMaterialInstanceDynamic(0))     M3->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.46f, 0.32f, 0.78f, 1.0f));
		if (auto* M4 = CharBMesh->CreateAndSetMaterialInstanceDynamic(0))     M4->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.92f, 0.64f, 0.96f, 1.0f));
	}
}
