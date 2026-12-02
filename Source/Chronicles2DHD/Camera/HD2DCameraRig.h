#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Core/HD2DTypes.h"
#include "HD2DCameraRig.generated.h"

class USpringArmComponent;
class UCameraComponent;

/**
 * Configures and smoothly animates the signature HD-2D Tilt-Shift camera:
 * - Narrow focal plane (shallow Depth of Field / miniature diorama bokeh)
 * - Golden-hour warm bloom & subtle vignette
 * - Smooth zoom/angle transitions between Exploration, Dialogue, and Battle
 */
UCLASS(ClassGroup = (HD2D), meta = (BlueprintSpawnableComponent))
class CHRONICLES2DHD_API UHD2DCameraRigComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UHD2DCameraRigComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(BlueprintCallable, Category = "HD2D|Camera")
	void InitializeCameraRig(USpringArmComponent* InSpringArm, UCameraComponent* InCamera);

	UFUNCTION(BlueprintCallable, Category = "HD2D|Camera")
	void SetCameraMode(EHD2DGameStateMode NewMode);

	UFUNCTION(BlueprintCallable, Category = "HD2D|Camera")
	void ApplyHD2DPostProcess(UCameraComponent* TargetCamera) const;

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HD2D|Camera")
	float ExplorationArmLength = 880.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HD2D|Camera")
	float ExplorationPitch = -26.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HD2D|Camera")
	float DialogueArmLength = 620.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HD2D|Camera")
	float DialoguePitch = -18.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HD2D|Camera")
	float BattleArmLength = 740.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HD2D|Camera")
	float BattlePitch = -20.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HD2D|Camera")
	float DepthOfFieldFstop = 1.6f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HD2D|Camera")
	float CameraInterpSpeed = 5.0f;

private:
	UPROPERTY()
	TObjectPtr<USpringArmComponent> SpringArm;

	UPROPERTY()
	TObjectPtr<UCameraComponent> Camera;

	float TargetArmLength = 880.0f;
	float TargetPitch = -26.0f;
};
