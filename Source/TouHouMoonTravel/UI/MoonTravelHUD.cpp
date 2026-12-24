// Copyright TouHou MoonTravel. All Rights Reserved.

#include "UI/MoonTravelHUD.h"
#include "Systems/TerminatorSubsystem.h"
#include "Vehicle/LunarRover.h"
#include "Companion/MoonRabbitCompanion.h"
#include "Player/MoonTravelCharacter.h"
#include "World/HomeDomeBase.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerController.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SConstraintCanvas.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Notifications/SProgressBar.h"
#include "Widgets/SBoxPanel.h"
#include "Styling/CoreStyle.h"
#include "Brushes/SlateColorBrush.h"

/**
 * 纯 C++ Slate 情感陪伴 UI 覆盖层（零资产依赖、完美渲染中文 CJK）
 */
class SMoonTravelOverlay : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SMoonTravelOverlay) {}
		SLATE_ARGUMENT(TWeakObjectPtr<APlayerController>, OwnerPC)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs)
	{
		OwnerPC = InArgs._OwnerPC;

		PanelBrush = MakeShared<FSlateColorBrush>(FLinearColor(0.05f, 0.07f, 0.13f, 0.80f));
		WarmBubbleBrush = MakeShared<FSlateColorBrush>(FLinearColor(0.18f, 0.12f, 0.24f, 0.90f));
		RadioBrush = MakeShared<FSlateColorBrush>(FLinearColor(0.10f, 0.18f, 0.28f, 0.90f));
		ArrowBrush = MakeShared<FSlateColorBrush>(FLinearColor(0.12f, 0.42f, 0.68f, 0.92f));
		PromptBrush = MakeShared<FSlateColorBrush>(FLinearColor(0.08f, 0.10f, 0.16f, 0.88f));

		const FSlateFontInfo TitleFont = FCoreStyle::GetDefaultFontStyle("Bold", 15);
		const FSlateFontInfo BodyFont = FCoreStyle::GetDefaultFontStyle("Regular", 12);
		const FSlateFontInfo SmallFont = FCoreStyle::GetDefaultFontStyle("Regular", 11);
		const FSlateFontInfo ArrowFont = FCoreStyle::GetDefaultFontStyle("Bold", 14);

		ChildSlot
		[
			SNew(SOverlay)

			// 1. 顶部居中：环月晨昏线进度条 + 路段信息 + 东方跨星球电波弹窗
			+ SOverlay::Slot()
			.HAlign(HAlign_Center)
			.VAlign(VAlign_Top)
			.Padding(FMargin(0.0f, 14.0f, 0.0f, 0.0f))
			[
				SNew(SVerticalBox)

				+ SVerticalBox::Slot()
				.AutoHeight()
				[
					SNew(SBorder)
					.BorderImage(PanelBrush.Get())
					.Padding(FMargin(18.0f, 10.0f))
					[
						SNew(SBox)
						.WidthOverride(540.0f)
						[
							SNew(SVerticalBox)
							+ SVerticalBox::Slot()
							.AutoHeight()
							[
								SAssignNew(TopLoopText, STextBlock)
								.Font(TitleFont)
								.ColorAndOpacity(FLinearColor(1.0f, 0.90f, 0.66f))
								.Justification(ETextJustify::Center)
							]
							+ SVerticalBox::Slot()
							.AutoHeight()
							.Padding(FMargin(0.0f, 6.0f, 0.0f, 0.0f))
							[
								SNew(SBox)
								.HeightOverride(10.0f)
								[
									SAssignNew(LoopProgressBar, SProgressBar)
									.Percent(0.0f)
									.FillColorAndOpacity(FLinearColor(0.98f, 0.72f, 0.30f))
								]
							]
						]
					]
				]

				// 东方跨星球电波（铃仙 / 铃瑚清兰 / 秘封俱乐部）
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(FMargin(0.0f, 8.0f, 0.0f, 0.0f))
				[
					SAssignNew(RadioBannerBox, SBorder)
					.BorderImage(RadioBrush.Get())
					.Padding(FMargin(16.0f, 8.0f))
					.Visibility(EVisibility::Collapsed)
					[
						SNew(SBox)
						.WidthOverride(560.0f)
						[
							SNew(SVerticalBox)
							+ SVerticalBox::Slot().AutoHeight()
							[
								SAssignNew(RadioSenderText, STextBlock)
								.Font(TitleFont)
								.ColorAndOpacity(FLinearColor(0.62f, 0.88f, 1.0f))
							]
							+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 3.0f, 0.0f, 0.0f))
							[
								SAssignNew(RadioBodyText, STextBlock)
								.Font(BodyFont)
								.AutoWrapText(true)
								.ColorAndOpacity(FLinearColor::White)
							]
						]
					]
				]
			]

			// 2. 左上角：晨昏线温度仪表 + 月球车状态（档位 / 电量 / 东方改编磁带）
			+ SOverlay::Slot()
			.HAlign(HAlign_Left)
			.VAlign(VAlign_Top)
			.Padding(FMargin(18.0f, 18.0f, 0.0f, 0.0f))
			[
				SNew(SBorder)
				.BorderImage(PanelBrush.Get())
				.Padding(FMargin(14.0f, 12.0f))
				[
					SNew(SBox)
					.WidthOverride(330.0f)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()
						[
							SAssignNew(TempHeaderText, STextBlock)
							.Font(TitleFont)
							.ColorAndOpacity(FLinearColor(0.95f, 0.95f, 1.0f))
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 4.0f))
						[
							SNew(SBox).HeightOverride(8.0f)
							[
								SAssignNew(SuitComfortBar, SProgressBar)
								.Percent(1.0f)
								.FillColorAndOpacity(FLinearColor(0.35f, 0.90f, 0.58f))
							]
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 6.0f, 0.0f, 0.0f))
						[
							SAssignNew(RoverInfoText, STextBlock)
							.Font(BodyFont)
							.AutoWrapText(true)
							.ColorAndOpacity(FLinearColor(0.84f, 0.90f, 0.98f))
						]
					]
				]
			]

			// 3. 右上角：小月兔女儿成长与情感陪伴卡片
			+ SOverlay::Slot()
			.HAlign(HAlign_Right)
			.VAlign(VAlign_Top)
			.Padding(FMargin(0.0f, 18.0f, 18.0f, 0.0f))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SBorder)
					.BorderImage(PanelBrush.Get())
					.Padding(FMargin(14.0f, 12.0f))
					[
						SNew(SBox)
						.WidthOverride(340.0f)
						[
							SNew(SVerticalBox)
							+ SVerticalBox::Slot().AutoHeight()
							[
								SAssignNew(RabbitHeaderText, STextBlock)
								.Font(TitleFont)
								.ColorAndOpacity(FLinearColor(1.0f, 0.80f, 0.90f))
							]
							+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 5.0f, 0.0f, 0.0f))
							[
								SAssignNew(RabbitStatsText, STextBlock)
								.Font(BodyFont)
								.AutoWrapText(true)
								.ColorAndOpacity(FLinearColor(0.94f, 0.90f, 0.96f))
							]
						]
					]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 8.0f, 0.0f, 0.0f))
				[
					SAssignNew(RabbitBubbleBorder, SBorder)
					.BorderImage(WarmBubbleBrush.Get())
					.Padding(FMargin(14.0f, 10.0f))
					.Visibility(EVisibility::Collapsed)
					[
						SNew(SBox)
						.WidthOverride(340.0f)
						[
							SAssignNew(RabbitBubbleText, STextBlock)
							.Font(BodyFont)
							.AutoWrapText(true)
							.ColorAndOpacity(FLinearColor(1.0f, 0.95f, 0.88f))
						]
					]
				]
			]

			// 4. 左下角：拾荒背包 & 路侧永久设施蓝图选择
			+ SOverlay::Slot()
			.HAlign(HAlign_Left)
			.VAlign(VAlign_Bottom)
			.Padding(FMargin(18.0f, 0.0f, 0.0f, 18.0f))
			[
				SNew(SBorder)
				.BorderImage(PanelBrush.Get())
				.Padding(FMargin(14.0f, 12.0f))
				[
					SNew(SBox)
					.WidthOverride(360.0f)
					[
						SAssignNew(InventoryAndBuildText, STextBlock)
						.Font(BodyFont)
						.AutoWrapText(true)
						.ColorAndOpacity(FLinearColor(0.92f, 0.95f, 1.0f))
					]
				]
			]

			// 5. 底部居中：系统事件提示 + 上下文交互高亮提示 + 键位速查
			+ SOverlay::Slot()
			.HAlign(HAlign_Center)
			.VAlign(VAlign_Bottom)
			.Padding(FMargin(0.0f, 0.0f, 0.0f, 18.0f))
			[
				SNew(SVerticalBox)

				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(FMargin(0.0f, 0.0f, 0.0f, 6.0f))
				[
					SAssignNew(NoticeBorder, SBorder)
					.BorderImage(WarmBubbleBrush.Get())
					.Padding(FMargin(14.0f, 6.0f))
					.Visibility(EVisibility::Collapsed)
					[
						SAssignNew(NoticeText, STextBlock)
						.Font(BodyFont)
						.ColorAndOpacity(FLinearColor(1.0f, 0.94f, 0.72f))
					]
				]

				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(FMargin(0.0f, 0.0f, 0.0f, 6.0f))
				[
					SAssignNew(ContextPromptBorder, SBorder)
					.BorderImage(PromptBrush.Get())
					.Padding(FMargin(18.0f, 8.0f))
					.Visibility(EVisibility::Collapsed)
					[
						SAssignNew(ContextPromptText, STextBlock)
						.Font(TitleFont)
						.ColorAndOpacity(FLinearColor(0.66f, 0.98f, 0.72f))
					]
				]

				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
				[
					SNew(SBorder)
					.BorderImage(PanelBrush.Get())
					.Padding(FMargin(14.0f, 6.0f))
					[
						SNew(STextBlock)
						.Font(SmallFont)
						.ColorAndOpacity(FLinearColor(0.75f, 0.80f, 0.88f))
						.Text(FText::FromString(TEXT("WASD移动 | E交互/上下车 | Q切巡航 | H呼唤车灯 | T摸耳朵 Y喂团子 G伴行 | Tab切设施 F建造 | R切磁带 | P拍立得 | U建家园")))
					]
				]
			]

			// 6. 概念图灵魂组件：视野外月球车方向箭头 + 小月兔动态呼唤气泡！
			+ SOverlay::Slot()
			[
				SNew(SConstraintCanvas)
				+ SConstraintCanvas::Slot()
				.AutoSize(true)
				.Anchors(FAnchors(0.0f, 0.0f, 0.0f, 0.0f))
				.Alignment(FVector2D(0.5f, 0.5f))
				.Offset_Lambda([this]() -> FMargin
				{
					return FMargin(OffscreenIndicatorPos.X, OffscreenIndicatorPos.Y, 0.0f, 0.0f);
				})
				[
					SAssignNew(OffscreenArrowBorder, SBorder)
					.BorderImage(ArrowBrush.Get())
					.Padding(FMargin(12.0f, 8.0f))
					.Visibility(EVisibility::Collapsed)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()
						[
							SAssignNew(OffscreenArrowHeader, STextBlock)
							.Font(ArrowFont)
							.ColorAndOpacity(FLinearColor(1.0f, 0.94f, 0.62f))
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 2.0f, 0.0f, 0.0f))
						[
							SAssignNew(OffscreenCalloutText, STextBlock)
							.Font(SmallFont)
							.ColorAndOpacity(FLinearColor::White)
						]
					]
				]
			]
		];
	}

	void ShowRadioBanner(const FText& Sender, const FText& Body)
	{
		RadioSenderText->SetText(Sender);
		RadioBodyText->SetText(Body);
		RadioTimer = 9.5f;
		RadioBannerBox->SetVisibility(EVisibility::HitTestInvisible);
	}

	virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override
	{
		SCompoundWidget::Tick(AllottedGeometry, InCurrentTime, InDeltaTime);

		if (RadioTimer > 0.0f)
		{
			RadioTimer = FMath::Max(0.0f, RadioTimer - InDeltaTime);
			if (RadioTimer <= 0.0f)
			{
				RadioBannerBox->SetVisibility(EVisibility::Collapsed);
			}
		}

		APlayerController* PC = OwnerPC.Get();
		if (!PC || !PC->GetWorld())
		{
			return;
		}

		UTerminatorSubsystem* Sub = PC->GetWorld()->GetSubsystem<UTerminatorSubsystem>();
		AMoonTravelCharacter* Player = Cast<AMoonTravelCharacter>(PC->GetPawn());
		ALunarRover* Rover = Sub ? Sub->GetRover() : nullptr;
		AMoonRabbitCompanion* Rabbit = Sub ? Sub->GetCompanion() : nullptr;
		AHomeDomeBase* Dome = Sub ? Sub->GetHomeDome() : nullptr;

		if (!Sub || !Player)
		{
			return;
		}

		// ---- 1. 顶部环月晨昏线进度条 ----
		const float RefX = Rover ? Rover->GetActorLocation().X : Player->GetActorLocation().X;
		const float Progress = Sub->GetLoopProgress(RefX);
		const FString SegName = MoonTravelText::GetSegmentDisplayName(Sub->GetSegmentAtX(RefX)).ToString();
		const FString HomeTitle = Dome ? Dome->GetCurrentHomeTitle().ToString() : TEXT("月面避难所");

		TopLoopText->SetText(FText::FromString(FString::Printf(
			TEXT("第 %d 圈  |  当前路段：%s  |  环月进度 %.0f%%  |  %s"),
			Sub->CurrentCycle, *SegName, Progress * 100.0f, *HomeTitle)));
		LoopProgressBar->SetPercent(Progress);

		// ---- 2. 左上角温度与载具状态 ----
		FLinearColor TempColor(0.45f, 0.95f, 0.62f);
		FString TempStatus = TEXT("适宜");
		if (Player->CurrentAmbientTempC < 0.0f)
		{
			TempColor = FLinearColor(0.42f, 0.78f, 1.0f);
			TempStatus = TEXT("极寒警告!");
		}
		else if (Player->CurrentAmbientTempC > 45.0f)
		{
			TempColor = FLinearColor(1.0f, 0.42f, 0.30f);
			TempStatus = TEXT("白昼高温!");
		}

		TempHeaderText->SetColorAndOpacity(TempColor);
		TempHeaderText->SetText(FText::FromString(FString::Printf(
			TEXT("晨昏线温度：%.1f°C [%s] %s"),
			Player->CurrentAmbientTempC, *TempStatus,
			Player->bInThermalProtection ? *FString::Printf(TEXT("(%s)"), *Player->ThermalProtectionSource) : TEXT(""))));
		SuitComfortBar->SetPercent(Player->SuitComfortPercent / 100.0f);
		SuitComfortBar->SetFillColorAndOpacity(TempColor);

		if (Rover)
		{
			RoverInfoText->SetText(FText::FromString(FString::Printf(
				TEXT("月球车档位：%s   |   电量：%.0f%%\n恒温罩半径：%.1fm   |   状态：%s\n♪ 车载磁带：%s"),
				*MoonTravelText::GetDriveModeDisplayName(Rover->DriveMode).ToString(),
				Rover->BatteryPercent,
				Rover->GetThermalFieldRadius() / 100.0f,
				Player->bInRover ? TEXT("驾驶中") : TEXT("路侧探索"),
				*Rover->GetCurrentTapeTitle().ToString())));
		}

		// ---- 3. 右上角小月兔情感成长卡片 ----
		if (Rabbit)
		{
			RabbitHeaderText->SetText(FText::FromString(FString::Printf(
				TEXT("%s  [%s]"),
				*Rabbit->RabbitName.ToString(),
				*MoonTravelText::GetGrowthStageDisplayName(Rabbit->GrowthStage).ToString())));

			if (Rabbit->GrowthStage == ERabbitGrowthStage::NotFound)
			{
				RabbitStatsText->SetText(FText::FromString(TEXT("线索：开着月球车向右驶入【静海旧港】，路边废墟里传来微弱的兔耳动静…")));
			}
			else
			{
				RabbitStatsText->SetText(FText::FromString(FString::Printf(
					TEXT("身高刻痕：%.1f cm   |   亲密度：%d\n情感映射倾向：%s\n状态：%s   |   拍立得相册：%d 张"),
					Rabbit->HeightCm,
					Rabbit->AffectionPoints,
					*MoonTravelText::GetPersonalityDisplayName(Rabbit->GetPersonalityBias()).ToString(),
					Rabbit->bStayingInRover ? TEXT("在车里泡茶看家") : TEXT("穿着小宇航服陪你拾荒"),
					Player->PolaroidAlbum.Num())));
			}

			if (Rabbit->BubbleDisplayTimer > 0.0f && !Rabbit->LatestBubbleText.IsEmpty())
			{
				RabbitBubbleText->SetText(FText::FromString(FString::Printf(TEXT("“%s”"), *Rabbit->LatestBubbleText.ToString())));
				RabbitBubbleBorder->SetVisibility(EVisibility::HitTestInvisible);
			}
			else
			{
				RabbitBubbleBorder->SetVisibility(EVisibility::Collapsed);
			}
		}

		// ---- 4. 左下角背包与永久设施蓝图 ----
		const FFacilityRecipe Recipe = MoonTravelText::GetFacilityRecipe(Player->SelectedFacilityType);
		InventoryAndBuildText->SetText(FText::FromString(FString::Printf(
			TEXT("【拾荒背包】合金:%d  月都遗物:%d  幻想乡漂流物:%d  团子:%d\n【路侧永久设施 [Tab切换 / F建造]】%s\n消耗：合金x%d 遗物x%d 漂流物x%d\n%s"),
			Player->Inventory.BasicAlloy,
			Player->Inventory.MoonCapitalRelic,
			Player->Inventory.GensokyoDrift,
			Player->Inventory.DangoCount,
			*Recipe.DisplayName.ToString(),
			Recipe.AlloyCost, Recipe.RelicCost, Recipe.DriftCost,
			*Recipe.Description.ToString())));

		// ---- 5. 底部提示栏 ----
		if (Player->NoticeTimer > 0.0f && !Player->LatestNoticeText.IsEmpty())
		{
			NoticeText->SetText(Player->LatestNoticeText);
			NoticeBorder->SetVisibility(EVisibility::HitTestInvisible);
		}
		else
		{
			NoticeBorder->SetVisibility(EVisibility::Collapsed);
		}

		if (!Player->ContextInteractPrompt.IsEmpty())
		{
			ContextPromptText->SetText(Player->ContextInteractPrompt);
			ContextPromptBorder->SetVisibility(EVisibility::HitTestInvisible);
		}
		else
		{
			ContextPromptBorder->SetVisibility(EVisibility::Collapsed);
		}

		// ---- 6. 概念图核心：载具超出视野时的屏幕边缘箭头 + 小月兔情感呼唤 ----
		UpdateOffscreenRoverIndicator(PC, Player, Rover, Rabbit, AllottedGeometry);
	}

private:
	void UpdateOffscreenRoverIndicator(APlayerController* PC, AMoonTravelCharacter* Player, ALunarRover* Rover, AMoonRabbitCompanion* Rabbit, const FGeometry& Geo)
	{
		if (!Rover || Player->bInRover)
		{
			OffscreenArrowBorder->SetVisibility(EVisibility::Collapsed);
			return;
		}

		int32 ViewportX = 0, ViewportY = 0;
		PC->GetViewportSize(ViewportX, ViewportY);
		if (ViewportX <= 1 || ViewportY <= 1)
		{
			OffscreenArrowBorder->SetVisibility(EVisibility::Collapsed);
			return;
		}

		FVector2D ScreenPos = FVector2D::ZeroVector;
		const bool bProjected = PC->ProjectWorldLocationToScreen(Rover->GetActorLocation() + FVector(0.0f, 0.0f, 120.0f), ScreenPos, true);

		const float MarginPx = 36.0f;
		const bool bIsOnScreen = bProjected
			&& ScreenPos.X >= MarginPx && ScreenPos.X <= ViewportX - MarginPx
			&& ScreenPos.Y >= MarginPx && ScreenPos.Y <= ViewportY - MarginPx;

		if (bIsOnScreen)
		{
			OffscreenArrowBorder->SetVisibility(EVisibility::Collapsed);
			return;
		}

		// 若在相机后方或视野外，根据相对世界方向 (DeltaX -> 屏幕右, DeltaY -> 屏幕下) 精确指向载具
		const FVector DeltaWorld = Rover->GetActorLocation() - Player->GetActorLocation();
		const float DistMeters = DeltaWorld.Size2D() / 100.0f;
		FVector2D Dir2D(DeltaWorld.X, DeltaWorld.Y);
		if (!Dir2D.Normalize())
		{
			Dir2D = FVector2D(1.0f, 0.0f);
		}

		// Slate LocalSize 与屏幕像素比例换算（兼容高 DPI 缩放）
		const FVector2D LocalSize = Geo.GetLocalSize();
		const FVector2D Center = LocalSize * 0.5f;
		const float HalfW = FMath::Max(100.0f, Center.X - 180.0f);
		const float HalfH = FMath::Max(80.0f, Center.Y - 120.0f);

		const float ScaleX = (FMath::Abs(Dir2D.X) > KINDA_SMALL_NUMBER) ? (HalfW / FMath::Abs(Dir2D.X)) : 1e6f;
		const float ScaleY = (FMath::Abs(Dir2D.Y) > KINDA_SMALL_NUMBER) ? (HalfH / FMath::Abs(Dir2D.Y)) : 1e6f;
		const float EdgeScale = FMath::Min(ScaleX, ScaleY);

		OffscreenIndicatorPos = Center + Dir2D * EdgeScale;

		// 根据 8 方向挑选直观的方向箭头符号
		const float AngleDeg = FMath::RadiansToDegrees(FMath::Atan2(Dir2D.Y, Dir2D.X));
		const TCHAR* ArrowGlyph = TEXT("▶");
		if (AngleDeg >= -22.5f && AngleDeg < 22.5f)        ArrowGlyph = TEXT("▶");
		else if (AngleDeg >= 22.5f && AngleDeg < 67.5f)    ArrowGlyph = TEXT("↘");
		else if (AngleDeg >= 67.5f && AngleDeg < 112.5f)   ArrowGlyph = TEXT("▼");
		else if (AngleDeg >= 112.5f && AngleDeg < 157.5f)  ArrowGlyph = TEXT("↙");
		else if (AngleDeg >= 157.5f || AngleDeg < -157.5f) ArrowGlyph = TEXT("◀");
		else if (AngleDeg >= -157.5f && AngleDeg < -112.5f)ArrowGlyph = TEXT("↖");
		else if (AngleDeg >= -112.5f && AngleDeg < -67.5f) ArrowGlyph = TEXT("▲");
		else                                               ArrowGlyph = TEXT("↗");

		OffscreenArrowHeader->SetText(FText::FromString(FString::Printf(TEXT("%s 月球车 · %.1f m"), ArrowGlyph, DistMeters)));
		if (Rabbit)
		{
			OffscreenCalloutText->SetText(Rabbit->GetOffscreenCalloutText(DeltaWorld.Size2D(), Player->CurrentAmbientTempC));
		}
		else
		{
			OffscreenCalloutText->SetText(FText::FromString(TEXT("按 [H] 呼唤车灯")));
		}

		OffscreenArrowBorder->SetVisibility(EVisibility::HitTestInvisible);
	}

	TWeakObjectPtr<APlayerController> OwnerPC;
	TSharedPtr<FSlateColorBrush> PanelBrush;
	TSharedPtr<FSlateColorBrush> WarmBubbleBrush;
	TSharedPtr<FSlateColorBrush> RadioBrush;
	TSharedPtr<FSlateColorBrush> ArrowBrush;
	TSharedPtr<FSlateColorBrush> PromptBrush;

	TSharedPtr<STextBlock> TopLoopText;
	TSharedPtr<SProgressBar> LoopProgressBar;
	TSharedPtr<SBorder> RadioBannerBox;
	TSharedPtr<STextBlock> RadioSenderText;
	TSharedPtr<STextBlock> RadioBodyText;
	float RadioTimer = 0.0f;

	TSharedPtr<STextBlock> TempHeaderText;
	TSharedPtr<SProgressBar> SuitComfortBar;
	TSharedPtr<STextBlock> RoverInfoText;

	TSharedPtr<STextBlock> RabbitHeaderText;
	TSharedPtr<STextBlock> RabbitStatsText;
	TSharedPtr<SBorder> RabbitBubbleBorder;
	TSharedPtr<STextBlock> RabbitBubbleText;

	TSharedPtr<STextBlock> InventoryAndBuildText;

	TSharedPtr<SBorder> NoticeBorder;
	TSharedPtr<STextBlock> NoticeText;
	TSharedPtr<SBorder> ContextPromptBorder;
	TSharedPtr<STextBlock> ContextPromptText;

	TSharedPtr<SBorder> OffscreenArrowBorder;
	TSharedPtr<STextBlock> OffscreenArrowHeader;
	TSharedPtr<STextBlock> OffscreenCalloutText;
	FVector2D OffscreenIndicatorPos = FVector2D(400.0f, 200.0f);
};

void AMoonTravelHUD::BeginPlay()
{
	Super::BeginPlay();

	if (GEngine && GEngine->GameViewport && GetOwningPlayerController())
	{
		OverlayWidget = SNew(SMoonTravelOverlay).OwnerPC(GetOwningPlayerController());
		GEngine->GameViewport->AddViewportWidgetContent(OverlayWidget.ToSharedRef(), 10);
	}

	if (UTerminatorSubsystem* Sub = GetWorld()->GetSubsystem<UTerminatorSubsystem>())
	{
		Sub->OnRadioBroadcastReceived.AddDynamic(this, &AMoonTravelHUD::HandleRadioBroadcast);
	}
}

void AMoonTravelHUD::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (GEngine && GEngine->GameViewport && OverlayWidget.IsValid())
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(OverlayWidget.ToSharedRef());
	}
	OverlayWidget.Reset();
	Super::EndPlay(EndPlayReason);
}

void AMoonTravelHUD::HandleRadioBroadcast(FText SenderName, FText MessageText)
{
	if (OverlayWidget.IsValid())
	{
		OverlayWidget->ShowRadioBanner(SenderName, MessageText);
	}
}
