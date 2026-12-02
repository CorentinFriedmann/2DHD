#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/HD2DTypes.h"
#include "World/HD2DInteractableInterface.h"
#include "HD2DChestActor.generated.h"

class UBoxComponent;
class UHD2DSpriteBillboardComponent;
class UPointLightComponent;
class UPaperFlipbook;

UCLASS()
class CHRONICLES2DHD_API AHD2DChestActor : public AActor, public IHD2DInteractableInterface
{
	GENERATED_BODY()

public:
	AHD2DChestActor();

	virtual void BeginPlay() override;

	virtual FText GetInteractionPrompt_Implementation() const override;
	virtual void OnInteract_Implementation(AActor* Interactor) override;

public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "HD2D|Chest")
	TObjectPtr<UBoxComponent> CollisionBox;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "HD2D|Chest")
	TObjectPtr<UHD2DSpriteBillboardComponent> SpriteComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "HD2D|Chest")
	TObjectPtr<UPointLightComponent> TreasureGlowLight;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HD2D|Chest")
	FName ChestId = FName(TEXT("Chest_Village_01"));

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HD2D|Chest")
	int32 GoldReward = 120;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HD2D|Chest")
	FHD2DItemData ItemReward;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HD2D|Chest")
	TObjectPtr<UPaperFlipbook> ClosedFlipbook;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HD2D|Chest")
	TObjectPtr<UPaperFlipbook> OpenedFlipbook;

private:
	bool bIsOpened = false;

	void RefreshVisualState();
};
