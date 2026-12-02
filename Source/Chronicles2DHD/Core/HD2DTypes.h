#pragma once

#include "CoreMinimal.h"
#include "HD2DTypes.generated.h"

UENUM(BlueprintType)
enum class EHD2DFacingDirection : uint8
{
	Down  UMETA(DisplayName = "Down"),
	Up    UMETA(DisplayName = "Up"),
	Left  UMETA(DisplayName = "Left"),
	Right UMETA(DisplayName = "Right")
};

UENUM(BlueprintType)
enum class EHD2DGameStateMode : uint8
{
	Exploration UMETA(DisplayName = "Exploration"),
	Dialogue    UMETA(DisplayName = "Dialogue"),
	Battle      UMETA(DisplayName = "Battle"),
	Victory     UMETA(DisplayName = "Victory"),
	GameOver    UMETA(DisplayName = "GameOver")
};

UENUM(BlueprintType)
enum class EHD2DWeaponType : uint8
{
	None   UMETA(DisplayName = "None"),
	Sword  UMETA(DisplayName = "Épée"),
	Spear  UMETA(DisplayName = "Lance"),
	Bow    UMETA(DisplayName = "Arc"),
	Staff  UMETA(DisplayName = "Bâton"),
	Dagger UMETA(DisplayName = "Dague")
};

UENUM(BlueprintType)
enum class EHD2DElementType : uint8
{
	None      UMETA(DisplayName = "Physique"),
	Fire      UMETA(DisplayName = "Feu"),
	Ice       UMETA(DisplayName = "Glace"),
	Lightning UMETA(DisplayName = "Foudre"),
	Light     UMETA(DisplayName = "Lumière"),
	Dark      UMETA(DisplayName = "Ombre")
};

UENUM(BlueprintType)
enum class EHD2DBattleActionType : uint8
{
	Attack UMETA(DisplayName = "Attaquer"),
	Skill  UMETA(DisplayName = "Compétence"),
	Item   UMETA(DisplayName = "Objet"),
	Defend UMETA(DisplayName = "Défendre"),
	Flee   UMETA(DisplayName = "Fuir")
};

USTRUCT(BlueprintType)
struct CHRONICLES2DHD_API FHD2DSkillData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill")
	FName SkillId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill")
	FText Description;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill")
	int32 SPCost = 6;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill")
	float PowerMultiplier = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill")
	int32 HitCount = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill")
	EHD2DWeaponType WeaponType = EHD2DWeaponType::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill")
	EHD2DElementType ElementType = EHD2DElementType::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill")
	bool bTargetsAll = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill")
	bool bIsHealing = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill")
	bool bIsMagical = false;
};

USTRUCT(BlueprintType)
struct CHRONICLES2DHD_API FHD2DItemData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	FName ItemId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	FText Description;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	int32 HealHP = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	int32 HealSP = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	bool bRevives = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	int32 Quantity = 1;
};

USTRUCT(BlueprintType)
struct CHRONICLES2DHD_API FHD2DCharacterStats
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	int32 Level = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	int32 Experience = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	int32 NextLevelXP = 100;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	int32 MaxHP = 120;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	int32 CurrentHP = 120;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	int32 MaxSP = 40;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	int32 CurrentSP = 40;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	int32 Attack = 24;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	int32 Defense = 16;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	int32 MagicAttack = 20;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	int32 MagicDefense = 15;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	int32 Speed = 18;
};

USTRUCT(BlueprintType)
struct CHRONICLES2DHD_API FHD2DCombatantData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combatant")
	FName CombatantId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combatant")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combatant")
	FText RoleTitle;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combatant")
	bool bIsEnemy = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combatant")
	EHD2DWeaponType DefaultWeapon = EHD2DWeaponType::Sword;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combatant")
	FHD2DCharacterStats Stats;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combatant")
	TArray<EHD2DWeaponType> WeaponWeaknesses;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combatant")
	TArray<EHD2DElementType> ElementWeaknesses;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combatant")
	TArray<EHD2DWeaponType> RevealedWeaponWeaknesses;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combatant")
	TArray<EHD2DElementType> RevealedElementWeaknesses;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combatant")
	int32 MaxShieldPoints = 3;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combatant")
	int32 CurrentShieldPoints = 3;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combatant")
	int32 BoostPoints = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combatant")
	int32 MaxBoostPoints = 5;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combatant")
	bool bIsBroken = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combatant")
	bool bIsDefending = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combatant")
	bool bSkippedBoostGainThisTurn = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combatant")
	int32 XPReward = 35;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combatant")
	int32 GoldReward = 25;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combatant")
	TArray<FHD2DSkillData> Skills;

	bool IsAlive() const { return Stats.CurrentHP > 0; }
};

USTRUCT(BlueprintType)
struct CHRONICLES2DHD_API FHD2DDialogueLine
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue")
	FText SpeakerName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue")
	FText Text;
};

USTRUCT(BlueprintType)
struct CHRONICLES2DHD_API FHD2DEncounterEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Encounter")
	FName EnemyId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Encounter")
	int32 MinCount = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Encounter")
	int32 MaxCount = 2;
};
