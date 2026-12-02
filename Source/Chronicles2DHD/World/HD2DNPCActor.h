#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/HD2DTypes.h"
#include "World/HD2DInteractableInterface.h"
#include "HD2DNPCActor.generated.h"

class UCapsuleComponent;
class UHD2DSpriteBillboardComponent;
class UPaperFlipbook;

UCLASS()
class CHRONICLES2DHD_API AHD2DNPCActor : public AActor, public IHD2DInteractableInterface
{
	GENERATED_BODY()

public:
	AHD2DNPCActor();

	virtual FText GetInteractionPrompt_Implementation() const override;
	virtual void OnInteract_Implementation(AActor* Interactor) override;

public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "HD2D|NPC")
	TObjectPtr<UCapsuleComponent> CollisionCapsule;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "HD2D|NPC")
	TObjectPtr<UHD2DSpriteBillboardComponent> SpriteComponent;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HD2D|NPC")
	FText NPCName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HD2D|NPC")
	TArray<FHD2DDialogueLine> DialogueLines;

	/** If true, speaking to this NPC restores all HP and SP for the party (Innkeeper / Cleric Shrine) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HD2D|NPC")
	bool bHealsPartyOnTalk = false;

	/** Optional enemy formation triggered after the dialogue finishes (e.g. Ruins Boss) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HD2D|NPC")
	TArray<FName> TriggerBattleEnemyIds;
};
