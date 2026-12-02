#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Core/HD2DTypes.h"
#include "HD2DGameMode.generated.h"

class UHD2DBattleManager;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnHD2DModeChanged, EHD2DGameStateMode, NewMode);

UCLASS()
class CHRONICLES2DHD_API AHD2DGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AHD2DGameMode();

	virtual void PostInitializeComponents() override;
	virtual void BeginPlay() override;

	UFUNCTION(BlueprintCallable, Category = "HD2D|Flow")
	EHD2DGameStateMode GetGameModeState() const { return CurrentMode; }

	UFUNCTION(BlueprintCallable, Category = "HD2D|Dialogue")
	void StartDialogue(const TArray<FHD2DDialogueLine>& Lines, const TArray<FName>& OptionalPostDialogueBattle);

	UFUNCTION(BlueprintCallable, Category = "HD2D|Dialogue")
	void AdvanceDialogue();

	UFUNCTION(BlueprintCallable, Category = "HD2D|Dialogue")
	bool GetCurrentDialogueLine(FHD2DDialogueLine& OutLine) const;

	UFUNCTION(BlueprintCallable, Category = "HD2D|Battle")
	void StartBattle(const TArray<FName>& EnemyIds);

	UFUNCTION(BlueprintCallable, Category = "HD2D|Battle")
	UHD2DBattleManager* GetBattleManager() const { return BattleManager; }

public:
	UPROPERTY(BlueprintAssignable, Category = "HD2D|Flow")
	FOnHD2DModeChanged OnModeChanged;

private:
	void SetGameModeState(EHD2DGameStateMode NewMode);

	UFUNCTION()
	void HandleBattleEnded(bool bPlayerVictory);

private:
	UPROPERTY()
	TObjectPtr<UHD2DBattleManager> BattleManager;

	EHD2DGameStateMode CurrentMode = EHD2DGameStateMode::Exploration;

	TArray<FHD2DDialogueLine> ActiveDialogueLines;
	int32 CurrentDialogueIndex = 0;
	TArray<FName> PendingBattleEnemiesAfterDialogue;
};
