#include "Visuals/HD2DSpriteBillboardComponent.h"

UHD2DSpriteBillboardComponent::UHD2DSpriteBillboardComponent()
{
	PrimaryComponentTick.bCanEverTick = true;

	// Enable dynamic two-sided shadows so 2D sprites ground naturally in 3D Lumen scenes
	SetCastShadow(true);
	bCastDynamicShadow = true;
	bCastShadowAsTwoSided = true;
	bAffectDynamicIndirectLighting = true;
}

void UHD2DSpriteBillboardComponent::BeginPlay()
{
	Super::BeginPlay();
	BaseRelativeLocation = GetRelativeLocation();
	BaseSpriteColor = GetSpriteColor();

	if (bTiltTowardCamera)
	{
		FRotator Rot = GetRelativeRotation();
		Rot.Roll = DioramaPitchTilt;
		SetRelativeRotation(Rot);
	}
}

void UHD2DSpriteBillboardComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	FVector Offset = FVector::ZeroVector;

	if (HitFlashTimer > 0.0f)
	{
		HitFlashTimer = FMath::Max(0.0f, HitFlashTimer - DeltaTime);
		const float Alpha = HitFlashDuration > KINDA_SMALL_NUMBER ? (HitFlashTimer / HitFlashDuration) : 0.0f;
		const FLinearColor Blended = FMath::Lerp(BaseSpriteColor, ActiveFlashColor, Alpha);
		SetSpriteColor(Blended);

		// Horizontal stagger shake during hit flash
		Offset.Y += FMath::Sin(HitFlashTimer * 65.0f) * 6.0f * Alpha;
	}

	if (BounceTimer > 0.0f)
	{
		BounceTimer = FMath::Max(0.0f, BounceTimer - DeltaTime);
		const float Progress = 1.0f - (BounceTimer / FMath::Max(0.01f, BounceDuration));
		Offset.Z += FMath::Sin(Progress * PI) * BounceHeight;
	}

	if (!Offset.IsNearlyZero() || HitFlashTimer <= 0.0f)
	{
		SetRelativeLocation(BaseRelativeLocation + Offset);
	}
}

void UHD2DSpriteBillboardComponent::TriggerHitFlash(float Duration, FLinearColor FlashColor)
{
	HitFlashDuration = FMath::Max(0.05f, Duration);
	HitFlashTimer = HitFlashDuration;
	ActiveFlashColor = FlashColor;
}

void UHD2DSpriteBillboardComponent::TriggerBounce(float Height, float Duration)
{
	BounceHeight = Height;
	BounceDuration = FMath::Max(0.05f, Duration);
	BounceTimer = BounceDuration;
}
