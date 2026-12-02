#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "InputActionValue.h"
#include "HD2DPlayerController.generated.h"

class UInputMappingContext;
class UInputAction;

/**
 * Supports both Enhanced Input assets (created by SetupHD2DProject.py)
 * and immediate QWERTY/AZERTY keyboard controls out-of-the-box.
 */
UCLASS()
class CHRONICLES2DHD_API AHD2DPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;
	virtual void PlayerTick(float DeltaTime) override;

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HD2D|Input")
	TObjectPtr<UInputMappingContext> DefaultMappingContext;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HD2D|Input")
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HD2D|Input")
	TObjectPtr<UInputAction> InteractAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HD2D|Input")
	TObjectPtr<UInputAction> SprintAction;

private:
	void HandleEnhancedMove(const FInputActionValue& Value);
	void HandleInteractPressed();
	void HandleSprintStarted();
	void HandleSprintCompleted();
	void HandleQuickBattleTest();
	void HandleBoostUp();
	void HandleBoostDown();
};
