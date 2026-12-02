#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "HD2DInteractableInterface.generated.h"

UINTERFACE(MinimalAPI, Blueprintable)
class UHD2DInteractableInterface : public UInterface
{
	GENERATED_BODY()
};

class CHRONICLES2DHD_API IHD2DInteractableInterface
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "HD2D|Interaction")
	FText GetInteractionPrompt() const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "HD2D|Interaction")
	void OnInteract(AActor* Interactor);
};
