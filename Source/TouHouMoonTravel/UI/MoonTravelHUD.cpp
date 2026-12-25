// Copyright TouHou MoonTravel. All Rights Reserved.

#include "UI/MoonTravelHUD.h"
#include "Systems/TerminatorSubsystem.h"
#include "Systems/MoonAudioManager.h"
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
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SConstraintCanvas.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Notifications/SProgressBar.h"
#include "Widgets/SBoxPanel.h"
#include "Styling/CoreStyle.h"
#include "Brushes/SlateColorBrush.h"

/**
 * 完整策划案纯 C++ Slate 情感陪伴界面：
 * - 实时 HUD + 视野外载具箭头与小月兔呼唤气泡 + 极寒/酷热边缘温度提示
 * - 4 套鼠标可交互面板：驻车露营与情绪树洞 / 车厢微交互 / 铃瑚清兰团子补给站 / 环月手账与拍立得相册
 * - 一键沉浸挂机巡航陪伴极简模式 [Z]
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

		PanelBrush = MakeShared<FSlateColorBrush>(FLinearColor(0.05f, 0.07f, 0.13f, 0.82f));
		ModalBgBrush = MakeShared<FSlateColorBrush>(FLinearColor(0.03f, 0.04f, 0.09f, 0.93f));
		CardBrush = MakeShared<FSlateColorBrush>(FLinearColor(0.11f, 0.13f, 0.22f, 0.92f));
		WarmBubbleBrush = MakeShared<FSlateColorBrush>(FLinearColor(0.20f, 0.12f, 0.26f, 0.92f));
		RadioBrush = MakeShared<FSlateColorBrush>(FLinearColor(0.10f, 0.18f, 0.30f, 0.92f));
		ArrowBrush = MakeShared<FSlateColorBrush>(FLinearColor(0.12f, 0.42f, 0.68f, 0.94f));
		PromptBrush = MakeShared<FSlateColorBrush>(FLinearColor(0.08f, 0.10f, 0.16f, 0.90f));
		ThermalEdgeBrush = MakeShared<FSlateColorBrush>(FLinearColor(0.25f, 0.65f, 1.0f, 0.25f));

		const FSlateFontInfo HeroFont = FCoreStyle::GetDefaultFontStyle("Bold", 26);
		const FSlateFontInfo BigTitleFont = FCoreStyle::GetDefaultFontStyle("Bold", 18);
		const FSlateFontInfo TitleFont = FCoreStyle::GetDefaultFontStyle("Bold", 14);
		const FSlateFontInfo BodyFont = FCoreStyle::GetDefaultFontStyle("Regular", 12);
		const FSlateFontInfo SmallFont = FCoreStyle::GetDefaultFontStyle("Regular", 11);
		const FSlateFontInfo ArrowFont = FCoreStyle::GetDefaultFontStyle("Bold", 14);

		auto MakeActionBtn = [&](const FString& Label, FOnClicked OnClickedDelegate) -> TSharedRef<SWidget>
		{
			return SNew(SButton)
				.OnClicked(OnClickedDelegate)
				.ContentPadding(FMargin(14.0f, 8.0f))
				[
					SNew(STextBlock)
					.Font(BodyFont)
					.ColorAndOpacity(FLinearColor(0.08f, 0.09f, 0.12f))
					.Text(FText::FromString(Label))
				];
		};

		ChildSlot
		[
			SNew(SOverlay)

			// 0. 极寒/白昼高温边缘警示边框
			+ SOverlay::Slot()
			[
				SAssignNew(ThermalEdgeOverlay, SBorder)
				.BorderImage(ThermalEdgeBrush.Get())
				.Visibility(EVisibility::Collapsed)
			]

			// 1. 顶部居中：环月进度条 + 东方电波横幅
			+ SOverlay::Slot()
			.HAlign(HAlign_Center)
			.VAlign(VAlign_Top)
			.Padding(FMargin(0.0f, 12.0f, 0.0f, 0.0f))
			[
				SNew(SVerticalBox)

				+ SVerticalBox::Slot().AutoHeight()
				[
					SAssignNew(TopBarContainer, SBorder)
					.BorderImage(PanelBrush.Get())
					.Padding(FMargin(18.0f, 9.0f))
					[
						SNew(SBox).WidthOverride(580.0f)
						[
							SNew(SVerticalBox)
							+ SVerticalBox::Slot().AutoHeight()
							[
								SAssignNew(TopLoopText, STextBlock)
								.Font(TitleFont)
								.ColorAndOpacity(FLinearColor(1.0f, 0.90f, 0.66f))
								.Justification(ETextJustify::Center)
							]
							+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 5.0f, 0.0f, 0.0f))
							[
								SNew(SBox).HeightOverride(9.0f)
								[
									SAssignNew(LoopProgressBar, SProgressBar)
									.Percent(0.0f)
									.FillColorAndOpacity(FLinearColor(0.98f, 0.72f, 0.30f))
								]
							]
						]
					]
				]

				+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 8.0f, 0.0f, 0.0f))
				[
					SAssignNew(RadioBannerBox, SBorder)
					.BorderImage(RadioBrush.Get())
					.Padding(FMargin(16.0f, 8.0f))
					.Visibility(EVisibility::Collapsed)
					[
						SNew(SBox).WidthOverride(580.0f)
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

			// 2. 左上角：晨昏线温度 + 载具状态
			+ SOverlay::Slot()
			.HAlign(HAlign_Left)
			.VAlign(VAlign_Top)
			.Padding(FMargin(16.0f, 16.0f, 0.0f, 0.0f))
			[
				SAssignNew(LeftTopContainer, SBorder)
				.BorderImage(PanelBrush.Get())
				.Padding(FMargin(14.0f, 10.0f))
				[
					SNew(SBox).WidthOverride(335.0f)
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
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 5.0f, 0.0f, 0.0f))
						[
							SAssignNew(RoverInfoText, STextBlock)
							.Font(BodyFont)
							.AutoWrapText(true)
							.ColorAndOpacity(FLinearColor(0.84f, 0.90f, 0.98f))
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 5.0f, 0.0f, 2.0f))
						[
							SNew(SBox).HeightOverride(8.0f)
							[
								SAssignNew(RoverFuelBar, SProgressBar)
								.Percent(1.0f)
								.FillColorAndOpacity(FLinearColor(0.98f, 0.72f, 0.25f))
							]
						]
						// 没燃料或随线慢速跑圈时直接显示醒目可点击【跳过这段时间】按钮！
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 8.0f, 0.0f, 0.0f))
						[
							SAssignNew(SkipLoopButtonBox, SBox)
							.Visibility(EVisibility::Collapsed)
							[
								MakeActionBtn(TEXT("⏩ 跳过慢速随线跑圈时间，直接回家 [X]"), FOnClicked::CreateLambda([this]() {
									if (auto* C = GetPlayerChar()) C->SkipSlowLoopTime();
									return FReply::Handled();
								}))
							]
						]
					]
				]
			]

			// 3. 右上角：小月兔女儿卡片 + 实时情感气泡
			+ SOverlay::Slot()
			.HAlign(HAlign_Right)
			.VAlign(VAlign_Top)
			.Padding(FMargin(0.0f, 16.0f, 16.0f, 0.0f))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[
					SAssignNew(RightTopContainer, SBorder)
					.BorderImage(PanelBrush.Get())
					.Padding(FMargin(14.0f, 10.0f))
					[
						SNew(SBox).WidthOverride(345.0f)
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
							+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 5.0f, 0.0f, 0.0f))
							[
								SNew(SBox).HeightOverride(7.0f)
								[
									SAssignNew(RabbitMoodBar, SProgressBar)
									.Percent(1.0f)
									.FillColorAndOpacity(FLinearColor(1.0f, 0.62f, 0.80f))
								]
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
						SNew(SBox).WidthOverride(345.0f)
						[
							SAssignNew(RabbitBubbleText, STextBlock)
							.Font(BodyFont)
							.AutoWrapText(true)
							.ColorAndOpacity(FLinearColor(1.0f, 0.95f, 0.88f))
						]
					]
				]
			]

			// 4. 左下角：拾荒背包 & 11 种路侧永久设施蓝图
			+ SOverlay::Slot()
			.HAlign(HAlign_Left)
			.VAlign(VAlign_Bottom)
			.Padding(FMargin(16.0f, 0.0f, 0.0f, 16.0f))
			[
				SAssignNew(LeftBottomContainer, SBorder)
				.BorderImage(PanelBrush.Get())
				.Padding(FMargin(14.0f, 10.0f))
				[
					SNew(SBox).WidthOverride(365.0f)
					[
						SAssignNew(InventoryAndBuildText, STextBlock)
						.Font(BodyFont)
						.AutoWrapText(true)
						.ColorAndOpacity(FLinearColor(0.92f, 0.95f, 1.0f))
					]
				]
			]

			// 5. 底部居中：通知条 + 上下文交互 + 键位栏（沉浸模式时替换为极简磁带条）
			+ SOverlay::Slot()
			.HAlign(HAlign_Center)
			.VAlign(VAlign_Bottom)
			.Padding(FMargin(0.0f, 0.0f, 0.0f, 16.0f))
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
					.Padding(FMargin(18.0f, 7.0f))
					.Visibility(EVisibility::Collapsed)
					[
						SAssignNew(ContextPromptText, STextBlock)
						.Font(TitleFont)
						.ColorAndOpacity(FLinearColor(0.66f, 0.98f, 0.72f))
					]
				]

				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
				[
					SAssignNew(BottomKeybarContainer, SBorder)
					.BorderImage(PanelBrush.Get())
					.Padding(FMargin(14.0f, 6.0f))
					[
						SNew(STextBlock)
						.Font(SmallFont)
						.ColorAndOpacity(FLinearColor(0.75f, 0.80f, 0.88f))
						.Text(FText::FromString(TEXT("WASD移动 | E交互/上下车 | Q切4档速度油耗 | X跳过慢速跑圈 | K家门安排女儿 | H呼唤 | T摸耳 Y喂团子 G伴行 | C车厢 V露营 J手账 | Tab+F设施 | U建家园")))
					]
				]

				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
				[
					SAssignNew(AmbientBarContainer, SBorder)
					.BorderImage(PanelBrush.Get())
					.Padding(FMargin(20.0f, 8.0f))
					.Visibility(EVisibility::Collapsed)
					[
						SAssignNew(AmbientBarText, STextBlock)
						.Font(BodyFont)
						.ColorAndOpacity(FLinearColor(1.0f, 0.92f, 0.75f))
					]
				]
			]

			// 6. 概念图核心：视野外载具箭头 + 小月兔呼唤气泡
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

			// =========================================================================
			// 7. 模态交互面板 A：驻车露营篝火 & 情绪树洞 [V]
			// =========================================================================
			+ SOverlay::Slot()
			.HAlign(HAlign_Center)
			.VAlign(VAlign_Center)
			[
				SAssignNew(CampModalPanel, SBorder)
				.BorderImage(ModalBgBrush.Get())
				.Padding(FMargin(26.0f, 22.0f))
				.Visibility(EVisibility::Collapsed)
				[
					SNew(SBox).WidthOverride(640.0f)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(STextBlock).Font(BigTitleFont).ColorAndOpacity(FLinearColor(1.0f, 0.86f, 0.55f))
							.Text(FText::FromString(TEXT("晨昏线恒温露营 · 篝火夜话与情绪树洞")))
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 6.0f, 0.0f, 14.0f))
						[
							SAssignNew(CampSubtitleText, STextBlock).Font(BodyFont).AutoWrapText(true).ColorAndOpacity(FLinearColor(0.86f, 0.90f, 0.96f))
							.Text(FText::FromString(TEXT("恒温小烤炉滋滋作响，蓝色地球悬在天幕正中。想聊聊今天的心情，还是烤几串月见团子？")))
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 4.0f))
						[
							MakeActionBtn(TEXT("🍡 烤一炉热乎乎的月见团子（零惩罚治愈小料理）"), FOnClicked::CreateLambda([this]() {
								if (auto* C = GetPlayerChar()) C->CookCampfireDango();
								return FReply::Handled();
							}))
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 4.0f))
						[
							MakeActionBtn(TEXT("📖 给小月兔读一段《竹取物语》与永远亭月光竹简故事"), FOnClicked::CreateLambda([this]() {
								if (auto* C = GetPlayerChar()) C->ReadBedtimeStoryAtCamp();
								return FReply::Handled();
							}))
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 12.0f, 0.0f, 6.0f))
						[
							SNew(STextBlock).Font(TitleFont).ColorAndOpacity(FLinearColor(1.0f, 0.80f, 0.92f))
							.Text(FText::FromString(TEXT("【心情树洞】告诉小月兔你今天的真实心情（她会一直记在心里）：")))
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 3.0f))
						[
							MakeActionBtn(TEXT("🌙 今天有点累，想停下来安静放空一会儿"), FOnClicked::CreateLambda([this]() {
								if (auto* C = GetPlayerChar()) C->ShareMoodAtCamp(EPlayerMoodTag::TiredNeedRest);
								return FReply::Handled();
							}))
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 3.0f))
						[
							MakeActionBtn(TEXT("✨ 今天遇到了件开心的小事，想分享给你听！"), FOnClicked::CreateLambda([this]() {
								if (auto* C = GetPlayerChar()) C->ShareMoodAtCamp(EPlayerMoodTag::HappyLittleThing);
								return FReply::Handled();
							}))
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 3.0f))
						[
							MakeActionBtn(TEXT("☁️ 心里有些烦心事，想听听你的安慰"), FOnClicked::CreateLambda([this]() {
								if (auto* C = GetPlayerChar()) C->ShareMoodAtCamp(EPlayerMoodTag::AnxiousNeedTalk);
								return FReply::Handled();
							}))
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 3.0f))
						[
							MakeActionBtn(TEXT("🌌 什么也不说，只想安安静静有人陪着看地球"), FOnClicked::CreateLambda([this]() {
								if (auto* C = GetPlayerChar()) C->ShareMoodAtCamp(EPlayerMoodTag::QuietCompany);
								return FReply::Handled();
							}))
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 14.0f, 0.0f, 0.0f))
						[
							MakeActionBtn(TEXT("关闭面板（保留帐篷） / 再按 [V] 收起帐篷出发"), FOnClicked::CreateLambda([this]() {
								if (auto* C = GetPlayerChar()) C->CloseMenuMode();
								return FReply::Handled();
							}))
						]
					]
				]
			]

			// =========================================================================
			// 8. 模态交互面板 B：车厢内高频日常微交互 [C]
			// =========================================================================
			+ SOverlay::Slot()
			.HAlign(HAlign_Center)
			.VAlign(VAlign_Center)
			[
				SAssignNew(CabinModalPanel, SBorder)
				.BorderImage(ModalBgBrush.Get())
				.Padding(FMargin(26.0f, 22.0f))
				.Visibility(EVisibility::Collapsed)
				[
					SNew(SBox).WidthOverride(580.0f)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(STextBlock).Font(BigTitleFont).ColorAndOpacity(FLinearColor(1.0f, 0.85f, 0.65f))
							.Text(FText::FromString(TEXT("温暖车厢 · 与小月兔的日常微交互")))
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 6.0f, 0.0f, 12.0f))
						[
							SAssignNew(CabinStatusText, STextBlock).Font(BodyFont).AutoWrapText(true).ColorAndOpacity(FLinearColor(0.88f, 0.92f, 0.98f))
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 4.0f))
						[
							MakeActionBtn(TEXT("🛏️ 轻轻给小月兔盖上暖绒毛毯（调低收音机进入守候模式）"), FOnClicked::CreateLambda([this]() {
								if (auto* C = GetPlayerChar()) C->CabinTuckBlanket();
								return FReply::Handled();
							}))
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 4.0f))
						[
							MakeActionBtn(TEXT("🖍️ 在起雾的车窗上画涂鸦（毛玉 / 阴阳玉 / 蓝地球 / 兔耳）"), FOnClicked::CreateLambda([this]() {
								if (auto* C = GetPlayerChar()) C->CabinDoodleWindow();
								return FReply::Handled();
							}))
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 4.0f))
						[
							MakeActionBtn(TEXT("🎀 给小月兔更换头顶的东方发饰（实体模型实时变化）"), FOnClicked::CreateLambda([this]() {
								if (auto* C = GetPlayerChar()) C->CabinCycleRabbitAccessory();
								return FReply::Handled();
							}))
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 4.0f))
						[
							MakeActionBtn(TEXT("🐰 摸摸兔耳朵聊天  /  🍡 喂一串热乎乎的月见团子"), FOnClicked::CreateLambda([this]() {
								if (auto* C = GetPlayerChar()) C->InteractWithRabbit(C->Inventory.DangoCount > 0);
								return FReply::Handled();
							}))
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 4.0f))
						[
							MakeActionBtn(TEXT("📼 切换下一盘车载东方风格改编磁带"), FOnClicked::CreateLambda([this]() {
								if (auto* C = GetPlayerChar()) C->NextRoverTape();
								return FReply::Handled();
							}))
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 4.0f))
						[
							MakeActionBtn(TEXT("🛏️ 装修 2F 中段【女儿樱粉卧室 & 照片墙】（合金x4 遗物x1 漂流物x1 | 亮窗 + 降随行油耗至×1.25）"), FOnClicked::CreateLambda([this]() {
								if (auto* C = GetPlayerChar()) C->CraftAndAttachTrailer(1);
								return FReply::Handled();
							}))
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 4.0f))
						[
							MakeActionBtn(TEXT("🌿 改造 2F 后段【月见草温室、波动电台 & 扩容燃料舱】（合金x5 遗物x2 漂流物x1 | 燃料上限160%）"), FOnClicked::CreateLambda([this]() {
								if (auto* C = GetPlayerChar()) C->CraftAndAttachTrailer(2);
								return FReply::Handled();
							}))
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 4.0f))
						[
							MakeActionBtn(TEXT("⛽ 应急提炼燃料（消耗 1 份合金，补充 +30% 燃料）"), FOnClicked::CreateLambda([this]() {
								if (auto* C = GetPlayerChar()) C->RefuelFromAlloy();
								return FReply::Handled();
							}))
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 4.0f))
						[
							MakeActionBtn(TEXT("⏩ 跳过当前慢速随线跑圈时间，直接回到家园 [X]"), FOnClicked::CreateLambda([this]() {
								if (auto* C = GetPlayerChar()) C->SkipSlowLoopTime();
								return FReply::Handled();
							}))
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 12.0f, 0.0f, 0.0f))
						[
							MakeActionBtn(TEXT("返回驾驶与探索 [Esc / C]"), FOnClicked::CreateLambda([this]() {
								if (auto* C = GetPlayerChar()) C->CloseMenuMode();
								return FReply::Handled();
							}))
						]
					]
				]
			]

			// =========================================================================
			// 9. 模态交互面板 C：铃瑚 & 清兰的玉兔团子补给站
			// =========================================================================
			+ SOverlay::Slot()
			.HAlign(HAlign_Center)
			.VAlign(VAlign_Center)
			[
				SAssignNew(ShopModalPanel, SBorder)
				.BorderImage(ModalBgBrush.Get())
				.Padding(FMargin(26.0f, 22.0f))
				.Visibility(EVisibility::Collapsed)
				[
					SNew(SBox).WidthOverride(640.0f)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(STextBlock).Font(BigTitleFont).ColorAndOpacity(FLinearColor(1.0f, 0.78f, 0.36f))
							.Text(FText::FromString(TEXT("玉兔捣药场遗迹 · 铃瑚 & 清兰的团子补给站")))
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 6.0f, 0.0f, 12.0f))
						[
							SAssignNew(ShopStockText, STextBlock).Font(BodyFont).AutoWrapText(true).ColorAndOpacity(FLinearColor(0.92f, 0.94f, 0.98f))
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 3.0f))
						[
							MakeActionBtn(TEXT("🍡 兑换【特制桂花月见团子 x4】（消耗：合金 x1）"), FOnClicked::CreateLambda([this]() {
								if (auto* C = GetPlayerChar()) C->ShopBuyDangoPack();
								return FReply::Handled();
							}))
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 3.0f))
						[
							MakeActionBtn(TEXT("⭐ 女儿发饰【魔理沙星星发卡】（消耗：合金 x1 + 漂流物 x1）"), FOnClicked::CreateLambda([this]() {
								if (auto* C = GetPlayerChar()) C->ShopBuyAccessory(ERabbitAccessory::MarisaStarClip, 1, 1);
								return FReply::Handled();
							}))
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 3.0f))
						[
							MakeActionBtn(TEXT("🎧 女儿发饰【铃仙波动耳饰】（消耗：合金 x2 + 漂流物 x1）"), FOnClicked::CreateLambda([this]() {
								if (auto* C = GetPlayerChar()) C->ShopBuyAccessory(ERabbitAccessory::ReisenEarpiece, 2, 1);
								return FReply::Handled();
							}))
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 3.0f))
						[
							MakeActionBtn(TEXT("👑 女儿发饰【月面三色小发冠】（消耗：合金 x2 + 漂流物 x2）"), FOnClicked::CreateLambda([this]() {
								if (auto* C = GetPlayerChar()) C->ShopBuyAccessory(ERabbitAccessory::HecatiaCrown, 2, 2);
								return FReply::Handled();
							}))
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 3.0f))
						[
							MakeActionBtn(TEXT("🎎 房车挂件【博丽灵梦晴天娃娃】（消耗：合金 x2 + 漂流物 x1）"), FOnClicked::CreateLambda([this]() {
								if (auto* C = GetPlayerChar()) C->ShopBuyRoverCharm(0);
								return FReply::Handled();
							}))
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 3.0f))
						[
							MakeActionBtn(TEXT("🧹 房车挂件【魔理沙迷你扫帚】（消耗：合金 x2 + 漂流物 x1）"), FOnClicked::CreateLambda([this]() {
								if (auto* C = GetPlayerChar()) C->ShopBuyRoverCharm(1);
								return FReply::Handled();
							}))
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 3.0f))
						[
							MakeActionBtn(TEXT("🎐 房车挂件【雾之湖冰晶风铃】（消耗：合金 x2 + 漂流物 x1）"), FOnClicked::CreateLambda([this]() {
								if (auto* C = GetPlayerChar()) C->ShopBuyRoverCharm(2);
								return FReply::Handled();
							}))
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 12.0f, 0.0f, 0.0f))
						[
							MakeActionBtn(TEXT("和铃瑚清兰挥手道别 [Esc]"), FOnClicked::CreateLambda([this]() {
								if (auto* C = GetPlayerChar()) C->CloseMenuMode();
								return FReply::Handled();
							}))
						]
					]
				]
			]

			// =========================================================================
			// 10. 模态交互面板 D：环月手账、拍立得相册、身高刻痕与东方电波归档 [J]
			// =========================================================================
			+ SOverlay::Slot()
			.HAlign(HAlign_Center)
			.VAlign(VAlign_Center)
			[
				SAssignNew(JournalModalPanel, SBorder)
				.BorderImage(ModalBgBrush.Get())
				.Padding(FMargin(26.0f, 22.0f))
				.Visibility(EVisibility::Collapsed)
				[
					SNew(SBox).WidthOverride(760.0f).HeightOverride(560.0f)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(STextBlock).Font(BigTitleFont).ColorAndOpacity(FLinearColor(1.0f, 0.88f, 0.68f))
							.Text(FText::FromString(TEXT("晨昏线环月手账 · 拍立得照片墙 · 车厢身高刻痕 · 东方电波归档")))
						]
						+ SVerticalBox::Slot().FillHeight(1.0f).Padding(FMargin(0.0f, 12.0f))
						[
							SNew(SScrollBox)
							+ SScrollBox::Slot()
							[
								SAssignNew(JournalDumpText, STextBlock)
								.Font(BodyFont)
								.AutoWrapText(true)
								.ColorAndOpacity(FLinearColor(0.92f, 0.94f, 0.98f))
							]
						]
						+ SVerticalBox::Slot().AutoHeight()
						[
							MakeActionBtn(TEXT("合上手账继续旅程 [Esc / J]"), FOnClicked::CreateLambda([this]() {
								if (auto* C = GetPlayerChar()) C->CloseMenuMode();
								return FReply::Handled();
							}))
						]
					]
				]
			]

			// =========================================================================
			// 11. 开始场景界面（标题菜单：继续游戏 / 新游戏）
			// =========================================================================
			+ SOverlay::Slot()
			.HAlign(HAlign_Center)
			.VAlign(VAlign_Center)
			[
				SAssignNew(TitleScreenPanel, SBorder)
				.BorderImage(ModalBgBrush.Get())
				.Padding(FMargin(42.0f, 36.0f))
				.Visibility(EVisibility::Collapsed)
				[
					SNew(SBox).WidthOverride(560.0f)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
						[
							SNew(STextBlock).Font(HeroFont).ColorAndOpacity(FLinearColor(1.0f, 0.90f, 0.65f))
							.Text(FText::FromString(TEXT("晨昏线上的小月兔")))
						]
						+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(FMargin(0.0f, 6.0f, 0.0f, 20.0f))
						[
							SNew(STextBlock).Font(BodyFont).ColorAndOpacity(FLinearColor(0.80f, 0.86f, 0.96f))
							.Text(FText::FromString(TEXT("TouHou MoonTravel · 月球晨昏线环月公路与情感陪伴")))
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 6.0f))
						[
							SAssignNew(ContinueGameButton, SButton)
							.OnClicked(FOnClicked::CreateLambda([this]() {
								if (auto* C = GetPlayerChar()) C->ContinueGameFromTitle();
								return FReply::Handled();
							}))
							.ContentPadding(FMargin(18.0f, 12.0f))
							[
								SAssignNew(ContinueButtonText, STextBlock)
								.Font(TitleFont)
								.Justification(ETextJustify::Center)
								.ColorAndOpacity(FLinearColor(0.08f, 0.09f, 0.12f))
								.Text(FText::FromString(TEXT("▶ 继续游戏")))
							]
						]
						+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(FMargin(0.0f, 2.0f, 0.0f, 10.0f))
						[
							SAssignNew(SaveSummaryText, STextBlock)
							.Font(SmallFont)
							.ColorAndOpacity(FLinearColor(0.70f, 0.78f, 0.90f))
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 6.0f))
						[
							SNew(SButton)
							.OnClicked(FOnClicked::CreateLambda([this]() {
								if (auto* C = GetPlayerChar()) C->StartNewGameFromTitle();
								return FReply::Handled();
							}))
							.ContentPadding(FMargin(18.0f, 12.0f))
							[
								SNew(STextBlock)
								.Font(TitleFont)
								.Justification(ETextJustify::Center)
								.ColorAndOpacity(FLinearColor(0.08f, 0.09f, 0.12f))
								.Text(FText::FromString(TEXT("✦ 新游戏（从月面家园出发）")))
							]
						]
					]
				]
			]

			// =========================================================================
			// 12. 回家后再次出发前的【小月兔留家 vs 随行】抉择面板
			// =========================================================================
			+ SOverlay::Slot()
			.HAlign(HAlign_Center)
			.VAlign(VAlign_Center)
			[
				SAssignNew(DepartureModalPanel, SBorder)
				.BorderImage(ModalBgBrush.Get())
				.Padding(FMargin(28.0f, 24.0f))
				.Visibility(EVisibility::Collapsed)
				[
					SNew(SBox).WidthOverride(640.0f)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(STextBlock).Font(BigTitleFont).ColorAndOpacity(FLinearColor(1.0f, 0.85f, 0.68f))
							.Text(FText::FromString(TEXT("启程安排 · 这一圈要带小月兔一起出去吗？")))
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 8.0f, 0.0f, 16.0f))
						[
							SAssignNew(DepartureDescText, STextBlock)
							.Font(BodyFont)
							.AutoWrapText(true)
							.ColorAndOpacity(FLinearColor(0.88f, 0.92f, 0.98f))
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 5.0f))
						[
							MakeActionBtn(TEXT("🚗 带着小月兔一起出去（女儿开心保心情 | 代价：车载油耗 ×1.45 且定时消耗团子/合金补给）"), FOnClicked::CreateLambda([this]() {
								if (auto* C = GetPlayerChar()) C->ChooseRabbitOuting(false);
								return FReply::Handled();
							}))
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 5.0f))
						[
							MakeActionBtn(TEXT("🏠 让小月兔留在家里看家（轻装省油省资源 | 代价：外出越久她越思念孤单，持续下降心情）"), FOnClicked::CreateLambda([this]() {
								if (auto* C = GetPlayerChar()) C->ChooseRabbitOuting(true);
								return FReply::Handled();
							}))
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 12.0f, 0.0f, 0.0f))
						[
							MakeActionBtn(TEXT("先在家园多陪她一会儿（暂不出车）[Esc]"), FOnClicked::CreateLambda([this]() {
								if (auto* C = GetPlayerChar()) C->CloseMenuMode();
								return FReply::Handled();
							}))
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
		RadioTimer = 10.0f;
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
		if (!PC || !PC->GetWorld()) return;

		UTerminatorSubsystem* Sub = PC->GetWorld()->GetSubsystem<UTerminatorSubsystem>();
		AMoonTravelCharacter* Player = Cast<AMoonTravelCharacter>(PC->GetPawn());
		ALunarRover* Rover = Sub ? Sub->GetRover() : nullptr;
		AMoonRabbitCompanion* Rabbit = Sub ? Sub->GetCompanion() : nullptr;
		AHomeDomeBase* Dome = Sub ? Sub->GetHomeDome() : nullptr;

		if (!Sub || !Player) return;

		// ---- 标题开始场景 & 沉浸挂机巡航极简模式控制 ----
		const bool bTitleMode = (Player->CurrentMenuMode == EMoonMenuMode::TitleScreen);
		const bool bAmbient = Player->bAmbientCruiseMode;
		const EVisibility StandardHudVis = (bTitleMode || bAmbient) ? EVisibility::Collapsed : EVisibility::SelfHitTestInvisible;
		TopBarContainer->SetVisibility(StandardHudVis);
		LeftTopContainer->SetVisibility(StandardHudVis);
		RightTopContainer->SetVisibility(StandardHudVis);
		LeftBottomContainer->SetVisibility(StandardHudVis);
		BottomKeybarContainer->SetVisibility(StandardHudVis);

		TitleScreenPanel->SetVisibility(bTitleMode ? EVisibility::Visible : EVisibility::Collapsed);
		if (bTitleMode)
		{
			FString SummaryStr;
			const bool bHasSave = Sub->HasExistingSaveGame(SummaryStr);
			ContinueGameButton->SetEnabled(bHasSave);
			SaveSummaryText->SetText(FText::FromString(SummaryStr));
			AmbientBarContainer->SetVisibility(EVisibility::Collapsed);
			ThermalEdgeOverlay->SetVisibility(EVisibility::Collapsed);
			OffscreenArrowBorder->SetVisibility(EVisibility::Collapsed);
			ContextPromptBorder->SetVisibility(EVisibility::Collapsed);
			NoticeBorder->SetVisibility(EVisibility::Collapsed);
			CampModalPanel->SetVisibility(EVisibility::Collapsed);
			CabinModalPanel->SetVisibility(EVisibility::Collapsed);
			ShopModalPanel->SetVisibility(EVisibility::Collapsed);
			JournalModalPanel->SetVisibility(EVisibility::Collapsed);
			DepartureModalPanel->SetVisibility(EVisibility::Collapsed);
			return;
		}

		if (bAmbient)
		{
			AmbientBarContainer->SetVisibility(EVisibility::HitTestInvisible);
			const FString TapeTitle = Rover ? Rover->GetCurrentTapeTitle().ToString() : TEXT("月风八音盒");
			const FString SegName = MoonTravelText::GetSegmentDisplayName(Sub->GetSegmentAtX(Rover ? Rover->GetActorLocation().X : 0.0f)).ToString();
			AmbientBarText->SetText(FText::FromString(FString::Printf(
				TEXT("♪ 沉浸环月巡航陪伴中  |  第 %d 圈 · %s  |  正在播放：《%s》  |  按 [Z/Esc] 恢复界面  [R] 换歌  [M] 静音"),
				Sub->CurrentCycle, *SegName, *TapeTitle)));
		}
		else
		{
			AmbientBarContainer->SetVisibility(EVisibility::Collapsed);
		}

		// ---- 极寒/白昼高温边缘警示呼吸光晕 ----
		if (!Player->bInRover && !Player->bInThermalProtection && (Player->CurrentAmbientTempC < 0.0f || Player->CurrentAmbientTempC > 45.0f))
		{
			const float Pulse = 0.14f + 0.12f * FMath::Sin(InCurrentTime * 4.5);
			const FLinearColor EdgeTint = (Player->CurrentAmbientTempC < 0.0f)
				? FLinearColor(0.20f, 0.58f, 1.0f, Pulse)
				: FLinearColor(1.0f, 0.32f, 0.15f, Pulse);
			ThermalEdgeBrush->TintColor = FSlateColor(EdgeTint);
			ThermalEdgeOverlay->SetVisibility(EVisibility::HitTestInvisible);
		}
		else
		{
			ThermalEdgeOverlay->SetVisibility(EVisibility::Collapsed);
		}

		// ---- 1. 顶部环月晨昏线进度条 + 月球日时钟 (00:00~24:00) + 黑夜逼近余量 ----
		const float RefX = Rover ? Rover->GetActorLocation().X : Player->GetActorLocation().X;
		const float Progress = Sub->GetLoopProgress(RefX);
		const float SignedDelta = Sub->GetWrappedSignedDeltaX(Player->GetActorLocation().X, Sub->TerminatorCenterX);
		const float SecToNight = Sub->GetRemainingSecondsBeforeNight(Player->GetActorLocation().X);
		FString BandHint;
		if (SignedDelta < -Sub->TerminatorSafeHalfWidthX)
		{
			BandHint = FString::Printf(TEXT("已落入黑夜 %.0fm · 快向右追!"), (-SignedDelta - Sub->TerminatorSafeHalfWidthX) / 100.0f);
		}
		else if (SignedDelta > Sub->TerminatorSafeHalfWidthX)
		{
			BandHint = FString::Printf(TEXT("冲进白昼区 %.0fm · 稍等晨昏线!"), (SignedDelta - Sub->TerminatorSafeHalfWidthX) / 100.0f);
		}
		else
		{
			BandHint = FString::Printf(TEXT("宜居带内 ✓ (原地距黑夜 %.0fs)"), FMath::Max(0.0f, SecToNight));
		}

		const FString SegName = MoonTravelText::GetSegmentDisplayName(Sub->GetSegmentAtX(RefX)).ToString();
		const FString MoonClock = Sub->GetMoonDayClockText();

		TopLoopText->SetText(FText::FromString(FString::Printf(
			TEXT("月球第%d日 %s | %s | 进度 %.0f%% | %s"),
			Sub->CurrentCycle, *MoonClock, *SegName, Progress * 100.0f, *BandHint)));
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
			const FString ThermalBandStr = Rover->HasThermalField()
				? FString::Printf(TEXT("已装 (%.1fm)"), Rover->GetThermalFieldRadius() / 100.0f)
				: TEXT("未安装 (回家升Lv.1解锁)");
			const FString FuelStatusStr = Rover->IsOutOfFuel()
				? TEXT("燃料耗尽! 锁死随线同速 50cm/s")
				: FString::Printf(TEXT("%.0f%% (油耗 %.1f/s%s)"),
					Rover->FuelPercent,
					Rover->CurrentFuelBurnRate,
					Rover->IsCarryingRabbitOutdoors() ? TEXT(" · 载女儿×1.45") : TEXT(""));

			RoverInfoText->SetText(FText::FromString(FString::Printf(
				TEXT("档位：%s | 车速：%.0f cm/s\n燃料：%s\n车载温度带：%s\n♪ 磁带 (%d/%d)：%s"),
				*MoonTravelText::GetDriveModeDisplayName(Rover->DriveMode).ToString(),
				Rover->GetCurrentSpeed(),
				*FuelStatusStr,
				*ThermalBandStr,
				Rover->CurrentTapeIndex + 1, Rover->UnlockedTapeCount,
				*Rover->GetCurrentTapeTitle().ToString())));

			RoverFuelBar->SetPercent(Rover->FuelPercent / FMath::Max(1.0f, Rover->MaxFuelPercent));
			RoverFuelBar->SetFillColorAndOpacity(Rover->IsOutOfFuel()
				? FLinearColor(0.95f, 0.25f, 0.22f)
				: FLinearColor(0.98f, 0.72f, 0.25f));

			// 无燃料被迫随线慢速跑圈，或在车内远离家园处于随线同速模式时，亮出醒目可点击【跳过这段时间】按钮！
			const bool bShowSkipBtn = !Sub->IsLocationAtHome(Rover->GetActorLocation())
				&& (Rover->IsOutOfFuel() || (Player->bInRover && Rover->DriveMode == EVehicleDriveMode::SyncTerminator));
			SkipLoopButtonBox->SetVisibility(bShowSkipBtn ? EVisibility::Visible : EVisibility::Collapsed);
		}

		// ---- 3. 右上角小月兔情感成长卡片（含心情值进度条与留家/随行状态）----
		if (Rabbit)
		{
			RabbitHeaderText->SetText(FText::FromString(FString::Printf(
				TEXT("%s  [%s]"),
				*Rabbit->RabbitName.ToString(),
				*MoonTravelText::GetGrowthStageDisplayName(Rabbit->GrowthStage).ToString())));

			if (Rabbit->GrowthStage == ERabbitGrowthStage::NotFound)
			{
				RabbitStatsText->SetText(FText::FromString(TEXT("线索：开着月球车从家园向右驶入【静海旧港】，路边废墟里传来微弱的长耳朵动静…")));
				RabbitMoodBar->SetVisibility(EVisibility::Collapsed);
			}
			else
			{
				RabbitMoodBar->SetVisibility(EVisibility::HitTestInvisible);
				RabbitMoodBar->SetPercent(Rabbit->MoodPercent / 100.0f);
				RabbitMoodBar->SetFillColorAndOpacity(Rabbit->MoodPercent < 50.0f
					? FLinearColor(0.55f, 0.65f, 0.96f)
					: FLinearColor(1.0f, 0.62f, 0.80f));

				const FString LocTag = Rabbit->bStayingAtHome
					? TEXT("独自留在家里看家（随外出时间掉心情）")
					: (Rabbit->bBlanketTucked ? TEXT("副驾盖暖毯安睡中") : (Rabbit->bIsSleepy ? TEXT("副驾打瞌睡(按C盖毯)") : (Rabbit->bStayingInRover ? TEXT("随车同行 · 油耗×1.45") : TEXT("穿着小宇航服伴行拾荒"))));
				RabbitStatsText->SetText(FText::FromString(FString::Printf(
					TEXT("心情：%.0f%%  |  身高：%.1f cm  |  亲密度：%d\n性格：%s  |  发饰：%s\n状态：%s"),
					Rabbit->MoodPercent,
					Rabbit->HeightCm,
					Rabbit->AffectionPoints,
					*MoonTravelText::GetPersonalityDisplayName(Rabbit->GetPersonalityBias()).ToString(),
					*MoonTravelText::GetAccessoryDisplayName(Rabbit->EquippedAccessory).ToString(),
					*LocTag)));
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

		// ---- 4. 左下角背包与 11 种永久设施蓝图 ----
		const FFacilityRecipe Recipe = MoonTravelText::GetFacilityRecipe(Player->SelectedFacilityType);
		InventoryAndBuildText->SetText(FText::FromString(FString::Printf(
			TEXT("【背包】合金:%d  遗物:%d  漂流物:%d  团子:%d  月见草:%d\n【路侧设施 (%d/11) [Tab切换 / F建造]】%s\n消耗：合金x%d 遗物x%d 漂流物x%d\n%s"),
			Player->Inventory.BasicAlloy,
			Player->Inventory.MoonCapitalRelic,
			Player->Inventory.GensokyoDrift,
			Player->Inventory.DangoCount,
			Player->Inventory.MoonHerbCount,
			static_cast<int32>(Player->SelectedFacilityType) + 1,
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

		if (!bAmbient && !Player->ContextInteractPrompt.IsEmpty())
		{
			ContextPromptText->SetText(Player->ContextInteractPrompt);
			ContextPromptBorder->SetVisibility(EVisibility::HitTestInvisible);
		}
		else
		{
			ContextPromptBorder->SetVisibility(EVisibility::Collapsed);
		}

		// ---- 6. 视野外月球车方向箭头 ----
		UpdateOffscreenRoverIndicator(PC, Player, Rover, Rabbit, AllottedGeometry);

		// ---- 7. 刷新模态交互面板可见性与内容 ----
		CampModalPanel->SetVisibility(Player->CurrentMenuMode == EMoonMenuMode::CampTreehole ? EVisibility::Visible : EVisibility::Collapsed);
		CabinModalPanel->SetVisibility(Player->CurrentMenuMode == EMoonMenuMode::CabinInteract ? EVisibility::Visible : EVisibility::Collapsed);
		ShopModalPanel->SetVisibility(Player->CurrentMenuMode == EMoonMenuMode::DangoShop ? EVisibility::Visible : EVisibility::Collapsed);
		JournalModalPanel->SetVisibility(Player->CurrentMenuMode == EMoonMenuMode::JournalAlbum ? EVisibility::Visible : EVisibility::Collapsed);
		DepartureModalPanel->SetVisibility(Player->CurrentMenuMode == EMoonMenuMode::DepartureChoice ? EVisibility::Visible : EVisibility::Collapsed);

		if (Player->CurrentMenuMode == EMoonMenuMode::DepartureChoice && Rabbit)
		{
			DepartureDescText->SetText(FText::FromString(FString::Printf(
				TEXT("%s正站在温暖的家园穹顶门口看着你准备发车（当前心情：%.0f%%）。\n在家门口随时按 [K] 也可以重新调整决定哦："),
				*Rabbit->RabbitName.ToString(), Rabbit->MoodPercent)));
		}

		if (Player->CurrentMenuMode == EMoonMenuMode::CampTreehole)
		{
			CampSubtitleText->SetText(FText::FromString(FString::Printf(
				TEXT("炉火暖融融的。当前记忆心情：【%s】 | 已解锁月光竹简故事：%d/5 | 背包月见草：%d  团子：%d"),
				*MoonTravelText::GetMoodDisplayName(Sub->LastRecordedMood).ToString(),
				Sub->BambooStoriesUnlocked,
				Player->Inventory.MoonHerbCount,
				Player->Inventory.DangoCount)));
		}
		else if (Player->CurrentMenuMode == EMoonMenuMode::CabinInteract && Rover && Rabbit)
		{
			CabinStatusText->SetText(FText::FromString(FString::Printf(
				TEXT("双层陆行舰剖面已展开 | 2F 舱室：暖木茶室%s%s\n当前舰桥涂鸦：【%s】 | 小月兔发饰：【%s】\n外挂挂件：晴天娃娃[%s] 迷你扫帚[%s] 雾之湖风铃[%s]"),
				Rover->bHasLivingTrailer ? TEXT(" + 女儿樱粉卧室") : TEXT(""),
				Rover->bHasGreenhouseTrailer ? TEXT(" + 月见草温室电台") : TEXT(""),
				*Rover->LatestWindowDoodle.ToString(),
				*MoonTravelText::GetAccessoryDisplayName(Rabbit->EquippedAccessory).ToString(),
				Rover->bHasTeruTeruCharm ? TEXT("已挂") : TEXT("未购"),
				Rover->bHasMiniBroomCharm ? TEXT("已挂") : TEXT("未购"),
				Rover->bHasWindChimeCharm ? TEXT("已挂") : TEXT("未购"))));
		}
		else if (Player->CurrentMenuMode == EMoonMenuMode::DangoShop)
		{
			ShopStockText->SetText(FText::FromString(FString::Printf(
				TEXT("铃瑚：“欢迎光临！用你沿途捡到的合金和幻想乡漂流物，就能换团子、女儿发饰和房车挂件哦~”\n当前背包：合金 x%d  |  月都遗物 x%d  |  幻想乡漂流物 x%d  |  团子 x%d"),
				Player->Inventory.BasicAlloy, Player->Inventory.MoonCapitalRelic, Player->Inventory.GensokyoDrift, Player->Inventory.DangoCount)));
		}
		else if (Player->CurrentMenuMode == EMoonMenuMode::JournalAlbum)
		{
			RefreshJournalDump(Sub, Player, Rabbit);
		}
	}

private:
	AMoonTravelCharacter* GetPlayerChar() const
	{
		return OwnerPC.IsValid() ? Cast<AMoonTravelCharacter>(OwnerPC->GetPawn()) : nullptr;
	}

	void RefreshJournalDump(UTerminatorSubsystem* Sub, AMoonTravelCharacter* Player, AMoonRabbitCompanion* Rabbit)
	{
		FString Dump;

		// 1. 车厢身高刻痕墙
		Dump += TEXT("══════════ 📏 车厢墙壁 · 小月兔身高刻痕 ══════════\n");
		if (Rabbit && Rabbit->HeightMarks.Num() > 0)
		{
			for (const FHeightMarkRecord& M : Rabbit->HeightMarks)
			{
				Dump += FString::Printf(TEXT("  • 第 %d 圈 | %.1f cm —— %s\n"), M.CycleNumber, M.HeightCm, *M.Remark.ToString());
			}
		}
		else
		{
			Dump += TEXT("  （尚未划下第一道身高刻痕，去静海旧港废墟迎接小月兔吧~）\n");
		}

		// 2. 拍立得照片墙
		Dump += TEXT("\n══════════ 📸 拍立得照片墙与女儿手写批注 ══════════\n");
		if (Player->PolaroidAlbum.Num() > 0)
		{
			for (int32 i = Player->PolaroidAlbum.Num() - 1; i >= 0; --i)
			{
				const FPolaroidRecord& P = Player->PolaroidAlbum[i];
				Dump += FString::Printf(TEXT("  [%d] 第%d圈 · %s %s\n      批注：%s\n"),
					i + 1, P.CycleNumber,
					*MoonTravelText::GetSegmentDisplayName(P.Segment).ToString(),
					P.bFromPhotoStand ? TEXT("★同机位成长合影架") : TEXT(""),
					*P.RabbitHandwrittenNote.ToString());
			}
		}
		else
		{
			Dump += TEXT("  （相册还是空的，随时按 [P] 或建造【同机位合影架】拍下回忆吧！）\n");
		}

		// 3. 环月旅行手账日记
		Dump += TEXT("\n══════════ 📓 环月手账日记 ══════════\n");
		for (const FJournalEntry& J : Sub->JournalEntries)
		{
			Dump += FString::Printf(TEXT("  • [第%d圈] %s\n    %s\n"), J.CycleNumber, *J.Title.ToString(), *J.Content.ToString());
		}

		// 4. 东方跨星球电波与便签归档
		Dump += TEXT("\n══════════ 📡 跨星球电波与东方友人来信归档 ══════════\n");
		if (Sub->RadioArchive.Num() > 0)
		{
			for (const FRadioArchiveEntry& R : Sub->RadioArchive)
			{
				Dump += FString::Printf(TEXT("  • [第%d圈] %s：%s\n"), R.CycleNumber, *R.Sender.ToString(), *R.Message.ToString());
			}
		}
		else
		{
			Dump += TEXT("  （建造【月兔波动中继天线】或驶向远方路段，就能收到铃仙、铃瑚清兰与秘封俱乐部的来信哦~）\n");
		}

		JournalDumpText->SetText(FText::FromString(Dump));
	}

	void UpdateOffscreenRoverIndicator(APlayerController* PC, AMoonTravelCharacter* Player, ALunarRover* Rover, AMoonRabbitCompanion* Rabbit, const FGeometry& Geo)
	{
		if (!Rover || Player->bInRover || Player->bAmbientCruiseMode)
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

		const FVector DeltaWorld = Rover->GetActorLocation() - Player->GetActorLocation();
		const float DistMeters = DeltaWorld.Size2D() / 100.0f;
		FVector2D Dir2D(DeltaWorld.X, DeltaWorld.Y);
		if (!Dir2D.Normalize()) Dir2D = FVector2D(1.0f, 0.0f);

		const FVector2D LocalSize = Geo.GetLocalSize();
		const FVector2D Center = LocalSize * 0.5f;
		const float HalfW = FMath::Max(100.0f, Center.X - 180.0f);
		const float HalfH = FMath::Max(80.0f, Center.Y - 120.0f);

		const float ScaleX = (FMath::Abs(Dir2D.X) > KINDA_SMALL_NUMBER) ? (HalfW / FMath::Abs(Dir2D.X)) : 1e6f;
		const float ScaleY = (FMath::Abs(Dir2D.Y) > KINDA_SMALL_NUMBER) ? (HalfH / FMath::Abs(Dir2D.Y)) : 1e6f;
		const float EdgeScale = FMath::Min(ScaleX, ScaleY);

		OffscreenIndicatorPos = Center + Dir2D * EdgeScale;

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
		OffscreenCalloutText->SetText(Rabbit
			? Rabbit->GetOffscreenCalloutText(DeltaWorld.Size2D(), Player->CurrentAmbientTempC)
			: FText::FromString(TEXT("按 [H] 呼唤车灯")));

		OffscreenArrowBorder->SetVisibility(EVisibility::HitTestInvisible);
	}

	TWeakObjectPtr<APlayerController> OwnerPC;
	TSharedPtr<FSlateColorBrush> PanelBrush;
	TSharedPtr<FSlateColorBrush> ModalBgBrush;
	TSharedPtr<FSlateColorBrush> CardBrush;
	TSharedPtr<FSlateColorBrush> WarmBubbleBrush;
	TSharedPtr<FSlateColorBrush> RadioBrush;
	TSharedPtr<FSlateColorBrush> ArrowBrush;
	TSharedPtr<FSlateColorBrush> PromptBrush;
	TSharedPtr<FSlateColorBrush> ThermalEdgeBrush;

	TSharedPtr<SBorder> ThermalEdgeOverlay;
	TSharedPtr<SBorder> TopBarContainer;
	TSharedPtr<SBorder> LeftTopContainer;
	TSharedPtr<SBorder> RightTopContainer;
	TSharedPtr<SBorder> LeftBottomContainer;
	TSharedPtr<SBorder> BottomKeybarContainer;
	TSharedPtr<SBorder> AmbientBarContainer;
	TSharedPtr<STextBlock> AmbientBarText;

	TSharedPtr<STextBlock> TopLoopText;
	TSharedPtr<SProgressBar> LoopProgressBar;
	TSharedPtr<SBorder> RadioBannerBox;
	TSharedPtr<STextBlock> RadioSenderText;
	TSharedPtr<STextBlock> RadioBodyText;
	float RadioTimer = 0.0f;

	TSharedPtr<STextBlock> TempHeaderText;
	TSharedPtr<SProgressBar> SuitComfortBar;
	TSharedPtr<STextBlock> RoverInfoText;
	TSharedPtr<SProgressBar> RoverFuelBar;
	TSharedPtr<SBox> SkipLoopButtonBox;

	TSharedPtr<STextBlock> RabbitHeaderText;
	TSharedPtr<STextBlock> RabbitStatsText;
	TSharedPtr<SProgressBar> RabbitMoodBar;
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

	TSharedPtr<SBorder> CampModalPanel;
	TSharedPtr<STextBlock> CampSubtitleText;

	TSharedPtr<SBorder> CabinModalPanel;
	TSharedPtr<STextBlock> CabinStatusText;

	TSharedPtr<SBorder> ShopModalPanel;
	TSharedPtr<STextBlock> ShopStockText;

	TSharedPtr<SBorder> JournalModalPanel;
	TSharedPtr<STextBlock> JournalDumpText;

	TSharedPtr<SBorder> TitleScreenPanel;
	TSharedPtr<SButton> ContinueGameButton;
	TSharedPtr<STextBlock> ContinueButtonText;
	TSharedPtr<STextBlock> SaveSummaryText;

	TSharedPtr<SBorder> DepartureModalPanel;
	TSharedPtr<STextBlock> DepartureDescText;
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
