#include "Visuals/HD2DTorchActor.h"
#include "Visuals/HD2DSpriteBillboardComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "UObject/ConstructorHelpers.h"

AHD2DTorchActor::AHD2DTorchActor()
{
	PrimaryActorTick.bCanEverTick = true;

	RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	SetRootComponent(RootScene);

	TorchPostMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TorchPostMesh"));
	TorchPostMesh->SetupAttachment(RootScene);
	TorchPostMesh->SetRelativeScale3D(FVector(0.18f, 0.18f, 1.2f));
	TorchPostMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 60.0f));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderAsset(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (CylinderAsset.Succeeded())
	{
		TorchPostMesh->SetStaticMesh(CylinderAsset.Object);
	}

	FlameSprite = CreateDefaultSubobject<UHD2DSpriteBillboardComponent>(TEXT("FlameSprite"));
	FlameSprite->SetupAttachment(RootScene);
	FlameSprite->SetRelativeLocation(FVector(0.0f, 0.0f, 138.0f));
	FlameSprite->SetCastShadow(false);

	TorchLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("TorchLight"));
	TorchLight->SetupAttachment(RootScene);
	TorchLight->SetRelativeLocation(FVector(0.0f, 0.0f, 148.0f));
	TorchLight->SetLightColor(WarmFlameColor);
	TorchLight->SetIntensity(BaseIntensity);
	TorchLight->SetAttenuationRadius(680.0f);
	TorchLight->SetSourceRadius(18.0f);
	TorchLight->SetCastShadows(true);
	TorchLight->bUseInverseSquaredFalloff = true;
}

void AHD2DTorchActor::BeginPlay()
{
	Super::BeginPlay();
	RandomPhase = FMath::FRandRange(0.0f, 100.0f);
	TorchLight->SetLightColor(WarmFlameColor);
}

void AHD2DTorchActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	const float Time = GetWorld()->GetTimeSeconds() * FlickerSpeed + RandomPhase;
	const float Flicker = (FMath::Sin(Time) * 0.55f) + (FMath::Sin(Time * 2.37f) * 0.3f) + (FMath::Cos(Time * 4.11f) * 0.15f);
	TorchLight->SetIntensity(FMath::Max(500.0f, BaseIntensity + Flicker * FlickerAmplitude));
}
