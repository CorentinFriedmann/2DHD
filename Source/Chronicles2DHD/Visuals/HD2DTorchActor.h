#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HD2DTorchActor.generated.h"

class UPointLightComponent;
class UHD2DSpriteBillboardComponent;
class UStaticMeshComponent;

/**
 * Medieval fantasy dynamic flickering torch/brazier for warm HD-2D atmosphere.
 */
UCLASS()
class CHRONICLES2DHD_API AHD2DTorchActor : public AActor
{
	GENERATED_BODY()

public:
	AHD2DTorchActor();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "HD2D|Torch")
	TObjectPtr<USceneComponent> RootScene;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "HD2D|Torch")
	TObjectPtr<UStaticMeshComponent> TorchPostMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "HD2D|Torch")
	TObjectPtr<UHD2DSpriteBillboardComponent> FlameSprite;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "HD2D|Torch")
	TObjectPtr<UPointLightComponent> TorchLight;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HD2D|Torch")
	float BaseIntensity = 6500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HD2D|Torch")
	float FlickerAmplitude = 1400.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HD2D|Torch")
	float FlickerSpeed = 7.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HD2D|Torch")
	FLinearColor WarmFlameColor = FLinearColor(1.0f, 0.58f, 0.22f, 1.0f);

private:
	float RandomPhase = 0.0f;
};
