#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "Core/HD2DTypes.h"
#include "HD2DHUD.generated.h"

class SHD2DOverlayWidget;
class SWidget;

UCLASS()
class CHRONICLES2DHD_API AHD2DHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void HandleModeChanged(EHD2DGameStateMode NewMode);

	UFUNCTION()
	void HandleBattleUpdated();

private:
	TSharedPtr<SHD2DOverlayWidget> OverlayWidget;
	TSharedPtr<SWidget> ViewportWidgetContainer;
};
