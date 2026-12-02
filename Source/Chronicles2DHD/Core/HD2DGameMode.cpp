#include "Core/HD2DGameMode.h"
#include "Core/HD2DGameInstance.h"
#include "Core/HD2DPlayerController.h"
#include "Character/HD2DPlayerCharacter.h"
#include "Camera/HD2DCameraRig.h"
#include "Combat/HD2DBattleManager.h"
#include "UI/HD2DHUD.h"
#include "Kismet/GameplayStatics.h"

AHD2DGameMode::AHD2DGameMode()
{
	DefaultPawnClass = AHD2DPlayerCharacter::StaticClass();
	PlayerControllerClass = AHD2DPlayerController::StaticClass();
	HUDClass = AHD2DHUD::StaticClass();
}

void AHD2DGameMode::PostInitializeComponents()
{
	Super::PostInitializeComponents();

	if (!BattleManager)
	{
		BattleManager = NewObject<UHD2DBattleManager>(this);
		BattleManager->OnBattleEnded.AddDynamic(this, &AHD2DGameMode::HandleBattleEnded);
	}
}

void AHD2DGameMode::BeginPlay()
{
	Super::BeginPlay();

	if (!BattleManager)
	{
		BattleManager = NewObject<UHD2DBattleManager>(this);
		BattleManager->OnBattleEnded.AddDynamic(this, &AHD2DGameMode::HandleBattleEnded);
	}

	SetGameModeState(EHD2DGameStateMode::Exploration);
}

void AHD2DGameMode::StartDialogue(const TArray<FHD2DDialogueLine>& Lines, const TArray<FName>& OptionalPostDialogueBattle)
{
	if (Lines.Num() == 0)
	{
		return;
	}

	ActiveDialogueLines = Lines;
	CurrentDialogueIndex = 0;
	PendingBattleEnemiesAfterDialogue = OptionalPostDialogueBattle;
	SetGameModeState(EHD2DGameStateMode::Dialogue);
}

void AHD2DGameMode::AdvanceDialogue()
{
	if (CurrentMode != EHD2DGameStateMode::Dialogue)
	{
		return;
	}

	CurrentDialogueIndex++;
	if (CurrentDialogueIndex >= ActiveDialogueLines.Num())
	{
		ActiveDialogueLines.Empty();
		CurrentDialogueIndex = 0;

		if (PendingBattleEnemiesAfterDialogue.Num() > 0)
		{
			const TArray<FName> BattleIds = PendingBattleEnemiesAfterDialogue;
			PendingBattleEnemiesAfterDialogue.Empty();
			StartBattle(BattleIds);
		}
		else
		{
			SetGameModeState(EHD2DGameStateMode::Exploration);
		}
	}
}

bool AHD2DGameMode::GetCurrentDialogueLine(FHD2DDialogueLine& OutLine) const
{
	if (CurrentMode == EHD2DGameStateMode::Dialogue && ActiveDialogueLines.IsValidIndex(CurrentDialogueIndex))
	{
		OutLine = ActiveDialogueLines[CurrentDialogueIndex];
		return true;
	}
	return false;
}

void AHD2DGameMode::StartBattle(const TArray<FName>& EnemyIds)
{
	if (!BattleManager)
	{
		return;
	}

	UHD2DGameInstance* GI = Cast<UHD2DGameInstance>(GetGameInstance());
	if (!GI)
	{
		return;
	}

	SetGameModeState(EHD2DGameStateMode::Battle);
	BattleManager->StartBattle(GI, EnemyIds);
}

void AHD2DGameMode::SetGameModeState(EHD2DGameStateMode NewMode)
{
	CurrentMode = NewMode;

	if (AHD2DPlayerCharacter* PlayerChar = Cast<AHD2DPlayerCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0)))
	{
		if (UHD2DCameraRigComponent* Rig = PlayerChar->GetCameraRig())
		{
			Rig->SetCameraMode(NewMode);
		}
	}

	if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
	{
		const bool bShowCursor = (NewMode == EHD2DGameStateMode::Battle);
		PC->bShowMouseCursor = bShowCursor;
		if (bShowCursor)
		{
			FInputModeGameAndUI InputMode;
			InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
			PC->SetInputMode(InputMode);
		}
		else
		{
			FInputModeGameOnly InputMode;
			PC->SetInputMode(InputMode);
		}
	}

	OnModeChanged.Broadcast(NewMode);
}

void AHD2DGameMode::HandleBattleEnded(bool bPlayerVictory)
{
	// Show post-battle summary briefly via dialogue before returning to exploration
	SetGameModeState(EHD2DGameStateMode::Exploration);

	if (BattleManager && BattleManager->GetBattleLog().Num() > 0)
	{
		FHD2DDialogueLine SummaryLine;
		SummaryLine.SpeakerName = FText::FromString(bPlayerVictory ? TEXT("Fin du Combat") : TEXT("Sanctuaire de Valdor"));
		SummaryLine.Text = FText::FromString(BattleManager->GetBattleLog().Last());
		StartDialogue({ SummaryLine }, {});
	}
}
