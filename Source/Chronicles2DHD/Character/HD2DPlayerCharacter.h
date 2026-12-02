#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Core/HD2DTypes.h"
#include "HD2DPlayerCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UPointLightComponent;
class USphereComponent;
class UPaperFlipbook;
class UHD2DSpriteBillboardComponent;
class UHD2DCameraRigComponent;
class AHD2DEncounterZone;

/**
 * 2D Paper2D Hero moving inside a full 3D Unreal Engine 5 Lumen environment.
 * Includes 4-directional flipbook animations, warm lantern glow, Tilt-Shift DoF camera,
 * nearest interactable detection, and step-based RPG encounter accumulation.
 */
UCLASS()
class CHRONICLES2DHD_API AHD2DPlayerCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AHD2DPlayerCharacter();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	UFUNCTION(BlueprintCallable, Category = "HD2D|Movement")
	void MoveInPlane(const FVector2D& InputVector);

	UFUNCTION(BlueprintCallable, Category = "HD2D|Movement")
	void SetSprinting(bool bShouldSprint);

	UFUNCTION(BlueprintCallable, Category = "HD2D|Interaction")
	void TryInteract();

	UFUNCTION(BlueprintCallable, Category = "HD2D|Interaction")
	AActor* GetFocusedInteractable() const { return FocusedInteractable; }

	UFUNCTION(BlueprintCallable, Category = "HD2D|Interaction")
	FText GetCurrentInteractionPrompt() const;

	UFUNCTION(BlueprintCallable, Category = "HD2D|Encounter")
	void SetActiveEncounterZone(AHD2DEncounterZone* NewZone);

	UFUNCTION(BlueprintCallable, Category = "HD2D|Encounter")
	AHD2DEncounterZone* GetActiveEncounterZone() const { return ActiveEncounterZone; }

	UFUNCTION(BlueprintCallable, Category = "HD2D|Camera")
	UHD2DCameraRigComponent* GetCameraRig() const { return CameraRig; }

public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "HD2D|Components")
	TObjectPtr<UHD2DSpriteBillboardComponent> CharacterSprite;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "HD2D|Components")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "HD2D|Components")
	TObjectPtr<UCameraComponent> FollowCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "HD2D|Components")
	TObjectPtr<UHD2DCameraRigComponent> CameraRig;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "HD2D|Components")
	TObjectPtr<UPointLightComponent> LanternLight;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "HD2D|Components")
	TObjectPtr<USphereComponent> InteractionSphere;

	// 4-Directional Paper2D Flipbooks (auto-assigned by SetupHD2DProject.py or Blueprint)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HD2D|Animation")
	TObjectPtr<UPaperFlipbook> IdleDownFlipbook;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HD2D|Animation")
	TObjectPtr<UPaperFlipbook> IdleUpFlipbook;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HD2D|Animation")
	TObjectPtr<UPaperFlipbook> IdleSideFlipbook;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HD2D|Animation")
	TObjectPtr<UPaperFlipbook> WalkDownFlipbook;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HD2D|Animation")
	TObjectPtr<UPaperFlipbook> WalkUpFlipbook;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HD2D|Animation")
	TObjectPtr<UPaperFlipbook> WalkSideFlipbook;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HD2D|Movement")
	float WalkSpeed = 290.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HD2D|Movement")
	float SprintSpeed = 460.0f;

private:
	void UpdateSpriteAnimation();
	void UpdateFocusedInteractable();
	void UpdateEncounterDistance(float DeltaTime);

private:
	EHD2DFacingDirection FacingDirection = EHD2DFacingDirection::Down;
	FVector LastLocation = FVector::ZeroVector;
	float AccumulatedEncounterDistance = 0.0f;

	UPROPERTY()
	TObjectPtr<AActor> FocusedInteractable;

	UPROPERTY()
	TObjectPtr<AHD2DEncounterZone> ActiveEncounterZone;
};
