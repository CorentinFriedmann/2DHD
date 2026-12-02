#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/HD2DTypes.h"
#include "HD2DEncounterZone.generated.h"

class UBoxComponent;

/**
 * Defines a named RPG region (e.g. Village de Valdor, Forêt d'Émeraude, Ruines Solaires)
 * and optional random enemy encounter tables triggered while walking inside.
 */
UCLASS()
class CHRONICLES2DHD_API AHD2DEncounterZone : public AActor
{
	GENERATED_BODY()

public:
	AHD2DEncounterZone();

	virtual void BeginPlay() override;

	UFUNCTION(BlueprintCallable, Category = "HD2D|Encounter")
	TArray<FName> RollEncounterFormation() const;

public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "HD2D|Encounter")
	TObjectPtr<UBoxComponent> ZoneVolume;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HD2D|Encounter")
	FText AreaName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HD2D|Encounter")
	bool bEnableRandomEncounters = true;

	/** Distance in cm walked before triggering an encounter */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HD2D|Encounter")
	float DistancePerEncounter = 1400.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HD2D|Encounter")
	TArray<FHD2DEncounterEntry> PossibleEnemies;

private:
	UFUNCTION()
	void HandleZoneBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void HandleZoneEndOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);
};
