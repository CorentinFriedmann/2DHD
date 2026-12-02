#include "World/HD2DEncounterZone.h"
#include "Character/HD2DPlayerCharacter.h"
#include "Core/HD2DGameInstance.h"
#include "Components/BoxComponent.h"

AHD2DEncounterZone::AHD2DEncounterZone()
{
	PrimaryActorTick.bCanEverTick = false;

	ZoneVolume = CreateDefaultSubobject<UBoxComponent>(TEXT("ZoneVolume"));
	ZoneVolume->InitBoxExtent(FVector(700.0f, 700.0f, 250.0f));
	ZoneVolume->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	ZoneVolume->SetGenerateOverlapEvents(true);
	SetRootComponent(ZoneVolume);

	AreaName = FText::FromString(TEXT("Forêt d'Émeraude"));

	FHD2DEncounterEntry SlimeEntry;
	SlimeEntry.EnemyId = FName(TEXT("Enemy_Slime"));
	SlimeEntry.MinCount = 1;
	SlimeEntry.MaxCount = 2;
	PossibleEnemies.Add(SlimeEntry);

	FHD2DEncounterEntry GoblinEntry;
	GoblinEntry.EnemyId = FName(TEXT("Enemy_Goblin"));
	GoblinEntry.MinCount = 1;
	GoblinEntry.MaxCount = 2;
	PossibleEnemies.Add(GoblinEntry);
}

void AHD2DEncounterZone::BeginPlay()
{
	Super::BeginPlay();

	ZoneVolume->OnComponentBeginOverlap.AddDynamic(this, &AHD2DEncounterZone::HandleZoneBeginOverlap);
	ZoneVolume->OnComponentEndOverlap.AddDynamic(this, &AHD2DEncounterZone::HandleZoneEndOverlap);
}

TArray<FName> AHD2DEncounterZone::RollEncounterFormation() const
{
	TArray<FName> Result;
	if (PossibleEnemies.Num() == 0)
	{
		Result.Add(FName(TEXT("Enemy_Slime")));
		return Result;
	}

	const int32 GroupCount = FMath::RandRange(1, FMath::Min(2, PossibleEnemies.Num()));
	for (int32 i = 0; i < GroupCount; ++i)
	{
		const FHD2DEncounterEntry& Entry = PossibleEnemies[FMath::RandRange(0, PossibleEnemies.Num() - 1)];
		const int32 SpawnCount = FMath::RandRange(FMath::Max(1, Entry.MinCount), FMath::Max(Entry.MinCount, Entry.MaxCount));
		for (int32 c = 0; c < SpawnCount && Result.Num() < 3; ++c)
		{
			Result.Add(Entry.EnemyId);
		}
	}

	return Result;
}

void AHD2DEncounterZone::HandleZoneBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (AHD2DPlayerCharacter* Player = Cast<AHD2DPlayerCharacter>(OtherActor))
	{
		Player->SetActiveEncounterZone(this);
		if (UHD2DGameInstance* GI = Cast<UHD2DGameInstance>(GetGameInstance()))
		{
			GI->CurrentAreaName = AreaName;
		}
	}
}

void AHD2DEncounterZone::HandleZoneEndOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	if (AHD2DPlayerCharacter* Player = Cast<AHD2DPlayerCharacter>(OtherActor))
	{
		if (Player->GetActiveEncounterZone() == this)
		{
			Player->SetActiveEncounterZone(nullptr);
		}
	}
}
