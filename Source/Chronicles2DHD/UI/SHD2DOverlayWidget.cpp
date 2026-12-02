#include "UI/SHD2DOverlayWidget.h"
#include "Core/HD2DGameMode.h"
#include "Core/HD2DGameInstance.h"
#include "Character/HD2DPlayerCharacter.h"
#include "Combat/HD2DBattleManager.h"
#include "GameFramework/PlayerController.h"
#include "Styling/CoreStyle.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Notifications/SProgressBar.h"

namespace HD2DUIStyle
{
	static const FLinearColor PanelBg(0.05f, 0.055f, 0.085f, 0.90f);
	static const FLinearColor PanelHighlightBg(0.11f, 0.10f, 0.16f, 0.95f);
	static const FLinearColor GoldBorder(0.84f, 0.68f, 0.32f, 1.0f);
	static const FLinearColor SoftCream(0.96f, 0.93f, 0.85f, 1.0f);
	static const FLinearColor MutedText(0.74f, 0.72f, 0.68f, 1.0f);
	static const FLinearColor HPColor(0.24f, 0.78f, 0.42f, 1.0f);
	static const FLinearColor SPColor(0.28f, 0.62f, 0.95f, 1.0f);
	static const FLinearColor EnemyHPColor(0.86f, 0.25f, 0.24f, 1.0f);
	static const FLinearColor BreakOrange(1.0f, 0.62f, 0.14f, 1.0f);
	static const FLinearColor BoostCyan(0.32f, 0.90f, 1.0f, 1.0f);
}

void SHD2DOverlayWidget::Construct(const FArguments& InArgs)
{
	GameMode = InArgs._GameMode;
	GameInstance = InArgs._GameInstance;
	PlayerController = InArgs._PlayerController;

	const FSlateBrush* WhiteBrush = FCoreStyle::Get().GetBrush("GenericWhiteBox");

	ChildSlot
	[
		SNew(SOverlay)

		// ================================================================
		// 1. EXPLORATION HUD LAYER
		// ================================================================
		+ SOverlay::Slot()
		.HAlign(HAlign_Fill)
		.VAlign(VAlign_Fill)
		[
			SNew(SOverlay)
			.Visibility(this, &SHD2DOverlayWidget::GetExplorationVisibility)

			// Top-left Area Banner & Gold
			+ SOverlay::Slot()
			.HAlign(HAlign_Left)
			.VAlign(VAlign_Top)
			.Padding(24.0f)
			[
				SNew(SBorder)
				.BorderImage(WhiteBrush)
				.BorderBackgroundColor(HD2DUIStyle::GoldBorder)
				.Padding(2.0f)
				[
					SNew(SBorder)
					.BorderImage(WhiteBrush)
					.BorderBackgroundColor(HD2DUIStyle::PanelBg)
					.Padding(FMargin(18.0f, 10.0f))
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(STextBlock)
							.Text(this, &SHD2DOverlayWidget::GetAreaNameText)
							.Font(FCoreStyle::GetDefaultFontStyle("Bold", 18))
							.ColorAndOpacity(HD2DUIStyle::GoldBorder)
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 4.0f, 0.0f, 0.0f)
						[
							SNew(STextBlock)
							.Text(this, &SHD2DOverlayWidget::GetGoldText)
							.Font(FCoreStyle::GetDefaultFontStyle("Regular", 12))
							.ColorAndOpacity(HD2DUIStyle::SoftCream)
						]
					]
				]
			]

			// Top-right Controls Hint
			+ SOverlay::Slot()
			.HAlign(HAlign_Right)
			.VAlign(VAlign_Top)
			.Padding(24.0f)
			[
				SNew(SBorder)
				.BorderImage(WhiteBrush)
				.BorderBackgroundColor(HD2DUIStyle::PanelBg)
				.Padding(FMargin(14.0f, 8.0f))
				[
					SNew(STextBlock)
					.Text(FText::FromString(TEXT("ZQSD/WASD: Marcher  |  Shift: Courir  |  E: Interagir  |  B: Test Combat")))
					.Font(FCoreStyle::GetDefaultFontStyle("Regular", 11))
					.ColorAndOpacity(HD2DUIStyle::MutedText)
				]
			]

			// Bottom-center Interaction Prompt
			+ SOverlay::Slot()
			.HAlign(HAlign_Center)
			.VAlign(VAlign_Bottom)
			.Padding(0.0f, 0.0f, 0.0f, 92.0f)
			[
				SNew(SBorder)
				.Visibility(this, &SHD2DOverlayWidget::GetPromptVisibility)
				.BorderImage(WhiteBrush)
				.BorderBackgroundColor(HD2DUIStyle::GoldBorder)
				.Padding(2.0f)
				[
					SNew(SBorder)
					.BorderImage(WhiteBrush)
					.BorderBackgroundColor(HD2DUIStyle::PanelBg)
					.Padding(FMargin(20.0f, 8.0f))
					[
						SNew(STextBlock)
						.Text(this, &SHD2DOverlayWidget::GetInteractionPromptText)
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 14))
						.ColorAndOpacity(HD2DUIStyle::SoftCream)
					]
				]
			]

			// Bottom-right Compact Party Status
			+ SOverlay::Slot()
			.HAlign(HAlign_Right)
			.VAlign(VAlign_Bottom)
			.Padding(24.0f)
			[
				SNew(SBorder)
				.BorderImage(WhiteBrush)
				.BorderBackgroundColor(HD2DUIStyle::GoldBorder)
				.Padding(1.5f)
				[
					SNew(SBorder)
					.BorderImage(WhiteBrush)
					.BorderBackgroundColor(HD2DUIStyle::PanelBg)
					.Padding(FMargin(14.0f, 10.0f))
					[
						SNew(STextBlock)
						.Text(this, &SHD2DOverlayWidget::GetPartyMiniSummaryText)
						.Font(FCoreStyle::GetDefaultFontStyle("Regular", 12))
						.ColorAndOpacity(HD2DUIStyle::SoftCream)
					]
				]
			]
		]

		// ================================================================
		// 2. DIALOGUE BOX LAYER
		// ================================================================
		+ SOverlay::Slot()
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Bottom)
		.Padding(FMargin(40.0f, 0.0f, 40.0f, 36.0f))
		[
			SNew(SBox)
			.Visibility(this, &SHD2DOverlayWidget::GetDialogueVisibility)
			.WidthOverride(860.0f)
			[
				SNew(SBorder)
				.BorderImage(WhiteBrush)
				.BorderBackgroundColor(HD2DUIStyle::GoldBorder)
				.Padding(2.5f)
				[
					SNew(SBorder)
					.BorderImage(WhiteBrush)
					.BorderBackgroundColor(HD2DUIStyle::PanelBg)
					.Padding(FMargin(24.0f, 18.0f))
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(STextBlock)
							.Text(this, &SHD2DOverlayWidget::GetDialogueSpeakerText)
							.Font(FCoreStyle::GetDefaultFontStyle("Bold", 17))
							.ColorAndOpacity(HD2DUIStyle::GoldBorder)
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 10.0f, 0.0f, 14.0f)
						[
							SNew(STextBlock)
							.Text(this, &SHD2DOverlayWidget::GetDialogueBodyText)
							.Font(FCoreStyle::GetDefaultFontStyle("Regular", 15))
							.ColorAndOpacity(HD2DUIStyle::SoftCream)
							.AutoWrapText(true)
						]
						+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)
						[
							SNew(STextBlock)
							.Text(FText::FromString(TEXT("[E / Entrée / Espace] Continuer >>")))
							.Font(FCoreStyle::GetDefaultFontStyle("Bold", 11))
							.ColorAndOpacity(HD2DUIStyle::MutedText)
						]
					]
				]
			]
		]

		// ================================================================
		// 3. BREAK & BOOST TURN-BASED BATTLE LAYER
		// ================================================================
		+ SOverlay::Slot()
		.HAlign(HAlign_Fill)
		.VAlign(VAlign_Fill)
		.Padding(22.0f)
		[
			SNew(SVerticalBox)
			.Visibility(this, &SHD2DOverlayWidget::GetBattleVisibility)

			// Top: Turn Order Strip
			+ SVerticalBox::Slot()
			.AutoHeight()
			.HAlign(HAlign_Center)
			.Padding(0.0f, 0.0f, 0.0f, 16.0f)
			[
				SNew(SBorder)
				.BorderImage(WhiteBrush)
				.BorderBackgroundColor(HD2DUIStyle::GoldBorder)
				.Padding(1.5f)
				[
					SNew(SBorder)
					.BorderImage(WhiteBrush)
					.BorderBackgroundColor(HD2DUIStyle::PanelBg)
					.Padding(FMargin(16.0f, 8.0f))
					[
						SAssignNew(TurnOrderBox, SHorizontalBox)
					]
				]
			]

			// Middle: Enemy Cards (left/center) & Party Cards (right)
			+ SVerticalBox::Slot()
			.FillHeight(1.0f)
			[
				SNew(SHorizontalBox)

				// Enemies Display
				+ SHorizontalBox::Slot()
				.FillWidth(0.65f)
				.VAlign(VAlign_Center)
				.HAlign(HAlign_Center)
				[
					SAssignNew(EnemyCardsBox, SHorizontalBox)
				]

				// Party Status Panel
				+ SHorizontalBox::Slot()
				.FillWidth(0.35f)
				.VAlign(VAlign_Center)
				.Padding(16.0f, 0.0f, 0.0f, 0.0f)
				[
					SAssignNew(PartyCardsBox, SVerticalBox)
				]
			]

			// Bottom: Command Panel (left) + Combat Log (right)
			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(0.0f, 16.0f, 0.0f, 0.0f)
			[
				SNew(SHorizontalBox)

				+ SHorizontalBox::Slot()
				.FillWidth(0.45f)
				.Padding(0.0f, 0.0f, 14.0f, 0.0f)
				[
					SNew(SBorder)
					.BorderImage(WhiteBrush)
					.BorderBackgroundColor(HD2DUIStyle::GoldBorder)
					.Padding(2.0f)
					[
						SNew(SBorder)
						.BorderImage(WhiteBrush)
						.BorderBackgroundColor(HD2DUIStyle::PanelBg)
						.Padding(12.0f)
						[
							SAssignNew(ActionButtonsBox, SVerticalBox)
						]
					]
				]

				+ SHorizontalBox::Slot()
				.FillWidth(0.55f)
				[
					SNew(SBorder)
					.BorderImage(WhiteBrush)
					.BorderBackgroundColor(HD2DUIStyle::GoldBorder)
					.Padding(2.0f)
					[
						SNew(SBorder)
						.BorderImage(WhiteBrush)
						.BorderBackgroundColor(HD2DUIStyle::PanelBg)
						.Padding(14.0f)
						[
							SAssignNew(BattleLogBox, SVerticalBox)
						]
					]
				]
			]
		]
	];

	RefreshBattlePanels();
}

void SHD2DOverlayWidget::Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime)
{
	SCompoundWidget::Tick(AllottedGeometry, InCurrentTime, InDeltaTime);

	if (bNeedsBattleRefresh)
	{
		bNeedsBattleRefresh = false;
		RebuildTurnOrderBar();
		RebuildEnemyCards();
		RebuildPartyCards();
		RebuildActionMenu();
		RebuildBattleLog();
	}
}

void SHD2DOverlayWidget::RefreshBattlePanels()
{
	bNeedsBattleRefresh = true;
}

EVisibility SHD2DOverlayWidget::GetExplorationVisibility() const
{
	return (GameMode.IsValid() && GameMode->GetGameModeState() == EHD2DGameStateMode::Exploration)
		? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed;
}

EVisibility SHD2DOverlayWidget::GetDialogueVisibility() const
{
	return (GameMode.IsValid() && GameMode->GetGameModeState() == EHD2DGameStateMode::Dialogue)
		? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed;
}

EVisibility SHD2DOverlayWidget::GetBattleVisibility() const
{
	return (GameMode.IsValid() && GameMode->GetGameModeState() == EHD2DGameStateMode::Battle)
		? EVisibility::Visible : EVisibility::Collapsed;
}

EVisibility SHD2DOverlayWidget::GetPromptVisibility() const
{
	return GetInteractionPromptText().IsEmpty() ? EVisibility::Collapsed : EVisibility::SelfHitTestInvisible;
}

FText SHD2DOverlayWidget::GetAreaNameText() const
{
	return GameInstance.IsValid() ? GameInstance->CurrentAreaName : FText::FromString(TEXT("Village de Valdor"));
}

FText SHD2DOverlayWidget::GetGoldText() const
{
	const int32 GoldVal = GameInstance.IsValid() ? GameInstance->Gold : 0;
	return FText::FromString(FString::Printf(TEXT("Or : %d G"), GoldVal));
}

FText SHD2DOverlayWidget::GetInteractionPromptText() const
{
	if (PlayerController.IsValid())
	{
		if (AHD2DPlayerCharacter* PlayerChar = Cast<AHD2DPlayerCharacter>(PlayerController->GetPawn()))
		{
			return PlayerChar->GetCurrentInteractionPrompt();
		}
	}
	return FText::GetEmpty();
}

FText SHD2DOverlayWidget::GetDialogueSpeakerText() const
{
	FHD2DDialogueLine Line;
	if (GameMode.IsValid() && GameMode->GetCurrentDialogueLine(Line))
	{
		return Line.SpeakerName;
	}
	return FText::GetEmpty();
}

FText SHD2DOverlayWidget::GetDialogueBodyText() const
{
	FHD2DDialogueLine Line;
	if (GameMode.IsValid() && GameMode->GetCurrentDialogueLine(Line))
	{
		return Line.Text;
	}
	return FText::GetEmpty();
}

FText SHD2DOverlayWidget::GetPartyMiniSummaryText() const
{
	if (!GameInstance.IsValid())
	{
		return FText::GetEmpty();
	}

	FString Summary;
	for (int32 i = 0; i < GameInstance->PartyMembers.Num(); ++i)
	{
		const FHD2DCombatantData& Hero = GameInstance->PartyMembers[i];
		Summary += FString::Printf(TEXT("%s (Niv.%d)  PV %d/%d  PM %d/%d"),
			*Hero.DisplayName.ToString(),
			Hero.Stats.Level,
			Hero.Stats.CurrentHP, Hero.Stats.MaxHP,
			Hero.Stats.CurrentSP, Hero.Stats.MaxSP);
		if (i + 1 < GameInstance->PartyMembers.Num())
		{
			Summary += TEXT("\n");
		}
	}
	return FText::FromString(Summary);
}

void SHD2DOverlayWidget::RebuildTurnOrderBar()
{
	if (!TurnOrderBox.IsValid())
	{
		return;
	}
	TurnOrderBox->ClearChildren();

	if (!GameMode.IsValid() || !GameMode->GetBattleManager())
	{
		return;
	}

	TurnOrderBox->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0.0f, 0.0f, 12.0f, 0.0f)
	[
		SNew(STextBlock)
		.Text(FText::FromString(TEXT("ORDRE DES TOURS :")))
		.Font(FCoreStyle::GetDefaultFontStyle("Bold", 11))
		.ColorAndOpacity(HD2DUIStyle::GoldBorder)
	];

	const TArray<FString> Names = GameMode->GetBattleManager()->GetTurnOrderNames();
	for (int32 i = 0; i < Names.Num(); ++i)
	{
		TurnOrderBox->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(6.0f, 0.0f)
		[
			SNew(STextBlock)
			.Text(FText::FromString(i == 0 ? (TEXT("> ") + Names[i] + TEXT(" <")) : Names[i]))
			.Font(FCoreStyle::GetDefaultFontStyle(i == 0 ? "Bold" : "Regular", 12))
			.ColorAndOpacity(i == 0 ? HD2DUIStyle::BoostCyan : HD2DUIStyle::SoftCream)
		];
	}
}

void SHD2DOverlayWidget::RebuildEnemyCards()
{
	if (!EnemyCardsBox.IsValid())
	{
		return;
	}
	EnemyCardsBox->ClearChildren();

	if (!GameMode.IsValid() || !GameMode->GetBattleManager())
	{
		return;
	}

	UHD2DBattleManager* BM = GameMode->GetBattleManager();
	const TArray<FHD2DCombatantData>& Enemies = BM->GetEnemies();
	const FSlateBrush* WhiteBrush = FCoreStyle::Get().GetBrush("GenericWhiteBox");

	for (int32 i = 0; i < Enemies.Num(); ++i)
	{
		const FHD2DCombatantData& Enemy = Enemies[i];
		const bool bSelected = (i == BM->GetSelectedEnemyIndex()) && Enemy.IsAlive();
		const float HPRatio = static_cast<float>(Enemy.Stats.CurrentHP) / FMath::Max(1, Enemy.Stats.MaxHP);

		// Build weakness display (revealed types vs ?)
		FString WeakStr = TEXT("Faiblesses : ");
		for (EHD2DWeaponType W : Enemy.WeaponWeaknesses)
		{
			WeakStr += Enemy.RevealedWeaponWeaknesses.Contains(W)
				? (TEXT("[") + UHD2DBattleManager::WeaponToShortLabel(W) + TEXT("] "))
				: TEXT("[?] ");
		}
		for (EHD2DElementType E : Enemy.ElementWeaknesses)
		{
			WeakStr += Enemy.RevealedElementWeaknesses.Contains(E)
				? (TEXT("[") + UHD2DBattleManager::ElementToShortLabel(E) + TEXT("] "))
				: TEXT("[?] ");
		}

		const FString ShieldText = Enemy.bIsBroken
			? TEXT("BRISÉ ! (Dégâts x2)")
			: FString::Printf(TEXT("Bouclier : %d / %d"), Enemy.CurrentShieldPoints, Enemy.MaxShieldPoints);

		EnemyCardsBox->AddSlot()
		.AutoWidth()
		.Padding(10.0f)
		[
			SNew(SButton)
			.OnClicked_Lambda([this, i]() -> FReply
			{
				if (GameMode.IsValid() && GameMode->GetBattleManager())
				{
					GameMode->GetBattleManager()->SelectTargetEnemy(i);
				}
				return FReply::Handled();
			})
			[
				SNew(SBox)
				.WidthOverride(230.0f)
				[
					SNew(SBorder)
					.BorderImage(WhiteBrush)
					.BorderBackgroundColor(bSelected ? HD2DUIStyle::BoostCyan : (Enemy.bIsBroken ? HD2DUIStyle::BreakOrange : HD2DUIStyle::GoldBorder))
					.Padding(bSelected ? 3.0f : 1.5f)
					[
						SNew(SBorder)
						.BorderImage(WhiteBrush)
						.BorderBackgroundColor(Enemy.IsAlive() ? HD2DUIStyle::PanelBg : FLinearColor(0.05f, 0.05f, 0.05f, 0.55f))
						.Padding(12.0f)
						[
							SNew(SVerticalBox)
							+ SVerticalBox::Slot().AutoHeight()
							[
								SNew(STextBlock)
								.Text(FText::FromString(FString::Printf(TEXT("%s%s"), bSelected ? TEXT("▶ ") : TEXT(""), *Enemy.DisplayName.ToString())))
								.Font(FCoreStyle::GetDefaultFontStyle("Bold", 14))
								.ColorAndOpacity(Enemy.IsAlive() ? HD2DUIStyle::SoftCream : HD2DUIStyle::MutedText)
							]
							+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 6.0f, 0.0f, 2.0f)
							[
								SNew(SBox).HeightOverride(10.0f)
								[
									SNew(SProgressBar)
									.Percent(HPRatio)
									.FillColorAndOpacity(HD2DUIStyle::EnemyHPColor)
								]
							]
							+ SVerticalBox::Slot().AutoHeight()
							[
								SNew(STextBlock)
								.Text(FText::FromString(FString::Printf(TEXT("PV : %d / %d"), Enemy.Stats.CurrentHP, Enemy.Stats.MaxHP)))
								.Font(FCoreStyle::GetDefaultFontStyle("Regular", 11))
								.ColorAndOpacity(HD2DUIStyle::SoftCream)
							]
							+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 6.0f, 0.0f, 2.0f)
							[
								SNew(STextBlock)
								.Text(FText::FromString(ShieldText))
								.Font(FCoreStyle::GetDefaultFontStyle("Bold", 12))
								.ColorAndOpacity(Enemy.bIsBroken ? HD2DUIStyle::BreakOrange : HD2DUIStyle::GoldBorder)
							]
							+ SVerticalBox::Slot().AutoHeight()
							[
								SNew(STextBlock)
								.Text(FText::FromString(WeakStr))
								.Font(FCoreStyle::GetDefaultFontStyle("Regular", 11))
								.ColorAndOpacity(HD2DUIStyle::MutedText)
								.AutoWrapText(true)
							]
						]
					]
				]
			]
		];
	}
}

void SHD2DOverlayWidget::RebuildPartyCards()
{
	if (!PartyCardsBox.IsValid())
	{
		return;
	}
	PartyCardsBox->ClearChildren();

	if (!GameInstance.IsValid() || !GameMode.IsValid() || !GameMode->GetBattleManager())
	{
		return;
	}

	UHD2DBattleManager* BM = GameMode->GetBattleManager();
	const int32 ActiveHeroIdx = BM->GetActiveHeroIndex();
	const FSlateBrush* WhiteBrush = FCoreStyle::Get().GetBrush("GenericWhiteBox");

	for (int32 i = 0; i < GameInstance->PartyMembers.Num(); ++i)
	{
		const FHD2DCombatantData& Hero = GameInstance->PartyMembers[i];
		const bool bActive = (i == ActiveHeroIdx);
		const float HPRatio = static_cast<float>(Hero.Stats.CurrentHP) / FMath::Max(1, Hero.Stats.MaxHP);
		const float SPRatio = static_cast<float>(Hero.Stats.CurrentSP) / FMath::Max(1, Hero.Stats.MaxSP);

		FString BPGems;
		for (int32 b = 0; b < Hero.MaxBoostPoints; ++b)
		{
			BPGems += (b < Hero.BoostPoints) ? TEXT("◆ ") : TEXT("◇ ");
		}

		PartyCardsBox->AddSlot()
		.AutoHeight()
		.Padding(0.0f, 5.0f)
		[
			SNew(SBorder)
			.BorderImage(WhiteBrush)
			.BorderBackgroundColor(bActive ? HD2DUIStyle::BoostCyan : HD2DUIStyle::GoldBorder)
			.Padding(bActive ? 2.5f : 1.0f)
			[
				SNew(SBorder)
				.BorderImage(WhiteBrush)
				.BorderBackgroundColor(bActive ? HD2DUIStyle::PanelHighlightBg : HD2DUIStyle::PanelBg)
				.Padding(10.0f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(STextBlock)
						.Text(FText::FromString(FString::Printf(TEXT("%s — %s  (Niv.%d)"), *Hero.DisplayName.ToString(), *Hero.RoleTitle.ToString(), Hero.Stats.Level)))
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 13))
						.ColorAndOpacity(bActive ? HD2DUIStyle::BoostCyan : HD2DUIStyle::GoldBorder)
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 4.0f, 0.0f, 2.0f)
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(0.5f).Padding(0.0f, 0.0f, 6.0f, 0.0f)
						[
							SNew(SVerticalBox)
							+ SVerticalBox::Slot().AutoHeight()
							[
								SNew(STextBlock)
								.Text(FText::FromString(FString::Printf(TEXT("PV %d/%d"), Hero.Stats.CurrentHP, Hero.Stats.MaxHP)))
								.Font(FCoreStyle::GetDefaultFontStyle("Regular", 11))
								.ColorAndOpacity(HD2DUIStyle::SoftCream)
							]
							+ SVerticalBox::Slot().AutoHeight()
							[
								SNew(SBox).HeightOverride(7.0f)
								[
									SNew(SProgressBar).Percent(HPRatio).FillColorAndOpacity(HD2DUIStyle::HPColor)
								]
							]
						]
						+ SHorizontalBox::Slot().FillWidth(0.5f)
						[
							SNew(SVerticalBox)
							+ SVerticalBox::Slot().AutoHeight()
							[
								SNew(STextBlock)
								.Text(FText::FromString(FString::Printf(TEXT("PM %d/%d"), Hero.Stats.CurrentSP, Hero.Stats.MaxSP)))
								.Font(FCoreStyle::GetDefaultFontStyle("Regular", 11))
								.ColorAndOpacity(HD2DUIStyle::SoftCream)
							]
							+ SVerticalBox::Slot().AutoHeight()
							[
								SNew(SBox).HeightOverride(7.0f)
								[
									SNew(SProgressBar).Percent(SPRatio).FillColorAndOpacity(HD2DUIStyle::SPColor)
								]
							]
						]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 4.0f, 0.0f, 0.0f)
					[
						SNew(STextBlock)
						.Text(FText::FromString(FString::Printf(TEXT("BP : %s%s"), *BPGems, (bActive && BM->GetPendingBoostLevel() > 0) ? *FString::Printf(TEXT("  [BOOST +%d ACTIF]"), BM->GetPendingBoostLevel()) : TEXT(""))))
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 11))
						.ColorAndOpacity(HD2DUIStyle::BoostCyan)
					]
				]
			]
		];
	}
}

void SHD2DOverlayWidget::RebuildActionMenu()
{
	if (!ActionButtonsBox.IsValid())
	{
		return;
	}
	ActionButtonsBox->ClearChildren();

	if (!GameInstance.IsValid() || !GameMode.IsValid() || !GameMode->GetBattleManager())
	{
		return;
	}

	UHD2DBattleManager* BM = GameMode->GetBattleManager();
	const int32 ActiveHeroIdx = BM->GetActiveHeroIndex();
	if (!BM->IsWaitingForPlayerInput() || !GameInstance->PartyMembers.IsValidIndex(ActiveHeroIdx))
	{
		ActionButtonsBox->AddSlot().AutoHeight()
		[
			SNew(STextBlock)
			.Text(FText::FromString(TEXT("Tour en cours...")))
			.Font(FCoreStyle::GetDefaultFontStyle("Regular", 13))
			.ColorAndOpacity(HD2DUIStyle::MutedText)
		];
		return;
	}

	const FHD2DCombatantData& Hero = GameInstance->PartyMembers[ActiveHeroIdx];

	// Header + Boost +/- bar
	ActionButtonsBox->AddSlot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 8.0f)
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
		[
			SNew(STextBlock)
			.Text(FText::FromString(FString::Printf(TEXT("Tour de %s  (Boost : +%d)"), *Hero.DisplayName.ToString(), BM->GetPendingBoostLevel())))
			.Font(FCoreStyle::GetDefaultFontStyle("Bold", 14))
			.ColorAndOpacity(HD2DUIStyle::GoldBorder)
		]
		+ SHorizontalBox::Slot().AutoWidth().Padding(4.0f, 0.0f)
		[
			SNew(SButton)
			.OnClicked_Lambda([this]() -> FReply
			{
				if (GameMode.IsValid() && GameMode->GetBattleManager())
				{
					GameMode->GetBattleManager()->AdjustBoostLevel(1);
				}
				return FReply::Handled();
			})
			[
				SNew(STextBlock).Text(FText::FromString(TEXT("Boost + [R]"))).Font(FCoreStyle::GetDefaultFontStyle("Bold", 11))
			]
		]
		+ SHorizontalBox::Slot().AutoWidth().Padding(4.0f, 0.0f)
		[
			SNew(SButton)
			.OnClicked_Lambda([this]() -> FReply
			{
				if (GameMode.IsValid() && GameMode->GetBattleManager())
				{
					GameMode->GetBattleManager()->AdjustBoostLevel(-1);
				}
				return FReply::Handled();
			})
			[
				SNew(STextBlock).Text(FText::FromString(TEXT("Boost - [F]"))).Font(FCoreStyle::GetDefaultFontStyle("Bold", 11))
			]
		]
	];

	if (CurrentSubMenu == EBattleSubMenu::Main)
	{
		auto AddActionButton = [this](const FString& Label, TFunction<void()> Callback)
		{
			ActionButtonsBox->AddSlot().AutoHeight().Padding(0.0f, 2.0f)
			[
				SNew(SButton)
				.OnClicked_Lambda([Callback]() -> FReply
				{
					Callback();
					return FReply::Handled();
				})
				[
					SNew(STextBlock)
					.Text(FText::FromString(Label))
					.Font(FCoreStyle::GetDefaultFontStyle("Bold", 12))
				]
			];
		};

		AddActionButton(FString::Printf(TEXT("Attaquer (%s)"), *UHD2DBattleManager::WeaponToShortLabel(Hero.DefaultWeapon)), [this]()
		{
			if (GameMode.IsValid() && GameMode->GetBattleManager())
			{
				GameMode->GetBattleManager()->ExecuteAttack(GameMode->GetBattleManager()->GetSelectedEnemyIndex());
			}
		});

		AddActionButton(TEXT("Compétences >>"), [this]()
		{
			CurrentSubMenu = EBattleSubMenu::Skills;
			RefreshBattlePanels();
		});

		AddActionButton(TEXT("Objets >>"), [this]()
		{
			CurrentSubMenu = EBattleSubMenu::Items;
			RefreshBattlePanels();
		});

		AddActionButton(TEXT("Défendre (-50% dégâts)"), [this]()
		{
			if (GameMode.IsValid() && GameMode->GetBattleManager())
			{
				GameMode->GetBattleManager()->ExecuteDefend();
			}
		});

		AddActionButton(TEXT("Fuir"), [this]()
		{
			if (GameMode.IsValid() && GameMode->GetBattleManager())
			{
				GameMode->GetBattleManager()->ExecuteFlee();
			}
		});
	}
	else if (CurrentSubMenu == EBattleSubMenu::Skills)
	{
		for (int32 s = 0; s < Hero.Skills.Num(); ++s)
		{
			const FHD2DSkillData& Skill = Hero.Skills[s];
			const FString Label = FString::Printf(TEXT("%s (%d PM) — %s"), *Skill.DisplayName.ToString(), Skill.SPCost, *Skill.Description.ToString());
			ActionButtonsBox->AddSlot().AutoHeight().Padding(0.0f, 2.0f)
			[
				SNew(SButton)
				.OnClicked_Lambda([this, s]() -> FReply
				{
					if (GameMode.IsValid() && GameMode->GetBattleManager())
					{
						CurrentSubMenu = EBattleSubMenu::Main;
						GameMode->GetBattleManager()->ExecuteSkill(s, GameMode->GetBattleManager()->GetSelectedEnemyIndex());
					}
					return FReply::Handled();
				})
				[
					SNew(STextBlock)
					.Text(FText::FromString(Label))
					.Font(FCoreStyle::GetDefaultFontStyle("Regular", 11))
				]
			];
		}

		ActionButtonsBox->AddSlot().AutoHeight().Padding(0.0f, 4.0f, 0.0f, 0.0f)
		[
			SNew(SButton)
			.OnClicked_Lambda([this]() -> FReply
			{
				CurrentSubMenu = EBattleSubMenu::Main;
				RefreshBattlePanels();
				return FReply::Handled();
			})
			[
				SNew(STextBlock).Text(FText::FromString(TEXT("<< Retour"))).Font(FCoreStyle::GetDefaultFontStyle("Bold", 11))
			]
		];
	}
	else if (CurrentSubMenu == EBattleSubMenu::Items)
	{
		for (const FHD2DItemData& Item : GameInstance->Inventory)
		{
			const FName ItemId = Item.ItemId;
			const FString Label = FString::Printf(TEXT("%s x%d — %s"), *Item.DisplayName.ToString(), Item.Quantity, *Item.Description.ToString());
			ActionButtonsBox->AddSlot().AutoHeight().Padding(0.0f, 2.0f)
			[
				SNew(SButton)
				.OnClicked_Lambda([this, ItemId]() -> FReply
				{
					if (GameMode.IsValid() && GameMode->GetBattleManager())
					{
						CurrentSubMenu = EBattleSubMenu::Main;
						GameMode->GetBattleManager()->ExecuteItem(ItemId, INDEX_NONE);
					}
					return FReply::Handled();
				})
				[
					SNew(STextBlock)
					.Text(FText::FromString(Label))
					.Font(FCoreStyle::GetDefaultFontStyle("Regular", 11))
				]
			];
		}

		ActionButtonsBox->AddSlot().AutoHeight().Padding(0.0f, 4.0f, 0.0f, 0.0f)
		[
			SNew(SButton)
			.OnClicked_Lambda([this]() -> FReply
			{
				CurrentSubMenu = EBattleSubMenu::Main;
				RefreshBattlePanels();
				return FReply::Handled();
			})
			[
				SNew(STextBlock).Text(FText::FromString(TEXT("<< Retour"))).Font(FCoreStyle::GetDefaultFontStyle("Bold", 11))
			]
		];
	}
}

void SHD2DOverlayWidget::RebuildBattleLog()
{
	if (!BattleLogBox.IsValid())
	{
		return;
	}
	BattleLogBox->ClearChildren();

	BattleLogBox->AddSlot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 6.0f)
	[
		SNew(STextBlock)
		.Text(FText::FromString(TEXT("JOURNAL DE COMBAT")))
		.Font(FCoreStyle::GetDefaultFontStyle("Bold", 12))
		.ColorAndOpacity(HD2DUIStyle::GoldBorder)
	];

	if (!GameMode.IsValid() || !GameMode->GetBattleManager())
	{
		return;
	}

	for (const FString& Entry : GameMode->GetBattleManager()->GetBattleLog())
	{
		BattleLogBox->AddSlot().AutoHeight().Padding(0.0f, 2.0f)
		[
			SNew(STextBlock)
			.Text(FText::FromString(Entry))
			.Font(FCoreStyle::GetDefaultFontStyle("Regular", 12))
			.ColorAndOpacity(Entry.Contains(TEXT("BREAK")) ? HD2DUIStyle::BreakOrange : HD2DUIStyle::SoftCream)
			.AutoWrapText(true)
		];
	}
}
