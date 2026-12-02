#include "World/HD2DChestActor.h"
#include "Visuals/HD2DSpriteBillboardComponent.h"
#include "Core/HD2DGameInstance.h"
#include "Core/HD2DGameMode.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "PaperFlipbook.h"
#include "Kismet/GameplayStatics.h"

AHD2DChestActor::AHD2DChestActor()
{
	PrimaryActorTick.bCanEverTick = false;

	CollisionBox = CreateDefaultSubobject<UBoxComponent>(TEXT("CollisionBox"));
	CollisionBox->InitBoxExtent(FVector(38.0f, 38.0f, 34.0f));
	CollisionBox->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	SetRootComponent(CollisionBox);

	SpriteComponent = CreateDefaultSubobject<UHD2DSpriteBillboardComponent>(TEXT("SpriteComponent"));
	SpriteComponent->SetupAttachment(CollisionBox);
	SpriteComponent->SetRelativeScale3D(FVector(2.8f, 2.8f, 2.8f));

	TreasureGlowLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("TreasureGlowLight"));
	TreasureGlowLight->SetupAttachment(CollisionBox);
	TreasureGlowLight->SetRelativeLocation(FVector(0.0f, 0.0f, 45.0f));
	TreasureGlowLight->SetLightColor(FLinearColor(1.0f, 0.82f, 0.35f, 1.0f));
	TreasureGlowLight->SetIntensity(2200.0f);
	TreasureGlowLight->SetAttenuationRadius(260.0f);
	TreasureGlowLight->SetCastShadows(false);

	ItemReward.ItemId = FName(TEXT("HerbPotion"));
	ItemReward.DisplayName = FText::FromString(TEXT("Onguent d'Émeraude"));
	ItemReward.Description = FText::FromString(TEXT("Restaure 85 PV à un allié."));
	ItemReward.HealHP = 85;
	ItemReward.Quantity = 2;
}

void AHD2DChestActor::BeginPlay()
{
	Super::BeginPlay();

	if (UHD2DGameInstance* GI = Cast<UHD2DGameInstance>(GetGameInstance()))
	{
		bIsOpened = GI->IsChestOpened(ChestId);
	}
	RefreshVisualState();
}

FText AHD2DChestActor::GetInteractionPrompt_Implementation() const
{
	if (bIsOpened)
	{
		return FText::FromString(TEXT("Coffre déjà ouvert"));
	}
	return FText::FromString(TEXT("[E] Ouvrir le coffre"));
}

void AHD2DChestActor::OnInteract_Implementation(AActor* Interactor)
{
	if (bIsOpened)
	{
		return;
	}

	bIsOpened = true;
	RefreshVisualState();

	if (SpriteComponent)
	{
		SpriteComponent->TriggerBounce(16.0f, 0.32f);
	}

	if (UHD2DGameInstance* GI = Cast<UHD2DGameInstance>(GetGameInstance()))
	{
		GI->MarkChestOpened(ChestId);
		GI->Gold += GoldReward;
		if (ItemReward.ItemId != NAME_None && ItemReward.Quantity > 0)
		{
			GI->AddItem(ItemReward);
		}
	}

	if (AHD2DGameMode* GM = Cast<AHD2DGameMode>(UGameplayStatics::GetGameMode(this)))
	{
		FString RewardMsg = FString::Printf(TEXT("Vous ouvrez le coffre ! Obtenu : %d pièces d'or"), GoldReward);
		if (ItemReward.ItemId != NAME_None && ItemReward.Quantity > 0)
		{
			RewardMsg += FString::Printf(TEXT(" et %dx %s !"), ItemReward.Quantity, *ItemReward.DisplayName.ToString());
		}
		else
		{
			RewardMsg += TEXT(" !");
		}

		FHD2DDialogueLine Line;
		Line.SpeakerName = FText::FromString(TEXT("Trésor"));
		Line.Text = FText::FromString(RewardMsg);
		GM->StartDialogue({ Line }, {});
	}
}

void AHD2DChestActor::RefreshVisualState()
{
	if (SpriteComponent)
	{
		if (bIsOpened && OpenedFlipbook)
		{
			SpriteComponent->SetFlipbook(OpenedFlipbook);
		}
		else if (!bIsOpened && ClosedFlipbook)
		{
			SpriteComponent->SetFlipbook(ClosedFlipbook);
		}
	}

	if (TreasureGlowLight)
	{
		TreasureGlowLight->SetVisibility(!bIsOpened);
	}
}
