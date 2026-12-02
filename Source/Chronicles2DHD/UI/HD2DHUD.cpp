#include "UI/HD2DHUD.h"
#include "UI/SHD2DOverlayWidget.h"
#include "Core/HD2DGameMode.h"
#include "Core/HD2DGameInstance.h"
#include "Combat/HD2DBattleManager.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Kismet/GameplayStatics.h"
#include "Widgets/SWeakWidget.h"

void AHD2DHUD::BeginPlay()
{
	Super::BeginPlay();

	AHD2DGameMode* GM = Cast<AHD2DGameMode>(UGameplayStatics::GetGameMode(this));
	UHD2DGameInstance* GI = Cast<UHD2DGameInstance>(GetGameInstance());

	if (GEngine && GEngine->GameViewport)
	{
		SAssignNew(OverlayWidget, SHD2DOverlayWidget)
			.GameMode(GM)
			.GameInstance(GI)
			.PlayerController(GetOwningPlayerController());

		ViewportWidgetContainer = SNew(SWeakWidget).PossiblyNullContent(OverlayWidget.ToSharedRef());
		GEngine->GameViewport->AddViewportWidgetContent(ViewportWidgetContainer.ToSharedRef(), 10);
	}

	if (GM)
	{
		GM->OnModeChanged.AddDynamic(this, &AHD2DHUD::HandleModeChanged);
		if (UHD2DBattleManager* BM = GM->GetBattleManager())
		{
			BM->OnBattleUpdated.AddDynamic(this, &AHD2DHUD::HandleBattleUpdated);
		}
	}
}

void AHD2DHUD::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (GEngine && GEngine->GameViewport && ViewportWidgetContainer.IsValid())
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(ViewportWidgetContainer.ToSharedRef());
	}
	ViewportWidgetContainer.Reset();
	OverlayWidget.Reset();

	Super::EndPlay(EndPlayReason);
}

void AHD2DHUD::HandleModeChanged(EHD2DGameStateMode NewMode)
{
	if (OverlayWidget.IsValid())
	{
		OverlayWidget->RefreshBattlePanels();
	}
}

void AHD2DHUD::HandleBattleUpdated()
{
	if (OverlayWidget.IsValid())
	{
		OverlayWidget->RefreshBattlePanels();
	}
}
