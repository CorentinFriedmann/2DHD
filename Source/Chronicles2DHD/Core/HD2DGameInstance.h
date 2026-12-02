#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "Core/HD2DTypes.h"
#include "HD2DGameInstance.generated.h"

UCLASS()
class CHRONICLES2DHD_API UHD2DGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	virtual void Init() override;

	UFUNCTION(BlueprintCallable, Category = "HD2D|Party")
	void InitializeDefaultParty();

	UFUNCTION(BlueprintCallable, Category = "HD2D|Party")
	void HealPartyFull();

	UFUNCTION(BlueprintCallable, Category = "HD2D|Party")
	void GrantPartyRewards(int32 TotalXP, int32 TotalGold, TArray<FString>& OutLevelUpMessages);

	UFUNCTION(BlueprintCallable, Category = "HD2D|Inventory")
	void AddItem(const FHD2DItemData& ItemToAdd);

	UFUNCTION(BlueprintCallable, Category = "HD2D|Inventory")
	bool ConsumeItem(FName ItemId, FHD2DItemData& OutConsumedItem);

	UFUNCTION(BlueprintCallable, Category = "HD2D|World")
	bool IsChestOpened(FName ChestId) const;

	UFUNCTION(BlueprintCallable, Category = "HD2D|World")
	void MarkChestOpened(FName ChestId);

	UFUNCTION(BlueprintCallable, Category = "HD2D|Enemies")
	FHD2DCombatantData CreateEnemyFromTemplate(FName EnemyId, int32 SuffixNumber = 0) const;

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HD2D|Party")
	TArray<FHD2DCombatantData> PartyMembers;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HD2D|Inventory")
	TArray<FHD2DItemData> Inventory;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HD2D|Inventory")
	int32 Gold = 150;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HD2D|World")
	TSet<FName> OpenedChests;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HD2D|World")
	TSet<FName> StoryFlags;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HD2D|World")
	FText CurrentAreaName;
};
