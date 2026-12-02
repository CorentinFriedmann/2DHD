#include "World/HD2DNPCActor.h"
#include "Visuals/HD2DSpriteBillboardComponent.h"
#include "Core/HD2DGameMode.h"
#include "Core/HD2DGameInstance.h"
#include "Components/CapsuleComponent.h"
#include "Kismet/GameplayStatics.h"

AHD2DNPCActor::AHD2DNPCActor()
{
	PrimaryActorTick.bCanEverTick = false;

	CollisionCapsule = CreateDefaultSubobject<UCapsuleComponent>(TEXT("CollisionCapsule"));
	CollisionCapsule->InitCapsuleSize(34.0f, 64.0f);
	CollisionCapsule->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	SetRootComponent(CollisionCapsule);

	SpriteComponent = CreateDefaultSubobject<UHD2DSpriteBillboardComponent>(TEXT("SpriteComponent"));
	SpriteComponent->SetupAttachment(CollisionCapsule);
	SpriteComponent->SetRelativeLocation(FVector(0.0f, 0.0f, -12.0f));
	SpriteComponent->SetRelativeScale3D(FVector(2.8f, 2.8f, 2.8f));

	NPCName = FText::FromString(TEXT("Ancien de Valdor"));
}

FText AHD2DNPCActor::GetInteractionPrompt_Implementation() const
{
	return FText::FromString(FString::Printf(TEXT("[E] Parler à %s"), *NPCName.ToString()));
}

void AHD2DNPCActor::OnInteract_Implementation(AActor* Interactor)
{
	if (SpriteComponent)
	{
		SpriteComponent->TriggerBounce(10.0f, 0.25f);
	}

	if (bHealsPartyOnTalk)
	{
		if (UHD2DGameInstance* GI = Cast<UHD2DGameInstance>(GetGameInstance()))
		{
			GI->HealPartyFull();
		}
	}

	if (AHD2DGameMode* GM = Cast<AHD2DGameMode>(UGameplayStatics::GetGameMode(this)))
	{
		TArray<FHD2DDialogueLine> LinesToShow = DialogueLines;
		if (LinesToShow.Num() == 0)
		{
			FHD2DDialogueLine Fallback;
			Fallback.SpeakerName = NPCName;
			Fallback.Text = FText::FromString(TEXT("Bienvenue à Valdor, voyageur. Les ruines solaires à l'est abritent d'anciens gardiens."));
			LinesToShow.Add(Fallback);
		}
		GM->StartDialogue(LinesToShow, TriggerBattleEnemyIds);
	}
}
