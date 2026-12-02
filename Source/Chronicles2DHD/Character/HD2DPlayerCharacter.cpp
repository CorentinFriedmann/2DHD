#include "Character/HD2DPlayerCharacter.h"
#include "Visuals/HD2DSpriteBillboardComponent.h"
#include "Camera/HD2DCameraRig.h"
#include "World/HD2DInteractableInterface.h"
#include "World/HD2DEncounterZone.h"
#include "Core/HD2DGameMode.h"
#include "Components/CapsuleComponent.h"
#include "Components/SphereComponent.h"
#include "Components/PointLightComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "PaperFlipbook.h"
#include "Kismet/GameplayStatics.h"

AHD2DPlayerCharacter::AHD2DPlayerCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	GetCapsuleComponent()->InitCapsuleSize(30.0f, 58.0f);

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	GetCharacterMovement()->bOrientRotationToMovement = false;
	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
	GetCharacterMovement()->GroundFriction = 10.0f;
	GetCharacterMovement()->BrakingDecelerationWalking = 2400.0f;

	CharacterSprite = CreateDefaultSubobject<UHD2DSpriteBillboardComponent>(TEXT("CharacterSprite"));
	CharacterSprite->SetupAttachment(GetCapsuleComponent());
	CharacterSprite->SetRelativeLocation(FVector(0.0f, 0.0f, -6.0f));
	CharacterSprite->SetRelativeScale3D(FVector(2.8f, 2.8f, 2.8f));

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(GetCapsuleComponent());

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);

	CameraRig = CreateDefaultSubobject<UHD2DCameraRigComponent>(TEXT("CameraRig"));

	LanternLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("LanternLight"));
	LanternLight->SetupAttachment(GetCapsuleComponent());
	LanternLight->SetRelativeLocation(FVector(0.0f, 25.0f, 42.0f));
	LanternLight->SetLightColor(FLinearColor(1.0f, 0.78f, 0.45f, 1.0f));
	LanternLight->SetIntensity(1800.0f);
	LanternLight->SetAttenuationRadius(360.0f);
	LanternLight->SetCastShadows(false);

	InteractionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("InteractionSphere"));
	InteractionSphere->SetupAttachment(GetCapsuleComponent());
	InteractionSphere->SetSphereRadius(125.0f);
	InteractionSphere->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
}

void AHD2DPlayerCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (CameraRig)
	{
		CameraRig->InitializeCameraRig(CameraBoom, FollowCamera);
	}

	LastLocation = GetActorLocation();
	UpdateSpriteAnimation();
}

void AHD2DPlayerCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	UpdateSpriteAnimation();
	UpdateFocusedInteractable();
	UpdateEncounterDistance(DeltaTime);
}

void AHD2DPlayerCharacter::MoveInPlane(const FVector2D& InputVector)
{
	if (InputVector.IsNearlyZero())
	{
		return;
	}

	// X = Right/Left along the diorama width, Y = Into/Out of the diorama depth
	const FVector RightDir(1.0f, 0.0f, 0.0f);
	const FVector DepthDir(0.0f, -1.0f, 0.0f);

	AddMovementInput(RightDir, InputVector.X);
	AddMovementInput(DepthDir, InputVector.Y);

	if (FMath::Abs(InputVector.X) >= FMath::Abs(InputVector.Y))
	{
		FacingDirection = (InputVector.X >= 0.0f) ? EHD2DFacingDirection::Right : EHD2DFacingDirection::Left;
	}
	else
	{
		FacingDirection = (InputVector.Y >= 0.0f) ? EHD2DFacingDirection::Up : EHD2DFacingDirection::Down;
	}
}

void AHD2DPlayerCharacter::SetSprinting(bool bShouldSprint)
{
	GetCharacterMovement()->MaxWalkSpeed = bShouldSprint ? SprintSpeed : WalkSpeed;
}

void AHD2DPlayerCharacter::TryInteract()
{
	if (FocusedInteractable && FocusedInteractable->GetClass()->ImplementsInterface(UHD2DInteractableInterface::StaticClass()))
	{
		IHD2DInteractableInterface::Execute_OnInteract(FocusedInteractable, this);
	}
}

FText AHD2DPlayerCharacter::GetCurrentInteractionPrompt() const
{
	if (FocusedInteractable && FocusedInteractable->GetClass()->ImplementsInterface(UHD2DInteractableInterface::StaticClass()))
	{
		return IHD2DInteractableInterface::Execute_GetInteractionPrompt(FocusedInteractable);
	}
	return FText::GetEmpty();
}

void AHD2DPlayerCharacter::SetActiveEncounterZone(AHD2DEncounterZone* NewZone)
{
	ActiveEncounterZone = NewZone;
	AccumulatedEncounterDistance = 0.0f;
}

void AHD2DPlayerCharacter::UpdateSpriteAnimation()
{
	if (!CharacterSprite)
	{
		return;
	}

	const bool bIsMoving = GetVelocity().SizeSquared2D() > 100.0f;
	UPaperFlipbook* DesiredFlipbook = nullptr;

	// Flip X scale when facing Left so a single Side spritesheet covers Left & Right cleanly
	FVector Scale = CharacterSprite->GetRelativeScale3D();
	const float AbsScaleX = FMath::Abs(Scale.X);

	switch (FacingDirection)
	{
	case EHD2DFacingDirection::Up:
		DesiredFlipbook = bIsMoving ? WalkUpFlipbook : IdleUpFlipbook;
		Scale.X = AbsScaleX;
		break;
	case EHD2DFacingDirection::Left:
		DesiredFlipbook = bIsMoving ? WalkSideFlipbook : IdleSideFlipbook;
		Scale.X = -AbsScaleX;
		break;
	case EHD2DFacingDirection::Right:
		DesiredFlipbook = bIsMoving ? WalkSideFlipbook : IdleSideFlipbook;
		Scale.X = AbsScaleX;
		break;
	case EHD2DFacingDirection::Down:
	default:
		DesiredFlipbook = bIsMoving ? WalkDownFlipbook : IdleDownFlipbook;
		Scale.X = AbsScaleX;
		break;
	}

	CharacterSprite->SetRelativeScale3D(Scale);

	if (DesiredFlipbook && CharacterSprite->GetFlipbook() != DesiredFlipbook)
	{
		CharacterSprite->SetFlipbook(DesiredFlipbook);
	}
}

void AHD2DPlayerCharacter::UpdateFocusedInteractable()
{
	TArray<AActor*> OverlappingActors;
	InteractionSphere->GetOverlappingActors(OverlappingActors);

	AActor* ClosestActor = nullptr;
	float ClosestDistSq = FLT_MAX;
	const FVector MyLoc = GetActorLocation();

	for (AActor* Candidate : OverlappingActors)
	{
		if (Candidate && Candidate != this && Candidate->GetClass()->ImplementsInterface(UHD2DInteractableInterface::StaticClass()))
		{
			const float DistSq = FVector::DistSquared(MyLoc, Candidate->GetActorLocation());
			if (DistSq < ClosestDistSq)
			{
				ClosestDistSq = DistSq;
				ClosestActor = Candidate;
			}
		}
	}

	FocusedInteractable = ClosestActor;
}

void AHD2DPlayerCharacter::UpdateEncounterDistance(float DeltaTime)
{
	const FVector CurrentLocation = GetActorLocation();
	const float MovedDist = FVector::Dist2D(CurrentLocation, LastLocation);
	LastLocation = CurrentLocation;

	if (!ActiveEncounterZone || !ActiveEncounterZone->bEnableRandomEncounters || MovedDist <= 0.1f)
	{
		return;
	}

	AHD2DGameMode* GM = Cast<AHD2DGameMode>(UGameplayStatics::GetGameMode(this));
	if (!GM || GM->GetGameModeState() != EHD2DGameStateMode::Exploration)
	{
		return;
	}

	AccumulatedEncounterDistance += MovedDist;
	if (AccumulatedEncounterDistance >= ActiveEncounterZone->DistancePerEncounter)
	{
		AccumulatedEncounterDistance = 0.0f;
		const TArray<FName> Formation = ActiveEncounterZone->RollEncounterFormation();
		if (Formation.Num() > 0)
		{
			GM->StartBattle(Formation);
		}
	}
}
