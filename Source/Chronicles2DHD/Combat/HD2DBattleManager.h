#pragma once

#include "CoreMinimal.h"
#include "UObject/NoExportTypes.h"
#include "Core/HD2DTypes.h"
#include "HD2DBattleManager.generated.h"

class UHD2DGameInstance;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnHD2DBattleUpdated);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnHD2DBattleEnded, bool, bPlayerVictory);

/**
 * Turn-based HD-2D RPG combat engine featuring:
 * - Speed-sorted turn queue
 * - Weakness discovery & Shield Break (2x damage + stun)
 * - Boost Points (BP) accumulation (+1/turn, spend up to 3 BP to multiply hits or skill power)
 * - Skills, Items, Defend, Flee, and Enemy AI
 */
UCLASS(BlueprintType)
class CHRONICLES2DHD_API UHD2DBattleManager : public UObject
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "HD2D|Battle")
	void StartBattle(UHD2DGameInstance* InGameInstance, const TArray<FName>& EnemyIds);

	UFUNCTION(BlueprintCallable, Category = "HD2D|Battle")
	void AdjustBoostLevel(int32 Delta);

	UFUNCTION(BlueprintCallable, Category = "HD2D|Battle")
	bool ExecuteAttack(int32 TargetEnemyIndex);

	UFUNCTION(BlueprintCallable, Category = "HD2D|Battle")
	bool ExecuteSkill(int32 SkillIndex, int32 TargetIndex);

	UFUNCTION(BlueprintCallable, Category = "HD2D|Battle")
	bool ExecuteItem(FName ItemId, int32 TargetPartyIndex);

	UFUNCTION(BlueprintCallable, Category = "HD2D|Battle")
	bool ExecuteDefend();

	UFUNCTION(BlueprintCallable, Category = "HD2D|Battle")
	bool ExecuteFlee();

	UFUNCTION(BlueprintCallable, Category = "HD2D|Battle")
	void SelectTargetEnemy(int32 NewTargetIndex);

	UFUNCTION(BlueprintCallable, Category = "HD2D|Battle")
	bool IsBattleActive() const { return bIsBattleActive; }

	UFUNCTION(BlueprintCallable, Category = "HD2D|Battle")
	bool IsWaitingForPlayerInput() const { return bIsBattleActive && bWaitingForPlayerInput; }

	UFUNCTION(BlueprintCallable, Category = "HD2D|Battle")
	int32 GetActiveHeroIndex() const;

	UFUNCTION(BlueprintCallable, Category = "HD2D|Battle")
	int32 GetPendingBoostLevel() const { return PendingBoostLevel; }

	UFUNCTION(BlueprintCallable, Category = "HD2D|Battle")
	int32 GetSelectedEnemyIndex() const { return SelectedEnemyIndex; }

	const TArray<FHD2DCombatantData>& GetEnemies() const { return Enemies; }
	const TArray<FString>& GetBattleLog() const { return BattleLog; }
	TArray<FString> GetTurnOrderNames() const;

	static FString WeaponToShortLabel(EHD2DWeaponType Weapon);
	static FString ElementToShortLabel(EHD2DElementType Element);

public:
	UPROPERTY(BlueprintAssignable, Category = "HD2D|Battle")
	FOnHD2DBattleUpdated OnBattleUpdated;

	UPROPERTY(BlueprintAssignable, Category = "HD2D|Battle")
	FOnHD2DBattleEnded OnBattleEnded;

private:
	struct FTurnSlot
	{
		bool bIsEnemy = false;
		int32 Index = 0;
		int32 Speed = 10;
	};

	void BuildRoundTurnOrder();
	void AdvanceToNextTurn();
	void ExecuteEnemyTurn(int32 EnemyIndex);
	void ApplyDamageToEnemy(FHD2DCombatantData& Attacker, FHD2DCombatantData& Target, float Multiplier, int32 Hits, EHD2DWeaponType Weapon, EHD2DElementType Element, bool bMagical);
	void ApplyDamageToHero(FHD2DCombatantData& Attacker, FHD2DCombatantData& Target, float Multiplier, bool bMagical);
	bool CheckBattleEnd();
	void FinishBattle(bool bPlayerWon, bool bFled);
	void PushLog(const FString& Message);
	void EnsureValidSelectedEnemy();

	FHD2DCombatantData* GetCombatant(const FTurnSlot& Slot);

private:
	UPROPERTY()
	TObjectPtr<UHD2DGameInstance> GameInstance;

	UPROPERTY()
	TArray<FHD2DCombatantData> Enemies;

	TArray<FTurnSlot> TurnOrder;
	int32 CurrentTurnCursor = 0;
	int32 RoundNumber = 1;
	int32 PendingBoostLevel = 0;
	int32 SelectedEnemyIndex = 0;

	bool bIsBattleActive = false;
	bool bWaitingForPlayerInput = false;

	TArray<FString> BattleLog;
};
