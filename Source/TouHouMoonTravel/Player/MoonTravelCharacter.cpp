// Copyright TouHou MoonTravel. All Rights Reserved.

#include "Player/MoonTravelCharacter.h"
#include "Systems/TerminatorSubsystem.h"
#include "Systems/MoonAudioManager.h"
#include "Vehicle/LunarRover.h"
#include "Companion/MoonRabbitCompanion.h"
#include "World/MoonScrapPickup.h"
#include "World/RoadFacility.h"
#include "World/HomeDomeBase.h"
#include "World/TouhouEncounterActor.h"
#include "World/CampTentActor.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "EngineUtils.h"
#include "Engine/World.h"

AMoonTravelCharacter::AMoonTravelCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 540.0f, 0.0f);
	GetCharacterMovement()->MaxWalkSpeed = 520.0f;
	GetCharacterMovement()->GravityScale = 0.55f;

	// 纯 2D 顶视正交相机：始终以玩家为中心，1:1 贴合概念图横版卷轴视角！
	// Pitch = -90° 垂直向下俯视，Yaw = -90° 使屏幕右 = +X（载具路线 ->），屏幕上 = -Y，屏幕下 = +Y
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 2200.0f;
	CameraBoom->SetRelativeRotation(FRotator(-90.0f, -90.0f, 0.0f));
	CameraBoom->bUsePawnControlRotation = false;
	CameraBoom->bInheritPitch = false;
	CameraBoom->bInheritYaw = false;
	CameraBoom->bInheritRoll = false;
	CameraBoom->bDoCollisionTest = false;
	CameraBoom->bEnableCameraLag = true;
	CameraBoom->CameraLagSpeed = 7.0f;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;
	FollowCamera->ProjectionMode = ECameraProjectionMode::Orthographic;
	FollowCamera->bAutoCalculateOrthoPlanes = false;
	FollowCamera->OrthoWidth = 2800.0f;
	FollowCamera->OrthoNearClipPlane = 10.0f;
	FollowCamera->OrthoFarClipPlane = 10000.0f;

	// 纯 2D 顶视占位美术：亮绿色圆点身体 + 金色圆形面罩 + 前方朝向小标（呼应概念图绿圈玩家！）
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MatFinder(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	SuitBodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SuitBodyMesh"));
	SuitBodyMesh->SetupAttachment(RootComponent);
	SuitBodyMesh->SetRelativeLocation(FVector(0.0f, 0.0f, -52.0f));
	SuitBodyMesh->SetRelativeScale3D(FVector(1.05f, 1.05f, 0.06f));
	SuitBodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SuitBodyMesh->SetCastShadow(false);
	if (CylFinder.Succeeded()) SuitBodyMesh->SetStaticMesh(CylFinder.Object);
	if (MatFinder.Succeeded()) SuitBodyMesh->SetMaterial(0, MatFinder.Object);

	HelmetMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HelmetMesh"));
	HelmetMesh->SetupAttachment(RootComponent);
	HelmetMesh->SetRelativeLocation(FVector(14.0f, 0.0f, -46.0f));
	HelmetMesh->SetRelativeScale3D(FVector(0.58f, 0.58f, 0.06f));
	HelmetMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	HelmetMesh->SetCastShadow(false);
	if (CylFinder.Succeeded()) HelmetMesh->SetStaticMesh(CylFinder.Object);
	if (MatFinder.Succeeded()) HelmetMesh->SetMaterial(0, MatFinder.Object);

	BackpackMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BackpackMesh"));
	BackpackMesh->SetupAttachment(RootComponent);
	BackpackMesh->SetRelativeLocation(FVector(-42.0f, 0.0f, -49.0f));
	BackpackMesh->SetRelativeScale3D(FVector(0.32f, 0.62f, 0.06f));
	BackpackMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BackpackMesh->SetCastShadow(false);
	if (CubeFinder.Succeeded()) BackpackMesh->SetStaticMesh(CubeFinder.Object);
	if (MatFinder.Succeeded()) BackpackMesh->SetMaterial(0, MatFinder.Object);
}

void AMoonTravelCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (auto* M1 = SuitBodyMesh->CreateAndSetMaterialInstanceDynamic(0)) M1->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.30f, 0.88f, 0.42f, 1.0f)); // 概念图亮绿玩家圈
	if (auto* M2 = HelmetMesh->CreateAndSetMaterialInstanceDynamic(0))   M2->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.98f, 0.80f, 0.28f, 1.0f)); // 金色宇航面罩
	if (auto* M3 = BackpackMesh->CreateAndSetMaterialInstanceDynamic(0)) M3->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.94f, 0.96f, 0.99f, 1.0f)); // 洁白氧气背包

	ShowNotice(FText::FromString(TEXT("2D 月面晨昏线：宜居带一直在向右移动！带内可自由走动拾荒，车初始无温度带，按 [Q] 开启慢速伴行追随晨昏线吧~")), 9.0f);
}

void AMoonTravelCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (NoticeTimer > 0.0f)
	{
		NoticeTimer = FMath::Max(0.0f, NoticeTimer - DeltaTime);
	}

	UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>();
	ALunarRover* Rover = Sub ? Sub->GetRover() : nullptr;

	// 2D 正交视窗宽度动态平滑缩放（始终以玩家为中心）
	const float DesiredOrthoWidth = bAmbientCruiseMode ? 4300.0f : (bInRover ? 3600.0f : 2750.0f);
	FollowCamera->OrthoWidth = FMath::FInterpTo(FollowCamera->OrthoWidth, DesiredOrthoWidth, DeltaTime, 4.2f);

	if (bInRover && Rover)
	{
		SetActorLocation(Rover->GetActorLocation() + FVector(0.0f, 0.0f, 120.0f));
	}
	else if (Sub)
	{
		FVector Loc = GetActorLocation();
		const float ClampedY = FMath::Clamp(Loc.Y, -Sub->MapHalfWidthY + 80.0f, Sub->MapHalfWidthY - 80.0f);
		const float ClampedX = FMath::Clamp(Loc.X, -600.0f, Sub->LoopLength + 600.0f);
		if (!FMath::IsNearlyEqual(Loc.Y, ClampedY) || !FMath::IsNearlyEqual(Loc.X, ClampedX))
		{
			Loc.X = ClampedX;
			Loc.Y = ClampedY;
			SetActorLocation(Loc);
		}
	}

	// 离开露营帐篷太远时自动收起帐篷
	if (ActiveCampTent && FVector::Dist2D(GetActorLocation(), ActiveCampTent->GetActorLocation()) > 950.0f)
	{
		ActiveCampTent->Destroy();
		ActiveCampTent = nullptr;
	}

	UpdateThermalState(DeltaTime);
	UpdateContextPrompt();
}

void AMoonTravelCharacter::ApplyPlanarMoveInput(float RightX, float UpNegY)
{
	if (CurrentMenuMode != EMoonMenuMode::None)
	{
		return;
	}

	UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>();
	ALunarRover* Rover = Sub ? Sub->GetRover() : nullptr;

	if (bInRover)
	{
		if (Rover)
		{
			Rover->ManualThrottleInput = RightX;
		}
		return;
	}

	if (Rover)
	{
		Rover->ManualThrottleInput = 0.0f;
	}

	if (FMath::Abs(RightX) > KINDA_SMALL_NUMBER)
	{
		AddMovementInput(FVector(1.0f, 0.0f, 0.0f), RightX);
	}
	if (FMath::Abs(UpNegY) > KINDA_SMALL_NUMBER)
	{
		AddMovementInput(FVector(0.0f, -1.0f, 0.0f), UpNegY);
	}
}

void AMoonTravelCharacter::UpdateThermalState(float DeltaTime)
{
	UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>();
	if (!Sub) return;

	// 露营恒温帐篷提供临时舒适保护
	if (!bInRover && ActiveCampTent && FVector::Dist2D(GetActorLocation(), ActiveCampTent->GetActorLocation()) <= 480.0f)
	{
		bInThermalProtection = true;
		ThermalProtectionSource = TEXT("恒温露营小帐篷");
		CurrentAmbientTempC = 24.0f;
		SuitComfortPercent = FMath::Clamp(SuitComfortPercent + 22.0f * DeltaTime, 0.0f, 100.0f);
		return;
	}

	// 车初始不提供外部温度带！仅当家园 Lv.1 解锁车载恒温罩后，车厢内外才自带恒温保护
	const ALunarRover* Rover = Sub->GetRover();
	if (bInRover && Rover && Rover->HasThermalField())
	{
		bInThermalProtection = true;
		ThermalProtectionSource = TEXT("车载恒温护盾");
		CurrentAmbientTempC = Sub->ComfortableTempC;
		SuitComfortPercent = FMath::Clamp(SuitComfortPercent + 24.0f * DeltaTime, 0.0f, 100.0f);
		return;
	}

	CurrentAmbientTempC = Sub->EvaluateTemperatureAtLocation(GetActorLocation(), bInThermalProtection, ThermalProtectionSource);

	if (bInThermalProtection || (CurrentAmbientTempC >= 0.0f && CurrentAmbientTempC <= 45.0f))
	{
		SuitComfortPercent = FMath::Clamp(SuitComfortPercent + 18.0f * DeltaTime, 0.0f, 100.0f);
	}
	else
	{
		// 处于移动晨昏线之外的黑夜极寒或白昼灼热区：
		// 未升级恒温带的月球车外壳只能稍微减缓掉温速度，仍需追上移动中的晨昏线！
		const float Severity = (CurrentAmbientTempC < 0.0f)
			? FMath::Clamp(-CurrentAmbientTempC / 120.0f, 0.30f, 1.8f)
			: FMath::Clamp((CurrentAmbientTempC - 45.0f) / 75.0f, 0.30f, 1.8f);
		const float CabinMitigation = bInRover ? 0.55f : 1.0f;
		SuitComfortPercent = FMath::Clamp(SuitComfortPercent - 7.5f * Severity * CabinMitigation * DeltaTime, 0.0f, 100.0f);

		// 治愈向兜底机制：舒适度归零时温和地把车与玩家牵引回当前晨昏线宜居带中心
		if (SuitComfortPercent <= 0.1f)
		{
			SuitComfortPercent = 72.0f;
			if (ALunarRover* MutRover = Sub->GetRover())
			{
				const FVector SafeCenter(Sub->TerminatorCenterX, 0.0f, 0.0f);
				MutRover->SetActorLocation(SafeCenter);
				bInRover = true;
				MutRover->bPlayerInside = true;
				GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				SetActorHiddenInGame(true);
				SetActorLocation(SafeCenter + FVector(0.0f, 0.0f, 120.0f));
				ShowNotice(FText::FromString(TEXT("被移动的晨昏线甩出宜居带啦！应急推进器把你们温柔地送回了宜居带中心~")), 7.0f);
				if (AMoonRabbitCompanion* Rabbit = Sub->GetCompanion())
				{
					if (Rabbit->GrowthStage != ERabbitGrowthStage::NotFound)
					{
						Rabbit->SayBubble(FText::FromString(TEXT("呼…好险！晨昏线一直在往前走呢，快按 [Q] 开启慢速伴行跟紧它，或者回家升 Lv.1 给车装上恒温带吧！")), 8.5f);
					}
				}
			}
		}
	}
}

void AMoonTravelCharacter::UpdateContextPrompt()
{
	ContextInteractPrompt = FText::GetEmpty();
	if (CurrentMenuMode != EMoonMenuMode::None) return;

	UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>();
	if (!Sub) return;

	if (bInRover)
	{
		ContextInteractPrompt = FText::FromString(TEXT("[E] 下车拾荒  |  [C] 车厢微交互(盖毯/涂鸦/发饰)  |  [V] 停车露营情绪树洞  |  [Z] 沉浸巡航"));
		return;
	}

	const FVector MyLoc = GetActorLocation();

	// 1. 路边待收养的小月兔
	if (AMoonRabbitCompanion* Rabbit = Sub->GetCompanion())
	{
		if (Rabbit->GrowthStage == ERabbitGrowthStage::NotFound && FVector::Dist2D(MyLoc, Rabbit->GetActorLocation()) <= 280.0f)
		{
			ContextInteractPrompt = FText::FromString(TEXT("[E] 轻轻抱起发抖的小月兔，带她上车回家"));
			return;
		}
	}

	// 2. 路侧东方客串实体（铃瑚清兰团子补给站 / 秘封俱乐部星光残影）
	for (TActorIterator<ATouhouEncounterActor> It(GetWorld()); It; ++It)
	{
		if (ATouhouEncounterActor* Enc = *It)
		{
			if (FVector::Dist2D(MyLoc, Enc->GetActorLocation()) <= 360.0f)
			{
				ContextInteractPrompt = Enc->GetInteractPrompt();
				return;
			}
		}
	}

	// 3. 附近废品/漂流物
	AMoonScrapPickup* NearestScrap = nullptr;
	float BestScrapDist = 250.0f;
	for (TActorIterator<AMoonScrapPickup> It(GetWorld()); It; ++It)
	{
		AMoonScrapPickup* Scrap = *It;
		if (Scrap && !Scrap->IsCollected())
		{
			const float D = FVector::Dist2D(MyLoc, Scrap->GetActorLocation());
			if (D < BestScrapDist)
			{
				BestScrapDist = D;
				NearestScrap = Scrap;
			}
		}
	}
	if (NearestScrap)
	{
		ContextInteractPrompt = FText::FromString(FString::Printf(TEXT("[E] 拾取 · %s"), *NearestScrap->ItemName.ToString()));
		return;
	}

	// 4. 附近永久设施
	for (const TWeakObjectPtr<ARoadFacility>& WeakFac : Sub->GetFacilities())
	{
		if (ARoadFacility* Fac = WeakFac.Get())
		{
			if (FVector::Dist2D(MyLoc, Fac->GetActorLocation()) <= 280.0f)
			{
				ContextInteractPrompt = Fac->GetInteractPrompt();
				return;
			}
		}
	}

	// 5. 月球车上车
	if (ALunarRover* Rover = Sub->GetRover())
	{
		if (FVector::Dist2D(MyLoc, Rover->GetActorLocation()) <= 380.0f)
		{
			ContextInteractPrompt = FText::FromString(TEXT("[E] 回到温暖的月球车内"));
			return;
		}
	}

	// 6. 家园穹顶升级 & 茶会
	if (AHomeDomeBase* Dome = Sub->GetHomeDome())
	{
		if (FVector::Dist2D(MyLoc, Dome->GetActorLocation()) <= Dome->GetSafeRadius())
		{
			ContextInteractPrompt = Dome->GetNextUpgradePrompt();
		}
	}
}

void AMoonTravelCharacter::PrimaryInteract()
{
	if (CurrentMenuMode != EMoonMenuMode::None) return;

	if (bInRover)
	{
		ToggleEnterExitRover();
		return;
	}

	UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>();
	if (!Sub) return;

	const FVector MyLoc = GetActorLocation();

	// 1. 收养小月兔
	if (AMoonRabbitCompanion* Rabbit = Sub->GetCompanion())
	{
		if (Rabbit->GrowthStage == ERabbitGrowthStage::NotFound && FVector::Dist2D(MyLoc, Rabbit->GetActorLocation()) <= 280.0f)
		{
			Rabbit->AdoptRabbit();
			ShowNotice(FText::FromString(TEXT("你在月面废墟里捡到了一只小月兔！她现在住进了你的月球车。")), 7.0f);
			Sub->SaveJourneyToDisk(this);
			return;
		}
	}

	// 2. 与东方客串实体交互（铃瑚清兰团子商店 / 秘封俱乐部残影）
	for (TActorIterator<ATouhouEncounterActor> It(GetWorld()); It; ++It)
	{
		if (ATouhouEncounterActor* Enc = *It)
		{
			if (FVector::Dist2D(MyLoc, Enc->GetActorLocation()) <= 360.0f)
			{
				Enc->InteractWithEncounter(this);
				return;
			}
		}
	}

	// 3. 拾取最近的废品/遗物/漂流物
	AMoonScrapPickup* NearestScrap = nullptr;
	float BestDist = 250.0f;
	for (TActorIterator<AMoonScrapPickup> It(GetWorld()); It; ++It)
	{
		AMoonScrapPickup* Scrap = *It;
		if (Scrap && !Scrap->IsCollected())
		{
			const float D = FVector::Dist2D(MyLoc, Scrap->GetActorLocation());
			if (D < BestDist)
			{
				BestDist = D;
				NearestScrap = Scrap;
			}
		}
	}
	if (NearestScrap)
	{
		switch (NearestScrap->Category)
		{
		case EScrapCategory::BasicAlloy:       Inventory.BasicAlloy += NearestScrap->Quantity; break;
		case EScrapCategory::MoonCapitalRelic: Inventory.MoonCapitalRelic += NearestScrap->Quantity; break;
		case EScrapCategory::GensokyoDrift:    Inventory.GensokyoDrift += NearestScrap->Quantity; break;
		}

		if (UMoonAudioSubsystem* Audio = GetWorld()->GetSubsystem<UMoonAudioSubsystem>())
		{
			Audio->PlayPickupChime();
		}

		// 若捡到辉夜竹简或磁带，解锁隐藏睡前故事或磁带！
		const FString NameStr = NearestScrap->ItemName.ToString();
		if (NameStr.Contains(TEXT("竹简")) || NameStr.Contains(TEXT("绘本")))
		{
			Sub->BambooStoriesUnlocked = FMath::Min(5, Sub->BambooStoriesUnlocked + 1);
		}
		else if (NameStr.Contains(TEXT("磁带")) || NameStr.Contains(TEXT("乐谱")))
		{
			if (ALunarRover* Rover = Sub->GetRover())
			{
				Rover->UnlockNextHiddenTape();
			}
		}

		ShowNotice(FText::FromString(FString::Printf(TEXT("拾取了【%s】x%d！"), *NameStr, NearestScrap->Quantity)), 4.5f);

		if (AMoonRabbitCompanion* Rabbit = Sub->GetCompanion())
		{
			if (Rabbit->GrowthStage != ERabbitGrowthStage::NotFound)
			{
				Rabbit->SayBubble(NearestScrap->RabbitComment, 6.0f);
				Rabbit->AffectionPoints += 2;
			}
		}

		NearestScrap->Collect();
		return;
	}

	// 4. 与附近的永久设施交互
	for (const TWeakObjectPtr<ARoadFacility>& WeakFac : Sub->GetFacilities())
	{
		if (ARoadFacility* Fac = WeakFac.Get())
		{
			if (FVector::Dist2D(MyLoc, Fac->GetActorLocation()) <= 280.0f)
			{
				const FText Msg = Fac->InteractWithFacility(this);
				if (!Msg.IsEmpty()) ShowNotice(Msg, 6.0f);
				return;
			}
		}
	}

	// 5. 靠近月球车则上车
	if (ALunarRover* Rover = Sub->GetRover())
	{
		if (FVector::Dist2D(MyLoc, Rover->GetActorLocation()) <= 380.0f)
		{
			ToggleEnterExitRover();
			return;
		}
	}

	// 6. 在家园穹顶内按 [E] 采收温室 / 开家园小茶会！
	if (AHomeDomeBase* Dome = Sub->GetHomeDome())
	{
		if (FVector::Dist2D(MyLoc, Dome->GetActorLocation()) <= Dome->GetSafeRadius())
		{
			const FText TeaMsg = Dome->InteractHomeTeaParty(this);
			if (!TeaMsg.IsEmpty()) ShowNotice(TeaMsg, 7.0f);
			return;
		}
	}
}

void AMoonTravelCharacter::ToggleEnterExitRover()
{
	UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>();
	ALunarRover* Rover = Sub ? Sub->GetRover() : nullptr;
	if (!Rover) return;

	if (!bInRover)
	{
		if (ActiveCampTent)
		{
			ActiveCampTent->Destroy();
			ActiveCampTent = nullptr;
		}
		bInRover = true;
		Rover->bPlayerInside = true;
		GetCharacterMovement()->StopMovementImmediately();
		GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		SetActorHiddenInGame(true);
		SetActorLocation(Rover->GetActorLocation() + FVector(0.0f, 0.0f, 120.0f));
		ShowNotice(FText::FromString(TEXT("已进入温暖的月球车！按 [Q] 巡航 / [C] 车厢微交互 / [Z] 沉浸挂机陪伴。")), 4.5f);
	}
	else
	{
		bAmbientCruiseMode = false;
		bInRover = false;
		Rover->bPlayerInside = false;
		Rover->ManualThrottleInput = 0.0f;
		SetActorLocation(Rover->GetExitLocation());
		SetActorHiddenInGame(false);
		GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		ShowNotice(FText::FromString(TEXT("已下车！可在晨昏线附近拾荒，或按 [Tab]+[F] 建造 11 种永久路侧设施。")), 4.5f);
	}
}

void AMoonTravelCharacter::CycleSelectedFacility()
{
	const uint8 NextIdx = (static_cast<uint8>(SelectedFacilityType) + 1) % MoonTravelText::TotalFacilityCount;
	SelectedFacilityType = static_cast<EFacilityType>(NextIdx);
	const FFacilityRecipe R = MoonTravelText::GetFacilityRecipe(SelectedFacilityType);
	ShowNotice(FText::FromString(FString::Printf(TEXT("切换建造蓝图 (%d/11)：%s（合金x%d 遗物x%d 漂流物x%d）"),
		NextIdx + 1, *R.DisplayName.ToString(), R.AlloyCost, R.RelicCost, R.DriftCost)), 4.5f);
}

void AMoonTravelCharacter::BuildSelectedFacility()
{
	if (bInRover)
	{
		ShowNotice(FText::FromString(TEXT("请先按 [E] 下车，再在公路上下两侧建造永久设施哦！")), 4.0f);
		return;
	}

	UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>();
	if (!Sub) return;

	FVector BuildLoc = GetActorLocation();
	BuildLoc.Z = 0.0f;
	if (FMath::Abs(BuildLoc.Y) < 220.0f)
	{
		BuildLoc.Y = (BuildLoc.Y >= 0.0f) ? 260.0f : -260.0f;
	}

	const FFacilityRecipe Recipe = MoonTravelText::GetFacilityRecipe(SelectedFacilityType);
	if (!Inventory.Spend(Recipe.AlloyCost, Recipe.RelicCost, Recipe.DriftCost))
	{
		ShowNotice(FText::FromString(FString::Printf(TEXT("物资不足！建造【%s】需要 合金x%d、月都遗物x%d、幻想乡漂流物x%d。"),
			*Recipe.DisplayName.ToString(), Recipe.AlloyCost, Recipe.RelicCost, Recipe.DriftCost)), 5.0f);
		return;
	}

	FString SignNote;
	if (SelectedFacilityType == EFacilityType::GraffitiSignpost)
	{
		const FString SegName = MoonTravelText::GetSegmentDisplayName(Sub->GetSegmentAtX(BuildLoc.X)).ToString();
		SignNote = FString::Printf(TEXT("第%d圈·%s：用蜡笔画了一只长耳朵小月兔和一辆蓝房车~"), Sub->CurrentCycle, *SegName);
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (ARoadFacility* NewFacility = GetWorld()->SpawnActor<ARoadFacility>(ARoadFacility::StaticClass(), BuildLoc, FRotator::ZeroRotator, Params))
	{
		NewFacility->InitializeFacility(SelectedFacilityType, Sub->CurrentCycle, SignNote);
		if (UMoonAudioSubsystem* Audio = GetWorld()->GetSubsystem<UMoonAudioSubsystem>())
		{
			Audio->PlayBuildChord();
		}

		ShowNotice(FText::FromString(FString::Printf(TEXT("成功在路侧建成永久设施【%s】！它已自动保存，以后每一圈路过都会在这里守候！"),
			*Recipe.DisplayName.ToString())), 6.0f);

		if (AMoonRabbitCompanion* Rabbit = Sub->GetCompanion())
		{
			Rabbit->NotifyCoopAction(FString::Printf(TEXT("建造%s"), *Recipe.DisplayName.ToString()));
		}

		Sub->SaveJourneyToDisk(this);
	}
}

void AMoonTravelCharacter::TakePolaroidPhoto(bool bFromStand)
{
	UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>();
	if (!Sub) return;

	if (UMoonAudioSubsystem* Audio = GetWorld()->GetSubsystem<UMoonAudioSubsystem>())
	{
		Audio->PlayShutterClick();
	}

	FPolaroidRecord Record;
	Record.CycleNumber = Sub->CurrentCycle;
	Record.Segment = Sub->GetSegmentAtX(GetActorLocation().X);
	Record.bFromPhotoStand = bFromStand;

	if (AMoonRabbitCompanion* Rabbit = Sub->GetCompanion())
	{
		Record.RabbitStage = Rabbit->GrowthStage;
		Record.RabbitHandwrittenNote = Rabbit->GeneratePhotoNote(Record.Segment, bFromStand);
		if (Rabbit->GrowthStage != ERabbitGrowthStage::NotFound)
		{
			Rabbit->AffectionPoints += 5;
			Rabbit->TalkCareScore += 1.0f;
			Rabbit->SayBubble(Record.RabbitHandwrittenNote, 7.0f);
		}
	}

	PolaroidAlbum.Add(Record);
	ShowNotice(FText::FromString(FString::Printf(TEXT("咔嚓！拍立得洗好啦（按 [J] 查看手账相册，共 %d 张）：%s"),
		PolaroidAlbum.Num(), *Record.RabbitHandwrittenNote.ToString())), 6.5f);
}

void AMoonTravelCharacter::TryUpgradeHomeBase()
{
	UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>();
	AHomeDomeBase* Dome = Sub ? Sub->GetHomeDome() : nullptr;
	if (!Dome) return;

	const float DistHome = FVector::Dist2D(GetActorLocation(), Dome->GetActorLocation());
	if (DistHome > Dome->GetSafeRadius() + 300.0f)
	{
		ShowNotice(FText::FromString(TEXT("需要回到起点/终点的【家园恒温穹顶】附近才能建设家园哦！")), 4.5f);
		return;
	}

	const FText Result = Dome->TryUpgradeHome(this);
	if (!Result.IsEmpty()) ShowNotice(Result, 6.5f);
}

void AMoonTravelCharacter::CallRoverHorn()
{
	if (UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>())
	{
		if (ALunarRover* Rover = Sub->GetRover())
		{
			Rover->TriggerHornCall();
		}
	}
}

void AMoonTravelCharacter::InteractWithRabbit(bool bFeedDango)
{
	UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>();
	AMoonRabbitCompanion* Rabbit = Sub ? Sub->GetCompanion() : nullptr;
	if (!Rabbit) return;

	if (bFeedDango)
	{
		if (Inventory.DangoCount <= 0)
		{
			ShowNotice(FText::FromString(TEXT("月见团子吃光啦！按 [V] 露营烤团子，或去铃瑚清兰的团子补给站补货吧~")), 5.5f);
			return;
		}
		Inventory.DangoCount--;
	}

	const FText Reply = Rabbit->PetAndChat(bFeedDango);
	ShowNotice(Reply, 5.5f);
}

void AMoonTravelCharacter::ToggleRabbitFollow()
{
	if (UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>())
	{
		if (AMoonRabbitCompanion* Rabbit = Sub->GetCompanion())
		{
			Rabbit->ToggleFollowPlayer();
		}
	}
}

void AMoonTravelCharacter::CycleRoverDriveMode()
{
	if (UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>())
	{
		if (ALunarRover* Rover = Sub->GetRover())
		{
			Rover->CycleDriveMode();
			ShowNotice(FText::FromString(FString::Printf(TEXT("月球车档位切换为：【%s】"),
				*MoonTravelText::GetDriveModeDisplayName(Rover->DriveMode).ToString())), 3.5f);
		}
	}
}

void AMoonTravelCharacter::NextRoverTape()
{
	if (UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>())
	{
		if (ALunarRover* Rover = Sub->GetRover())
		{
			const FText Tape = Rover->NextCassetteTape();
			ShowNotice(FText::FromString(FString::Printf(TEXT("车载磁带切换：《%s》"), *Tape.ToString())), 4.5f);
		}
	}
}

void AMoonTravelCharacter::OpenMenuMode(EMoonMenuMode NewMode)
{
	CurrentMenuMode = NewMode;
	if (UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>())
	{
		// 打开情绪树洞/手账/商店等界面时温柔暂停晨昏线移动，让玩家安心互动阅读
		Sub->bPauseTerminatorMotion = (NewMode != EMoonMenuMode::None);
	}
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		PC->bShowMouseCursor = (NewMode != EMoonMenuMode::None);
		if (NewMode != EMoonMenuMode::None)
		{
			FInputModeGameAndUI Mode;
			Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
			PC->SetInputMode(Mode);
		}
		else
		{
			FInputModeGameOnly Mode;
			PC->SetInputMode(Mode);
		}
	}
}

void AMoonTravelCharacter::CloseMenuMode()
{
	OpenMenuMode(EMoonMenuMode::None);
}

void AMoonTravelCharacter::ToggleMenuMode(EMoonMenuMode TargetMode)
{
	if (CurrentMenuMode == TargetMode)
	{
		CloseMenuMode();
	}
	else
	{
		bAmbientCruiseMode = false;
		OpenMenuMode(TargetMode);
	}
}

void AMoonTravelCharacter::ToggleCampTent()
{
	if (CurrentMenuMode == EMoonMenuMode::CampTreehole)
	{
		CloseMenuMode();
		if (ActiveCampTent)
		{
			ActiveCampTent->Destroy();
			ActiveCampTent = nullptr;
			ShowNotice(FText::FromString(TEXT("收好了恒温小帐篷和烤炉，继续沿着晨昏线出发吧~")), 4.0f);
		}
		return;
	}

	// 如果在车里，自动把车停稳并支起路边露营帐篷
	if (UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>())
	{
		if (ALunarRover* Rover = Sub->GetRover())
		{
			Rover->SetDriveMode(EVehicleDriveMode::Stopped);
		}
	}

	if (bInRover)
	{
		ToggleEnterExitRover();
	}

	if (!ActiveCampTent)
	{
		FVector TentLoc = GetActorLocation() + FVector(120.0f, 120.0f, 0.0f);
		TentLoc.Z = 0.0f;
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		ActiveCampTent = GetWorld()->SpawnActor<ACampTentActor>(ACampTentActor::StaticClass(), TentLoc, FRotator::ZeroRotator, Params);
		if (UMoonAudioSubsystem* Audio = GetWorld()->GetSubsystem<UMoonAudioSubsystem>())
		{
			Audio->PlayBuildChord();
		}
	}

	OpenMenuMode(EMoonMenuMode::CampTreehole);
	ShowNotice(FText::FromString(TEXT("在晨昏线宜居带支起了恒温小帐篷与烤炉！烤串团子，和女儿聊聊今天的心情吧~")), 6.0f);
}

void AMoonTravelCharacter::CookCampfireDango()
{
	if (Inventory.MoonHerbCount >= 1)
	{
		Inventory.MoonHerbCount--;
		Inventory.DangoCount += 3;
		if (UMoonAudioSubsystem* Audio = GetWorld()->GetSubsystem<UMoonAudioSubsystem>()) Audio->PlayPetChime();
		ShowNotice(FText::FromString(TEXT("滋滋作响的香气飘出来啦！用月见草烤出 3 串热乎乎的发光月见团子！")), 5.5f);
	}
	else if (Inventory.BasicAlloy >= 1)
	{
		Inventory.BasicAlloy--;
		Inventory.DangoCount += 2;
		if (UMoonAudioSubsystem* Audio = GetWorld()->GetSubsystem<UMoonAudioSubsystem>()) Audio->PlayPetChime();
		ShowNotice(FText::FromString(TEXT("用应急罐头和热炉烤出了 2 串香喷喷的月面团子！")), 5.5f);
	}
	else
	{
		Inventory.DangoCount += 1;
		ShowNotice(FText::FromString(TEXT("虽然材料不多，还是用珍藏的小茶点烤出了 1 串暖心团子！")), 5.5f);
	}
}

void AMoonTravelCharacter::ShareMoodAtCamp(EPlayerMoodTag Mood)
{
	if (UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>())
	{
		if (AMoonRabbitCompanion* Rabbit = Sub->GetCompanion())
		{
			const FText Reply = Rabbit->RespondToPlayerMood(Mood);
			ShowNotice(Reply, 8.5f);
		}
		Sub->SaveJourneyToDisk(this);
	}
}

void AMoonTravelCharacter::ReadBedtimeStoryAtCamp()
{
	if (UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>())
	{
		if (AMoonRabbitCompanion* Rabbit = Sub->GetCompanion())
		{
			const int32 MaxStory = FMath::Clamp(Sub->BambooStoriesUnlocked, 1, 5);
			const FText Story = Rabbit->ListenToBedtimeStory(StoryCursor % MaxStory);
			StoryCursor++;
			ShowNotice(Story, 9.0f);
		}
	}
}

void AMoonTravelCharacter::CabinTuckBlanket()
{
	if (UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>())
	{
		if (AMoonRabbitCompanion* Rabbit = Sub->GetCompanion())
		{
			ShowNotice(Rabbit->TuckBlanket(), 7.5f);
		}
	}
}

void AMoonTravelCharacter::CabinDoodleWindow()
{
	if (UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>())
	{
		if (ALunarRover* Rover = Sub->GetRover())
		{
			ShowNotice(Rover->DoodleOnFoggyWindow(), 7.0f);
		}
	}
}

void AMoonTravelCharacter::CabinCycleRabbitAccessory()
{
	if (UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>())
	{
		if (AMoonRabbitCompanion* Rabbit = Sub->GetCompanion())
		{
			ShowNotice(Rabbit->EquipNextUnlockedAccessory(), 6.0f);
		}
	}
}

void AMoonTravelCharacter::ShopBuyDangoPack()
{
	if (!Inventory.Spend(1, 0, 0))
	{
		ShowNotice(FText::FromString(TEXT("铃瑚：“哎呀，至少拿 1 份合金废料来换嘛，我也要给团子车补螺丝的~”")), 5.0f);
		return;
	}
	Inventory.DangoCount += 4;
	if (UMoonAudioSubsystem* Audio = GetWorld()->GetSubsystem<UMoonAudioSubsystem>()) Audio->PlayPickupChime();
	ShowNotice(FText::FromString(TEXT("铃瑚：“成交！拿好这 4 串刚出锅的特制桂花月见团子，趁热喂给你家小可爱吧！”")), 6.0f);
}

void AMoonTravelCharacter::ShopBuyAccessory(ERabbitAccessory Acc, int32 AlloyCost, int32 DriftCost)
{
	UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>();
	AMoonRabbitCompanion* Rabbit = Sub ? Sub->GetCompanion() : nullptr;
	if (!Rabbit) return;

	if (Rabbit->UnlockedAccessories.Contains(Acc))
	{
		Rabbit->EquipAccessory(Acc);
		ShowNotice(FText::FromString(FString::Printf(TEXT("已为小月兔换上【%s】！"), *MoonTravelText::GetAccessoryDisplayName(Acc).ToString())), 5.0f);
		return;
	}

	if (!Inventory.Spend(AlloyCost, 0, DriftCost))
	{
		ShowNotice(FText::FromString(FString::Printf(TEXT("清兰：“这件东方小发饰需要 合金x%d、幻想乡漂流物x%d 才能换哦~”"), AlloyCost, DriftCost)), 5.0f);
		return;
	}

	Rabbit->UnlockAccessory(Acc);
	Rabbit->EquipAccessory(Acc);
	if (UMoonAudioSubsystem* Audio = GetWorld()->GetSubsystem<UMoonAudioSubsystem>()) Audio->PlayBuildChord();
	const FString Name = MoonTravelText::GetAccessoryDisplayName(Acc).ToString();
	ShowNotice(FText::FromString(FString::Printf(TEXT("清兰：“哇，小妹妹戴上【%s】简直萌化了！”（已在小月兔头顶实装！）"), *Name)), 6.5f);
	if (Sub) Sub->SaveJourneyToDisk(this);
}

void AMoonTravelCharacter::ShopBuyRoverCharm(int32 CharmSlot)
{
	UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>();
	ALunarRover* Rover = Sub ? Sub->GetRover() : nullptr;
	if (!Rover) return;

	bool* TargetFlag = nullptr;
	const TCHAR* CharmName = TEXT("");
	if (CharmSlot == 0) { TargetFlag = &Rover->bHasTeruTeruCharm;  CharmName = TEXT("灵梦的红白晴天娃娃车顶挂件"); }
	else if (CharmSlot == 1) { TargetFlag = &Rover->bHasMiniBroomCharm; CharmName = TEXT("魔理沙的迷你扫帚车顶挂件"); }
	else { TargetFlag = &Rover->bHasWindChimeCharm; CharmName = TEXT("雾之湖蓝晶风铃挂件"); }

	if (*TargetFlag)
	{
		ShowNotice(FText::FromString(FString::Printf(TEXT("【%s】已经挂在月球车上迎风摇摆啦~"), CharmName)), 4.5f);
		return;
	}

	if (!Inventory.Spend(2, 0, 1))
	{
		ShowNotice(FText::FromString(TEXT("铃瑚：“这款幻想乡限量车内挂件需要 合金x2、幻想乡漂流物x1 哦~”")), 5.0f);
		return;
	}

	*TargetFlag = true;
	Rover->RefreshCharmsAndThermalVisual();
	if (UMoonAudioSubsystem* Audio = GetWorld()->GetSubsystem<UMoonAudioSubsystem>()) Audio->PlayBuildChord();
	ShowNotice(FText::FromString(FString::Printf(TEXT("已装上【%s】！你的月球车越来越有家的温度啦！"), CharmName)), 6.5f);
	if (Sub) Sub->SaveJourneyToDisk(this);
}

void AMoonTravelCharacter::ToggleAmbientCruiseMode()
{
	CloseMenuMode();
	bAmbientCruiseMode = !bAmbientCruiseMode;

	UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>();
	ALunarRover* Rover = Sub ? Sub->GetRover() : nullptr;

	if (bAmbientCruiseMode)
	{
		if (!bInRover && Rover)
		{
			ToggleEnterExitRover();
		}
		if (Rover)
		{
			Rover->SetDriveMode(EVehicleDriveMode::SlowFollow);
		}
		ShowNotice(FText::FromString(TEXT("进入【沉浸挂机巡航陪伴模式】— 放空听东方八音盒，随时按 [Z] 恢复完整界面")), 6.0f);
	}
	else
	{
		ShowNotice(FText::FromString(TEXT("已退出沉浸挂机模式，恢复完整 HUD。")), 3.5f);
	}
}

void AMoonTravelCharacter::ToggleAudioMute()
{
	if (UMoonAudioSubsystem* Audio = GetWorld()->GetSubsystem<UMoonAudioSubsystem>())
	{
		const bool bNowMuted = Audio->ToggleMute();
		ShowNotice(FText::FromString(bNowMuted ? TEXT("东方八音盒与音效已静音（再按 [M] 开启）") : TEXT("东方八音盒与治愈音效已开启 ♪")), 3.5f);
	}
}

void AMoonTravelCharacter::ManualSaveGame()
{
	if (UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>())
	{
		if (Sub->SaveJourneyToDisk(this))
		{
			if (UMoonAudioSubsystem* Audio = GetWorld()->GetSubsystem<UMoonAudioSubsystem>()) Audio->PlayPickupChime();
			ShowNotice(FText::FromString(TEXT("旅程已安全存档！小月兔的成长、全部路侧永久设施与情绪记忆均已记录。")), 5.5f);
		}
	}
}

void AMoonTravelCharacter::ManualLoadGame()
{
	if (UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>())
	{
		if (Sub->LoadJourneyFromDisk(this))
		{
			ShowNotice(FText::FromString(FString::Printf(TEXT("已读取本地存档！恢复至第 %d 圈。"), Sub->CurrentCycle)), 5.5f);
		}
		else
		{
			ShowNotice(FText::FromString(TEXT("还没有找到本地存档哦，先按 [F5] 保存一次吧~")), 4.5f);
		}
	}
}

void AMoonTravelCharacter::ShowNotice(const FText& Msg, float Duration)
{
	LatestNoticeText = Msg;
	NoticeTimer = Duration;
}
