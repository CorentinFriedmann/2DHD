#include "Camera/HD2DCameraRig.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "Engine/Scene.h"

UHD2DCameraRigComponent::UHD2DCameraRigComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UHD2DCameraRigComponent::InitializeCameraRig(USpringArmComponent* InSpringArm, UCameraComponent* InCamera)
{
	SpringArm = InSpringArm;
	Camera = InCamera;

	if (SpringArm)
	{
		SpringArm->TargetArmLength = ExplorationArmLength;
		SpringArm->SetRelativeRotation(FRotator(ExplorationPitch, -90.0f, 0.0f));
		SpringArm->bDoCollisionTest = false;
		SpringArm->bEnableCameraLag = true;
		SpringArm->CameraLagSpeed = 6.0f;
		SpringArm->bInheritPitch = false;
		SpringArm->bInheritYaw = false;
		SpringArm->bInheritRoll = false;
	}

	if (Camera)
	{
		Camera->FieldOfView = 42.0f; // Telephoto-like diorama framing typical of HD-2D
		ApplyHD2DPostProcess(Camera);
	}

	SetCameraMode(EHD2DGameStateMode::Exploration);
}

void UHD2DCameraRigComponent::SetCameraMode(EHD2DGameStateMode NewMode)
{
	switch (NewMode)
	{
	case EHD2DGameStateMode::Dialogue:
		TargetArmLength = DialogueArmLength;
		TargetPitch = DialoguePitch;
		break;
	case EHD2DGameStateMode::Battle:
		TargetArmLength = BattleArmLength;
		TargetPitch = BattlePitch;
		break;
	default:
		TargetArmLength = ExplorationArmLength;
		TargetPitch = ExplorationPitch;
		break;
	}
}

void UHD2DCameraRigComponent::ApplyHD2DPostProcess(UCameraComponent* TargetCamera) const
{
	if (!TargetCamera)
	{
		return;
	}

	TargetCamera->PostProcessBlendWeight = 1.0f;
	FPostProcessSettings& PP = TargetCamera->PostProcessSettings;

	// Tilt-Shift shallow Depth of Field focused on the player plane
	PP.bOverride_DepthOfFieldFocalDistance = true;
	PP.DepthOfFieldFocalDistance = ExplorationArmLength;

	PP.bOverride_DepthOfFieldFstop = true;
	PP.DepthOfFieldFstop = DepthOfFieldFstop;

	PP.bOverride_DepthOfFieldSensorWidth = true;
	PP.DepthOfFieldSensorWidth = 36.0f;

	// Golden-hour medieval bloom & warm tones
	PP.bOverride_BloomIntensity = true;
	PP.BloomIntensity = 0.78f;

	PP.bOverride_BloomThreshold = true;
	PP.BloomThreshold = 0.95f;

	PP.bOverride_VignetteIntensity = true;
	PP.VignetteIntensity = 0.42f;

	PP.bOverride_WhiteTemp = true;
	PP.WhiteTemp = 6350.0f;

	PP.bOverride_ColorSaturation = true;
	PP.ColorSaturation = FVector4(1.08f, 1.05f, 1.01f, 1.0f);

	// Crisp pixel sprites without motion blur smearing
	PP.bOverride_MotionBlurAmount = true;
	PP.MotionBlurAmount = 0.0f;
}

void UHD2DCameraRigComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!SpringArm || !Camera)
	{
		return;
	}

	SpringArm->TargetArmLength = FMath::FInterpTo(SpringArm->TargetArmLength, TargetArmLength, DeltaTime, CameraInterpSpeed);

	FRotator CurrentRot = SpringArm->GetRelativeRotation();
	CurrentRot.Pitch = FMath::FInterpTo(CurrentRot.Pitch, TargetPitch, DeltaTime, CameraInterpSpeed);
	SpringArm->SetRelativeRotation(CurrentRot);

	// Keep the focal plane tightly locked on the player sprite distance
	Camera->PostProcessSettings.DepthOfFieldFocalDistance = SpringArm->TargetArmLength;
}
