// Copyright TouHou MoonTravel. All Rights Reserved.

#include "Player/MoonTravelCharacter.h"
#include "Systems/TerminatorSubsystem.h"
#include "Vehicle/LunarRover.h"
#include "Companion/MoonRabbitCompanion.h"
#include "World/MoonScrapPickup.h"
#include "World/RoadFacility.h"
#include "World/HomeDomeBase.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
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
	GetCharacterMovement()->GravityScale = 0.55f; // 月球轻盈低重力手感

	// 俯斜横版卷轴相机：始终以玩家为中心！
	// Yaw = -90° 朝向 -Y，使得屏幕右方 = +X（载具行驶方向），屏幕上方 = -Y，屏幕下方 = +Y
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 1550.0f;
	CameraBoom->SetRelativeRotation(FRotator(-58.0f, -90.0f, 0.0f));
	CameraBoom->bUsePawnControlRotation = false;
	CameraBoom->bInheritPitch = false;
	CameraBoom->bInheritYaw = false;
	CameraBoom->bInheritRoll = false;
	CameraBoom->bDoCollisionTest = false;
	CameraBoom->bEnableCameraLag = true;
	CameraBoom->CameraLagSpeed = 6.0f;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	// 宇航员占位白模
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereFinder(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MatFinder(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	SuitBodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SuitBodyMesh"));
	SuitBodyMesh->SetupAttachment(RootComponent);
	SuitBodyMesh->SetRelativeLocation(FVector(0.0f, 0.0f, -15.0f));
	SuitBodyMesh->SetRelativeScale3D(FVector(0.52f, 0.52f, 0.95f));
	SuitBodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (CylFinder.Succeeded()) SuitBodyMesh->SetStaticMesh(CylFinder.Object);
	if (MatFinder.Succeeded()) SuitBodyMesh->SetMaterial(0, MatFinder.Object);

	HelmetMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HelmetMesh"));
	HelmetMesh->SetupAttachment(RootComponent);
	HelmetMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 52.0f));
	HelmetMesh->SetRelativeScale3D(FVector(0.58f, 0.58f, 0.58f));
	HelmetMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (SphereFinder.Succeeded()) HelmetMesh->SetStaticMesh(SphereFinder.Object);
	if (MatFinder.Succeeded()) HelmetMesh->SetMaterial(0, MatFinder.Object);

	BackpackMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BackpackMesh"));
	BackpackMesh->SetupAttachment(RootComponent);
	BackpackMesh->SetRelativeLocation(FVector(-28.0f, 0.0f, 5.0f));
	BackpackMesh->SetRelativeScale3D(FVector(0.28f, 0.42f, 0.58f));
	BackpackMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (CubeFinder.Succeeded()) BackpackMesh->SetStaticMesh(CubeFinder.Object);
	if (MatFinder.Succeeded()) BackpackMesh->SetMaterial(0, MatFinder.Object);
}

void AMoonTravelCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (UMaterialInstanceDynamic* M1 = SuitBodyMesh->CreateAndSetMaterialInstanceDynamic(0))
	{
		M1->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.92f, 0.94f, 0.98f, 1.0f)); // 洁白宇航服
	}
	if (UMaterialInstanceDynamic* M2 = HelmetMesh->CreateAndSetMaterialInstanceDynamic(0))
	{
		M2->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.96f, 0.72f, 0.22f, 1.0f)); // 金色宇航面罩
	}
	if (UMaterialInstanceDynamic* M3 = BackpackMesh->CreateAndSetMaterialInstanceDynamic(0))
	{
		M3->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.28f, 0.78f, 0.42f, 1.0f)); // 对应概念图绿圈辨识色
	}

	ShowNotice(FText::FromString(TEXT("欢迎来到月球晨昏线！沿红线开着月球车出发，去静海旧港看看吧~")), 8.0f);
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

	// 上车时将角色附着在月球车位置并拉远视窗；下车时限制在上下白线范围内
	const float DesiredArm = bInRover ? 2100.0f : 1450.0f;
	CameraBoom->TargetArmLength = FMath::FInterpTo(CameraBoom->TargetArmLength, DesiredArm, DeltaTime, 4.0f);

	if (bInRover && Rover)
	{
		SetActorLocation(Rover->GetActorLocation() + FVector(0.0f, 0.0f, 120.0f));
	}
	else if (Sub)
	{
		// 概念图白线边界约束：玩家只能在地图范围 [-MapHalfWidthY, +MapHalfWidthY] 内探索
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

	UpdateThermalState(DeltaTime);
	UpdateContextPrompt();
}

void AMoonTravelCharacter::ApplyPlanarMoveInput(float RightX, float UpNegY)
{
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
		// 屏幕上方为 -Y，因此按 W (UpNegY > 0) 朝 -Y 移动
		AddMovementInput(FVector(0.0f, -1.0f, 0.0f), UpNegY);
	}
}

void AMoonTravelCharacter::UpdateThermalState(float DeltaTime)
{
	UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>();
	if (!Sub)
	{
		return;
	}

	if (bInRover)
	{
		bInThermalProtection = true;
		ThermalProtectionSource = TEXT("月球车温暖车厢");
		CurrentAmbientTempC = Sub->ComfortableTempC;
		SuitComfortPercent = FMath::Clamp(SuitComfortPercent + 24.0f * DeltaTime, 0.0f, 100.0f);
		return;
	}

	CurrentAmbientTempC = Sub->EvaluateTemperatureAtLocation(GetActorLocation(), bInThermalProtection, ThermalProtectionSource);

	if (bInThermalProtection || (CurrentAmbientTempC >= 0.0f && CurrentAmbientTempC <= 45.0f))
	{
		SuitComfortPercent = FMath::Clamp(SuitComfortPercent + 16.0f * DeltaTime, 0.0f, 100.0f);
	}
	else
	{
		// 处于极寒或灼热区，宇航服热舒适度缓慢下降
		const float Severity = (CurrentAmbientTempC < 0.0f)
			? FMath::Clamp(-CurrentAmbientTempC / 120.0f, 0.25f, 1.8f)
			: FMath::Clamp((CurrentAmbientTempC - 45.0f) / 75.0f, 0.25f, 1.8f);
		SuitComfortPercent = FMath::Clamp(SuitComfortPercent - 6.5f * Severity * DeltaTime, 0.0f, 100.0f);

		// 治愈向兜底机制：舒适度归零不会死亡，而是触发月球车安全索温柔拉回车厢取暖！
		if (SuitComfortPercent <= 0.1f)
		{
			if (ALunarRover* Rover = Sub->GetRover())
			{
				SuitComfortPercent = 65.0f;
				bInRover = true;
				Rover->bPlayerInside = true;
				GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				SetActorHiddenInGame(true);
				ShowNotice(FText::FromString(TEXT("月面温差太大啦！月球车自动牵引索把你温柔地拉回车厢取暖了~")), 6.5f);
				if (AMoonRabbitCompanion* Rabbit = Sub->GetCompanion())
				{
					if (Rabbit->GrowthStage != ERabbitGrowthStage::NotFound)
					{
						Rabbit->SayBubble(FText::FromString(TEXT("吓我一跳！快喝口热茶暖暖手，下次先在路边立座暖阳恒温灯塔再往远处走嘛！")), 7.5f);
					}
				}
			}
		}
	}
}

void AMoonTravelCharacter::UpdateContextPrompt()
{
	ContextInteractPrompt = FText::GetEmpty();

	UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>();
	if (!Sub)
	{
		return;
	}

	if (bInRover)
	{
		ContextInteractPrompt = FText::FromString(TEXT("[E] 下车拾荒   |   [A/D] 手动驾驶   |   [Q] 切换自动巡航   |   [R] 换东方磁带"));
		return;
	}

	const FVector MyLoc = GetActorLocation();

	// 1. 检测路边待收养的小月兔
	if (AMoonRabbitCompanion* Rabbit = Sub->GetCompanion())
	{
		if (Rabbit->GrowthStage == ERabbitGrowthStage::NotFound && FVector::Dist2D(MyLoc, Rabbit->GetActorLocation()) <= 280.0f)
		{
			ContextInteractPrompt = FText::FromString(TEXT("[E] 轻轻抱起发抖的小月兔，带她上车回家"));
			return;
		}
	}

	// 2. 检测附近垃圾/漂流物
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

	// 3. 检测附近路侧永久设施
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

	// 4. 检测月球车上车距离
	if (ALunarRover* Rover = Sub->GetRover())
	{
		if (FVector::Dist2D(MyLoc, Rover->GetActorLocation()) <= 380.0f)
		{
			ContextInteractPrompt = FText::FromString(TEXT("[E] 回到温暖的月球车内"));
			return;
		}
	}

	// 5. 检测家园穹顶升级提示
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
	if (bInRover)
	{
		ToggleEnterExitRover();
		return;
	}

	UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>();
	if (!Sub)
	{
		return;
	}

	const FVector MyLoc = GetActorLocation();

	// 1. 优先收养路边的小月兔
	if (AMoonRabbitCompanion* Rabbit = Sub->GetCompanion())
	{
		if (Rabbit->GrowthStage == ERabbitGrowthStage::NotFound && FVector::Dist2D(MyLoc, Rabbit->GetActorLocation()) <= 280.0f)
		{
			Rabbit->AdoptRabbit();
			ShowNotice(FText::FromString(TEXT("你在月面废墟里捡到了一只小月兔！她现在住进了你的月球车。")), 7.0f);
			return;
		}
	}

	// 2. 拾取最近的废品/月都遗物/幻想乡漂流物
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
		ShowNotice(FText::FromString(FString::Printf(TEXT("拾取了【%s】x%d！"), *NearestScrap->ItemName.ToString(), NearestScrap->Quantity)), 4.5f);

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

	// 3. 与附近的永久设施交互
	for (const TWeakObjectPtr<ARoadFacility>& WeakFac : Sub->GetFacilities())
	{
		if (ARoadFacility* Fac = WeakFac.Get())
		{
			if (FVector::Dist2D(MyLoc, Fac->GetActorLocation()) <= 280.0f)
			{
				const FText Msg = Fac->InteractWithFacility(this);
				if (!Msg.IsEmpty())
				{
					ShowNotice(Msg, 6.0f);
				}
				return;
			}
		}
	}

	// 4. 靠近月球车则上车
	if (ALunarRover* Rover = Sub->GetRover())
	{
		if (FVector::Dist2D(MyLoc, Rover->GetActorLocation()) <= 380.0f)
		{
			ToggleEnterExitRover();
			return;
		}
	}
}

void AMoonTravelCharacter::ToggleEnterExitRover()
{
	UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>();
	ALunarRover* Rover = Sub ? Sub->GetRover() : nullptr;
	if (!Rover)
	{
		return;
	}

	if (!bInRover)
	{
		bInRover = true;
		Rover->bPlayerInside = true;
		GetCharacterMovement()->StopMovementImmediately();
		GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		SetActorHiddenInGame(true);
		SetActorLocation(Rover->GetActorLocation() + FVector(0.0f, 0.0f, 120.0f));
		ShowNotice(FText::FromString(TEXT("已进入月球车！按 [Q] 开启巡航或 [A/D] 手动驾驶。")), 4.0f);
	}
	else
	{
		bInRover = false;
		Rover->bPlayerInside = false;
		Rover->ManualThrottleInput = 0.0f;
		SetActorLocation(Rover->GetExitLocation());
		SetActorHiddenInGame(false);
		GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		ShowNotice(FText::FromString(TEXT("已下车！在晨昏线附近拾荒，或按 [F] 建造永久路侧设施。")), 4.0f);
	}
}

void AMoonTravelCharacter::CycleSelectedFacility()
{
	const uint8 NextIdx = (static_cast<uint8>(SelectedFacilityType) + 1) % 8;
	SelectedFacilityType = static_cast<EFacilityType>(NextIdx);
	const FFacilityRecipe R = MoonTravelText::GetFacilityRecipe(SelectedFacilityType);
	ShowNotice(FText::FromString(FString::Printf(TEXT("切换建造蓝图：%s（合金x%d 遗物x%d 漂流物x%d）"),
		*R.DisplayName.ToString(), R.AlloyCost, R.RelicCost, R.DriftCost)), 4.0f);
}

void AMoonTravelCharacter::BuildSelectedFacility()
{
	if (bInRover)
	{
		ShowNotice(FText::FromString(TEXT("请先按 [E] 下车，再在公路上下两侧建造永久设施哦！")), 4.0f);
		return;
	}

	UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>();
	if (!Sub)
	{
		return;
	}

	// 避开红线主干道正中央（给月球车留出通道）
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

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (ARoadFacility* NewFacility = GetWorld()->SpawnActor<ARoadFacility>(ARoadFacility::StaticClass(), BuildLoc, FRotator::ZeroRotator, Params))
	{
		NewFacility->InitializeFacility(SelectedFacilityType, Sub->CurrentCycle);
		ShowNotice(FText::FromString(FString::Printf(TEXT("成功在路侧建成永久设施【%s】！以后每一圈路过它都会在这里守候！"),
			*Recipe.DisplayName.ToString())), 6.0f);

		if (AMoonRabbitCompanion* Rabbit = Sub->GetCompanion())
		{
			Rabbit->NotifyCoopAction(FString::Printf(TEXT("建造%s"), *Recipe.DisplayName.ToString()));
		}
	}
}

void AMoonTravelCharacter::TakePolaroidPhoto(bool bFromStand)
{
	UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>();
	if (!Sub)
	{
		return;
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
	ShowNotice(FText::FromString(FString::Printf(TEXT("拍立得洗好啦（累计 %d 张）！背面写着：%s"),
		PolaroidAlbum.Num(), *Record.RabbitHandwrittenNote.ToString())), 6.5f);
}

void AMoonTravelCharacter::TryUpgradeHomeBase()
{
	UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>();
	AHomeDomeBase* Dome = Sub ? Sub->GetHomeDome() : nullptr;
	if (!Dome)
	{
		return;
	}

	const float DistHome = FVector::Dist2D(GetActorLocation(), Dome->GetActorLocation());
	if (DistHome > Dome->GetSafeRadius() + 300.0f)
	{
		ShowNotice(FText::FromString(TEXT("需要回到起点/终点的【家园恒温穹顶】附近才能建设家园哦！")), 4.5f);
		return;
	}

	const FText Result = Dome->TryUpgradeHome(this);
	if (!Result.IsEmpty())
	{
		ShowNotice(Result, 6.5f);
	}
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
	if (!Rabbit)
	{
		return;
	}

	if (bFeedDango)
	{
		if (Inventory.DangoCount <= 0)
		{
			ShowNotice(FText::FromString(TEXT("月见团子吃光啦！去路边建造【无人团子交换箱】或绕一圈去铃瑚的摊位补货吧~")), 5.0f);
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

void AMoonTravelCharacter::ShowNotice(const FText& Msg, float Duration)
{
	LatestNoticeText = Msg;
	NoticeTimer = Duration;
}
