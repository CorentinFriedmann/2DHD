#pragma once

#include "CoreMinimal.h"
#include "PaperFlipbookComponent.h"
#include "HD2DSpriteBillboardComponent.generated.h"

/**
 * Custom Paper2D Flipbook component tailored for HD-2D dioramas:
 * - Casts dynamic two-sided shadows onto 3D geometry
 * - Supports subtle pitch tilt toward the diorama camera
 * - Built-in hit-flash & stagger shake effects for turn-based combat
 */
UCLASS(ClassGroup = (HD2D), meta = (BlueprintSpawnableComponent))
class CHRONICLES2DHD_API UHD2DSpriteBillboardComponent : public UPaperFlipbookComponent
{
	GENERATED_BODY()

public:
	UHD2DSpriteBillboardComponent();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(BlueprintCallable, Category = "HD2D|Visuals")
	void TriggerHitFlash(float Duration = 0.25f, FLinearColor FlashColor = FLinearColor(1.0f, 0.25f, 0.2f, 1.0f));

	UFUNCTION(BlueprintCallable, Category = "HD2D|Visuals")
	void TriggerBounce(float Height = 18.0f, float Duration = 0.3f);

public:
	/** Slight backward pitch to keep pixel sprites crisp under angled HD-2D cameras */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HD2D|Visuals")
	bool bTiltTowardCamera = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HD2D|Visuals")
	float DioramaPitchTilt = -12.0f;

private:
	FVector BaseRelativeLocation = FVector::ZeroVector;
	FLinearColor BaseSpriteColor = FLinearColor::White;

	float HitFlashTimer = 0.0f;
	float HitFlashDuration = 0.25f;
	FLinearColor ActiveFlashColor = FLinearColor::Red;

	float BounceTimer = 0.0f;
	float BounceDuration = 0.3f;
	float BounceHeight = 18.0f;
};
