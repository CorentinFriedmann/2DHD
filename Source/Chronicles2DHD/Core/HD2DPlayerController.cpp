#include "Core/HD2DPlayerController.h"
#include "Core/HD2DGameMode.h"
#include "Character/HD2DPlayerCharacter.h"
#include "Combat/HD2DBattleManager.h"
#include "Components/InputComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"

void AHD2DPlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (ULocalPlayer* LocalPlayer = GetLocalPlayer())
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
		{
			if (DefaultMappingContext)
			{
				Subsystem->AddMappingContext(DefaultMappingContext, 0);
			}
		}
	}
}

void AHD2DPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	if (UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(InputComponent))
	{
		if (MoveAction)
		{
			EnhancedInput->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AHD2DPlayerController::HandleEnhancedMove);
		}
		if (InteractAction)
		{
			EnhancedInput->BindAction(InteractAction, ETriggerEvent::Started, this, &AHD2DPlayerController::HandleInteractPressed);
		}
		if (SprintAction)
		{
			EnhancedInput->BindAction(SprintAction, ETriggerEvent::Started, this, &AHD2DPlayerController::HandleSprintStarted);
			EnhancedInput->BindAction(SprintAction, ETriggerEvent::Completed, this, &AHD2DPlayerController::HandleSprintCompleted);
		}
	}

	// Out-of-the-box direct key bindings (works immediately before IMC Blueprint setup)
	InputComponent->BindKey(EKeys::E, IE_Pressed, this, &AHD2DPlayerController::HandleInteractPressed);
	InputComponent->BindKey(EKeys::Enter, IE_Pressed, this, &AHD2DPlayerController::HandleInteractPressed);
	InputComponent->BindKey(EKeys::SpaceBar, IE_Pressed, this, &AHD2DPlayerController::HandleInteractPressed);
	InputComponent->BindKey(EKeys::LeftShift, IE_Pressed, this, &AHD2DPlayerController::HandleSprintStarted);
	InputComponent->BindKey(EKeys::LeftShift, IE_Released, this, &AHD2DPlayerController::HandleSprintCompleted);
	InputComponent->BindKey(EKeys::B, IE_Pressed, this, &AHD2DPlayerController::HandleQuickBattleTest);
	InputComponent->BindKey(EKeys::R, IE_Pressed, this, &AHD2DPlayerController::HandleBoostUp);
	InputComponent->BindKey(EKeys::F, IE_Pressed, this, &AHD2DPlayerController::HandleBoostDown);
}

void AHD2DPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);

	AHD2DGameMode* GM = Cast<AHD2DGameMode>(UGameplayStatics::GetGameMode(this));
	if (!GM || GM->GetGameModeState() != EHD2DGameStateMode::Exploration)
	{
		return;
	}

	// Supports both QWERTY (WASD), AZERTY (ZQSD), and Arrow Keys seamlessly
	if (!MoveAction)
	{
		FVector2D MoveInput = FVector2D::ZeroVector;
		if (IsInputKeyDown(EKeys::W) || IsInputKeyDown(EKeys::Z) || IsInputKeyDown(EKeys::Up))
		{
			MoveInput.Y += 1.0f;
		}
		if (IsInputKeyDown(EKeys::S) || IsInputKeyDown(EKeys::Down))
		{
			MoveInput.Y -= 1.0f;
		}
		if (IsInputKeyDown(EKeys::D) || IsInputKeyDown(EKeys::Right))
		{
			MoveInput.X += 1.0f;
		}
		if (IsInputKeyDown(EKeys::A) || IsInputKeyDown(EKeys::Q) || IsInputKeyDown(EKeys::Left))
		{
			MoveInput.X -= 1.0f;
		}

		if (!MoveInput.IsNearlyZero())
		{
			MoveInput.Normalize();
			if (AHD2DPlayerCharacter* PlayerChar = Cast<AHD2DPlayerCharacter>(GetPawn()))
			{
				PlayerChar->MoveInPlane(MoveInput);
			}
		}
	}
}

void AHD2DPlayerController::HandleEnhancedMove(const FInputActionValue& Value)
{
	AHD2DGameMode* GM = Cast<AHD2DGameMode>(UGameplayStatics::GetGameMode(this));
	if (!GM || GM->GetGameModeState() != EHD2DGameStateMode::Exploration)
	{
		return;
	}

	if (AHD2DPlayerCharacter* PlayerChar = Cast<AHD2DPlayerCharacter>(GetPawn()))
	{
		PlayerChar->MoveInPlane(Value.Get<FVector2D>());
	}
}

void AHD2DPlayerController::HandleInteractPressed()
{
	AHD2DGameMode* GM = Cast<AHD2DGameMode>(UGameplayStatics::GetGameMode(this));
	if (!GM)
	{
		return;
	}

	if (GM->GetGameModeState() == EHD2DGameStateMode::Dialogue)
	{
		GM->AdvanceDialogue();
		return;
	}

	if (GM->GetGameModeState() == EHD2DGameStateMode::Exploration)
	{
		if (AHD2DPlayerCharacter* PlayerChar = Cast<AHD2DPlayerCharacter>(GetPawn()))
		{
			PlayerChar->TryInteract();
		}
	}
}

void AHD2DPlayerController::HandleSprintStarted()
{
	if (AHD2DPlayerCharacter* PlayerChar = Cast<AHD2DPlayerCharacter>(GetPawn()))
	{
		PlayerChar->SetSprinting(true);
	}
}

void AHD2DPlayerController::HandleSprintCompleted()
{
	if (AHD2DPlayerCharacter* PlayerChar = Cast<AHD2DPlayerCharacter>(GetPawn()))
	{
		PlayerChar->SetSprinting(false);
	}
}

void AHD2DPlayerController::HandleQuickBattleTest()
{
	AHD2DGameMode* GM = Cast<AHD2DGameMode>(UGameplayStatics::GetGameMode(this));
	if (GM && GM->GetGameModeState() == EHD2DGameStateMode::Exploration)
	{
		GM->StartBattle({ FName(TEXT("Enemy_Slime")), FName(TEXT("Enemy_Goblin")) });
	}
}

void AHD2DPlayerController::HandleBoostUp()
{
	AHD2DGameMode* GM = Cast<AHD2DGameMode>(UGameplayStatics::GetGameMode(this));
	if (GM && GM->GetGameModeState() == EHD2DGameStateMode::Battle && GM->GetBattleManager())
	{
		GM->GetBattleManager()->AdjustBoostLevel(1);
	}
}

void AHD2DPlayerController::HandleBoostDown()
{
	AHD2DGameMode* GM = Cast<AHD2DGameMode>(UGameplayStatics::GetGameMode(this));
	if (GM && GM->GetGameModeState() == EHD2DGameStateMode::Battle && GM->GetBattleManager())
	{
		GM->GetBattleManager()->AdjustBoostLevel(-1);
	}
}
