#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "Core/HD2DTypes.h"

class AHD2DGameMode;
class UHD2DGameInstance;
class APlayerController;
class SHorizontalBox;
class SVerticalBox;
class STextBlock;

/**
 * Pure C++ Slate HUD for Chronicles 2DHD:
 * - Exploration banner, gold counter, party mini-status, and interaction prompt
 * - Medieval RPG dialogue window with speaker badge
 * - Full Break & Boost Turn-Based Battle UI (turn queue, enemy shield/weakness cards,
 *   party HP/SP/BP cards, attack/skill/item/defend/boost/flee controls, combat log)
 */
class CHRONICLES2DHD_API SHD2DOverlayWidget : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SHD2DOverlayWidget) {}
		SLATE_ARGUMENT(TWeakObjectPtr<AHD2DGameMode>, GameMode)
		SLATE_ARGUMENT(TWeakObjectPtr<UHD2DGameInstance>, GameInstance)
		SLATE_ARGUMENT(TWeakObjectPtr<APlayerController>, PlayerController)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override;

	void RefreshBattlePanels();

private:
	enum class EBattleSubMenu : uint8
	{
		Main,
		Skills,
		Items
	};

	EVisibility GetExplorationVisibility() const;
	EVisibility GetDialogueVisibility() const;
	EVisibility GetBattleVisibility() const;
	EVisibility GetPromptVisibility() const;

	FText GetAreaNameText() const;
	FText GetGoldText() const;
	FText GetInteractionPromptText() const;
	FText GetDialogueSpeakerText() const;
	FText GetDialogueBodyText() const;
	FText GetPartyMiniSummaryText() const;

	void RebuildTurnOrderBar();
	void RebuildEnemyCards();
	void RebuildPartyCards();
	void RebuildActionMenu();
	void RebuildBattleLog();

private:
	TWeakObjectPtr<AHD2DGameMode> GameMode;
	TWeakObjectPtr<UHD2DGameInstance> GameInstance;
	TWeakObjectPtr<APlayerController> PlayerController;

	TSharedPtr<SHorizontalBox> TurnOrderBox;
	TSharedPtr<SHorizontalBox> EnemyCardsBox;
	TSharedPtr<SVerticalBox> PartyCardsBox;
	TSharedPtr<SVerticalBox> ActionButtonsBox;
	TSharedPtr<SVerticalBox> BattleLogBox;

	EBattleSubMenu CurrentSubMenu = EBattleSubMenu::Main;
	bool bNeedsBattleRefresh = false;
};
