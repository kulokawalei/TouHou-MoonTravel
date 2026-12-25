// Copyright TouHou MoonTravel. All Rights Reserved.

#include "Player/MoonTravelCharacter.h"
#include "Core/MoonPixelArtSubsystem.h"
#include "ProceduralMeshComponent.h"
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

	// 2D 纸片立牌不随 3D 方向乱转，始终正面面向镜头，左右移动时做 2D 经典左右翻面！
	GetCharacterMovement()->bOrientRotationToMovement = false;
	GetCharacterMovement()->MaxWalkSpeed = 520.0f;
	GetCharacterMovement()->GravityScale = 0.55f;

	// 方案 A 黄金镜头语言：正交 48° 俯斜镜头（拾荒 52° ↔ 上车巡航 44° ↔ 露营/沉浸 38° 动态呼吸过渡）
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 2600.0f;
	CameraBoom->SetRelativeRotation(FRotator(-52.0f, -90.0f, 0.0f));
	CameraBoom->bUsePawnControlRotation = false;
	CameraBoom->bInheritPitch = false;
	CameraBoom->bInheritYaw = false;
	CameraBoom->bInheritRoll = false;
	CameraBoom->bDoCollisionTest = false;
	CameraBoom->bEnableCameraLag = true;
	CameraBoom->CameraLagSpeed = 6.5f;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;
	FollowCamera->ProjectionMode = ECameraProjectionMode::Orthographic;
	FollowCamera->bAutoCalculateOrthoPlanes = false;
	FollowCamera->OrthoWidth = 2750.0f;
	FollowCamera->OrthoNearClipPlane = 10.0f;
	FollowCamera->OrthoFarClipPlane = 14000.0f;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MatFinder(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	// 2D 接地阴影圆片（让纸片立牌稳稳“踩”在月面上不漂浮）
	GroundShadowMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GroundShadowMesh"));
	GroundShadowMesh->SetupAttachment(RootComponent);
	GroundShadowMesh->SetRelativeLocation(FVector(0.0f, 0.0f, -84.0f));
	GroundShadowMesh->SetRelativeScale3D(FVector(0.88f, 0.58f, 0.02f));
	GroundShadowMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GroundShadowMesh->SetCastShadow(false);
	if (CylFinder.Succeeded()) GroundShadowMesh->SetStaticMesh(CylFinder.Object);
	if (MatFinder.Succeeded()) GroundShadowMesh->SetMaterial(0, MatFinder.Object);

	// 2D 纸片立牌视觉根节点
	PaperVisualRoot = CreateDefaultSubobject<USceneComponent>(TEXT("PaperVisualRoot"));
	PaperVisualRoot->SetupAttachment(RootComponent);
	PaperVisualRoot->SetRelativeLocation(FVector(0.0f, 0.0f, -84.0f));

	// 竖立的亮绿宇航服纸片身体
	SuitBodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SuitBodyMesh"));
	SuitBodyMesh->SetupAttachment(PaperVisualRoot);
	SuitBodyMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 52.0f));
	SuitBodyMesh->SetRelativeScale3D(FVector(0.68f, 0.08f, 0.96f));
	SuitBodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SuitBodyMesh->SetCastShadow(false);
	if (CubeFinder.Succeeded()) SuitBodyMesh->SetStaticMesh(CubeFinder.Object);
	if (MatFinder.Succeeded()) SuitBodyMesh->SetMaterial(0, MatFinder.Object);

	// 顶部大金色宇航头盔面罩
	HelmetMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HelmetMesh"));
	HelmetMesh->SetupAttachment(PaperVisualRoot);
	HelmetMesh->SetRelativeLocation(FVector(6.0f, 4.0f, 122.0f));
	HelmetMesh->SetRelativeScale3D(FVector(0.72f, 0.08f, 0.68f));
	HelmetMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	HelmetMesh->SetCastShadow(false);
	if (CubeFinder.Succeeded()) HelmetMesh->SetStaticMesh(CubeFinder.Object);
	if (MatFinder.Succeeded()) HelmetMesh->SetMaterial(0, MatFinder.Object);

	// 侧面白色氧气背包
	BackpackMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BackpackMesh"));
	BackpackMesh->SetupAttachment(PaperVisualRoot);
	BackpackMesh->SetRelativeLocation(FVector(-38.0f, -4.0f, 64.0f));
	BackpackMesh->SetRelativeScale3D(FVector(0.28f, 0.08f, 0.66f));
	BackpackMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BackpackMesh->SetCastShadow(false);
	if (CubeFinder.Succeeded()) BackpackMesh->SetStaticMesh(CubeFinder.Object);
	if (MatFinder.Succeeded()) BackpackMesh->SetMaterial(0, MatFinder.Object);
}

void AMoonTravelCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (auto* M0 = GroundShadowMesh->CreateAndSetMaterialInstanceDynamic(0)) M0->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.04f, 0.05f, 0.08f, 1.0f));
	if (auto* M1 = SuitBodyMesh->CreateAndSetMaterialInstanceDynamic(0))     M1->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.30f, 0.88f, 0.44f, 1.0f));
	if (auto* M2 = HelmetMesh->CreateAndSetMaterialInstanceDynamic(0))       M2->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.98f, 0.80f, 0.28f, 1.0f));
	if (auto* M3 = BackpackMesh->CreateAndSetMaterialInstanceDynamic(0))     M3->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.94f, 0.96f, 0.99f, 1.0f));

	// 接入统一像素风宇航员精灵（自动保留脚步跳跃与 2D 左右翻面！）
	if (UMoonPixelArtSubsystem* PixelSub = GetWorld()->GetSubsystem<UMoonPixelArtSubsystem>())
	{
		PlayerPixelSprite = PixelSub->CreatePixelSpriteQuad(
			this, PaperVisualRoot, TEXT("PlayerPixelSprite"),
			TEXT("player_astronaut.png"), 0.0f, 188.0f, true, false, FVector(0.0f, 6.0f, 10.0f));
		if (PlayerPixelSprite)
		{
			SuitBodyMesh->SetVisibility(false);
			HelmetMesh->SetVisibility(false);
			BackpackMesh->SetVisibility(false);
		}
	}

	ShowNotice(FText::FromString(TEXT("像素风月面晨昏线：每圈 = 12 分钟月球日！宜居带宽 72m 可从容拾荒，车初始无温度带，按 [Q] 慢速伴行同速追光~")), 9.5f);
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

	// 方案 A 导演级动态呼吸镜头：
	// - 开始标题场景：-40° 温柔构图展现家园穹顶与蓝地球
	// - 拾荒探索：-52° 清晰俯斜，看清上下白线与废墟
	// - 上车巡航：-44° 公路电影构图，车体与小月兔车窗侧影极佳
	// - 露营/沉浸陪伴：-38° 温柔低平视角，拉近陪伴感与蓝地球天幕
	// 巨型双层履带陆行舰视野适配：上车切双层剖面时，优雅容纳整艘 14.5m 长、8.6m 高的方舟（含高耸天线与太阳能板）！
	const bool bTitleView = (CurrentMenuMode == EMoonMenuMode::TitleScreen);
	const bool bIntimateMood = bTitleView || bAmbientCruiseMode || (CurrentMenuMode == EMoonMenuMode::CampTreehole) || (ActiveCampTent != nullptr);
	const float DesiredPitch = bIntimateMood ? -38.0f : (bInRover ? -40.0f : -50.0f);
	const float DesiredOrthoWidth = bTitleView ? 3750.0f : (bAmbientCruiseMode ? 4200.0f : (CurrentMenuMode == EMoonMenuMode::CampTreehole ? 2350.0f : (bInRover ? 3950.0f : 3150.0f)));

	FRotator CurBoomRot = CameraBoom->GetRelativeRotation();
	CurBoomRot.Pitch = FMath::FInterpTo(CurBoomRot.Pitch, DesiredPitch, DeltaTime, 3.2f);
	CurBoomRot.Yaw = -90.0f;
	CurBoomRot.Roll = 0.0f;
	CameraBoom->SetRelativeRotation(CurBoomRot);
	FollowCamera->OrthoWidth = FMath::FInterpTo(FollowCamera->OrthoWidth, DesiredOrthoWidth, DeltaTime, 3.6f);

	// 2D 纸片走路轻快蹦跳 + 左右丝滑翻面动画
	if (!bInRover)
	{
		const float MoveSpeed2D = GetVelocity().Size2D();
		if (MoveSpeed2D > 20.0f) WalkBobTime += DeltaTime * 11.0f;
		else WalkBobTime = 0.0f;

		const float HopZ = FMath::Abs(FMath::Sin(WalkBobTime)) * 12.0f;
		PaperVisualRoot->SetRelativeLocation(FVector(0.0f, 0.0f, -84.0f + HopZ));
		const FVector CurScale = PaperVisualRoot->GetRelativeScale3D();
		const float SmoothFlipX = FMath::FInterpTo(CurScale.X, FacingSignX, DeltaTime, 18.0f);
		PaperVisualRoot->SetRelativeScale3D(FVector(FMath::IsNearlyZero(SmoothFlipX, 0.05f) ? FacingSignX * 0.05f : SmoothFlipX, 1.0f, 1.0f));
	}

	if (bInRover && Rover)
	{
		// 上车后相机锚定在像素陆行舰中心略靠上位置，完整展示 1F/2F 双层剖面与顶部太阳能板、天线阵列！
		SetActorLocation(Rover->GetActorLocation() + FVector(30.0f, 0.0f, 410.0f));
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
		FacingSignX = (RightX > 0.0f) ? 1.0f : -1.0f;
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

	// 5. 陆行舰登车检测（靠近人员梯或舰体周边均可按 [E] 登舰）
	if (ALunarRover* Rover = Sub->GetRover())
	{
		if (FVector::Dist2D(MyLoc, Rover->GetLadderWorldLocation()) <= 420.0f || FVector::Dist2D(MyLoc, Rover->GetActorLocation()) <= 680.0f)
		{
			ContextInteractPrompt = FText::FromString(TEXT("[E] 顺着人员梯登上双层月面陆行舰"));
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

	// 5. 靠近陆行舰人员梯或舰体周边则登舰
	if (ALunarRover* Rover = Sub->GetRover())
	{
		if (FVector::Dist2D(MyLoc, Rover->GetLadderWorldLocation()) <= 420.0f || FVector::Dist2D(MyLoc, Rover->GetActorLocation()) <= 680.0f)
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
		// 若已捡到小月兔且跑完一圈回到家，在准备再次上车出门时先弹出【留家 vs 随行】抉择面板！
		if (Sub->bPendingDepartureChoice && Sub->IsLocationAtHome(GetActorLocation()))
		{
			if (AMoonRabbitCompanion* Rabbit = Sub->GetCompanion())
			{
				if (Rabbit->GrowthStage != ERabbitGrowthStage::NotFound)
				{
					OpenMenuMode(EMoonMenuMode::DepartureChoice);
					return;
				}
			}
		}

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
		ShowNotice(FText::FromString(TEXT("已进入月球车！[Q] 切 4 档速度/油耗（无燃料时按 [X] 可跳过慢速跑圈） / [C] 车厢互动。")), 5.5f);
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

void AMoonTravelCharacter::StartNewGameFromTitle()
{
	if (UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>())
	{
		Sub->StartFreshNewGame(this);
	}
}

void AMoonTravelCharacter::ContinueGameFromTitle()
{
	if (UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>())
	{
		if (Sub->LoadJourneyFromDisk(this))
		{
			CloseMenuMode();
			ShowNotice(FText::FromString(FString::Printf(TEXT("欢迎回来！已读取月球第 %d 日存档~"), Sub->CurrentCycle)), 6.5f);
		}
		else
		{
			ShowNotice(FText::FromString(TEXT("暂无本地存档，请点击【新游戏】开启第一趟环月之旅！")), 4.5f);
		}
	}
}

void AMoonTravelCharacter::ChooseRabbitOuting(bool bStayAtHome)
{
	UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>();
	if (!Sub) return;

	Sub->bPendingDepartureChoice = false;
	if (AMoonRabbitCompanion* Rabbit = Sub->GetCompanion())
	{
		const FText Reply = Rabbit->SetStayingAtHome(bStayAtHome);
		ShowNotice(Reply, 7.5f);
	}

	CloseMenuMode();

	// 选好启程安排后，顺手帮玩家坐进月球车准备出发！
	if (!bInRover)
	{
		ToggleEnterExitRover();
	}
	Sub->SaveJourneyToDisk(this);
}

void AMoonTravelCharacter::OpenDepartureChoiceAtHome()
{
	UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>();
	if (!Sub) return;

	if (!Sub->IsLocationAtHome(GetActorLocation()))
	{
		ShowNotice(FText::FromString(TEXT("只有在【家园穹顶】附近时，才能安排小月兔留在家还是跟着出去哦~")), 4.5f);
		return;
	}
	if (!Sub->GetCompanion() || Sub->GetCompanion()->GrowthStage == ERabbitGrowthStage::NotFound)
	{
		ShowNotice(FText::FromString(TEXT("还没在静海旧港捡到小月兔哦，先开车向右探索迎接她吧！")), 4.5f);
		return;
	}
	OpenMenuMode(EMoonMenuMode::DepartureChoice);
}

void AMoonTravelCharacter::SkipSlowLoopTime()
{
	if (CurrentMenuMode == EMoonMenuMode::TitleScreen) return;

	UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>();
	ALunarRover* Rover = Sub ? Sub->GetRover() : nullptr;
	if (!Sub || !Rover) return;

	if (Sub->IsLocationAtHome(Rover->GetActorLocation()) && Rover->GetActorLocation().X < 1800.0f)
	{
		ShowNotice(FText::FromString(TEXT("车子现在就在家园门口呢，先启程出发再探索吧~")), 4.0f);
		return;
	}

	CloseMenuMode();
	const FText Summary = Sub->SkipRemainingLoopAtTerminatorSpeed(this);
	if (!Summary.IsEmpty())
	{
		ShowNotice(Summary, 9.5f);
	}
}

void AMoonTravelCharacter::RefuelFromAlloy()
{
	UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>();
	ALunarRover* Rover = Sub ? Sub->GetRover() : nullptr;
	if (!Rover) return;

	if (Rover->FuelPercent >= 99.5f)
	{
		ShowNotice(FText::FromString(TEXT("油箱已经是满的啦！")), 3.5f);
		return;
	}
	if (!Inventory.Spend(1, 0, 0))
	{
		ShowNotice(FText::FromString(TEXT("合金废料不足！至少需要 1 份合金才能应急提炼燃料。")), 4.5f);
		return;
	}

	Rover->Refuel(30.0f);
	if (UMoonAudioSubsystem* Audio = GetWorld()->GetSubsystem<UMoonAudioSubsystem>()) Audio->PlayPickupChime();
	ShowNotice(FText::FromString(FString::Printf(TEXT("用 1 份合金提炼了应急燃料！当前燃料：%.0f%%"), Rover->FuelPercent)), 4.5f);
}

void AMoonTravelCharacter::CraftAndAttachTrailer(int32 TrailerIndex)
{
	UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>();
	ALunarRover* Rover = Sub ? Sub->GetRover() : nullptr;
	if (!Rover) return;

	if (TrailerIndex == 1)
	{
		if (Rover->bHasLivingTrailer)
		{
			ShowNotice(FText::FromString(TEXT("2F 中段【女儿樱粉成长卧室 & 照片墙】已经装修好啦！")), 4.0f);
			return;
		}
		if (!Inventory.Spend(4, 1, 1))
		{
			ShowNotice(FText::FromString(TEXT("物资不足！装修 2F【女儿樱粉卧室 & 照片墙】需要 合金x4、月都遗物x1、幻想乡漂流物x1（或家园升 Lv.2 免费解锁）！")), 5.5f);
			return;
		}
		Rover->UnlockLivingTrailer();
		if (UMoonAudioSubsystem* Audio = GetWorld()->GetSubsystem<UMoonAudioSubsystem>()) Audio->PlayBuildChord();
		ShowNotice(FText::FromString(TEXT("装修完工！2F 中段点亮了【女儿樱粉卧室 & 照片墙】，随行油耗倍率温柔降至 ×1.25！")), 8.0f);
		if (AMoonRabbitCompanion* Rabbit = Sub->GetCompanion())
		{
			if (Rabbit->GrowthStage != ERabbitGrowthStage::NotFound)
			{
				Rabbit->AffectionPoints += 18;
				Rabbit->SayBubble(FText::FromString(TEXT("哇！二楼中间两扇窗里真的多了一张软绵绵的粉色小床和照片墙！我马上爬楼梯上去看看~")), 8.0f);
			}
		}
		Sub->SaveJourneyToDisk(this);
	}
	else if (TrailerIndex == 2)
	{
		if (Rover->bHasGreenhouseTrailer)
		{
			ShowNotice(FText::FromString(TEXT("2F 后段【车载月见草温室、波动电台 & 扩容燃料舱】已经装好啦！")), 4.0f);
			return;
		}
		if (!Inventory.Spend(5, 2, 1))
		{
			ShowNotice(FText::FromString(TEXT("物资不足！建造 2F【车载月见草温室与扩容燃料舱】需要 合金x5、月都遗物x2、幻想乡漂流物x1（或家园升 Lv.3 免费解锁）！")), 5.5f);
			return;
		}
		Rover->UnlockGreenhouseTrailer();
		if (UMoonAudioSubsystem* Audio = GetWorld()->GetSubsystem<UMoonAudioSubsystem>()) Audio->PlayBuildChord();
		ShowNotice(FText::FromString(TEXT("改装完工！2F 后段亮起了发光月见草花盆与波动电台，燃料上限扩充至 160%，每圈自动产月见草与团子！")), 8.0f);
		Sub->SaveJourneyToDisk(this);
	}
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
			Rover->SetDriveMode(EVehicleDriveMode::SyncTerminator);
		}
		ShowNotice(FText::FromString(TEXT("进入【沉浸挂机巡航陪伴模式】— 0 油耗随晨昏线同步慢行，按 [Z] 恢复完整界面")), 6.0f);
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
