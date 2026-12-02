#include "Core/HD2DGameInstance.h"
#include "Chronicles2DHD.h"

void UHD2DGameInstance::Init()
{
	Super::Init();
	CurrentAreaName = FText::FromString(TEXT("Village de Valdor"));
	if (PartyMembers.Num() == 0)
	{
		InitializeDefaultParty();
	}
}

void UHD2DGameInstance::InitializeDefaultParty()
{
	PartyMembers.Empty();
	Inventory.Empty();
	Gold = 150;

	// 1. Aelric — Chevalier de Valdor (Épée / Lance / Lumière)
	{
		FHD2DCombatantData Aelric;
		Aelric.CombatantId = FName(TEXT("Hero_Aelric"));
		Aelric.DisplayName = FText::FromString(TEXT("Aelric"));
		Aelric.RoleTitle = FText::FromString(TEXT("Chevalier"));
		Aelric.bIsEnemy = false;
		Aelric.DefaultWeapon = EHD2DWeaponType::Sword;
		Aelric.Stats.Level = 1;
		Aelric.Stats.MaxHP = 155;
		Aelric.Stats.CurrentHP = 155;
		Aelric.Stats.MaxSP = 36;
		Aelric.Stats.CurrentSP = 36;
		Aelric.Stats.Attack = 28;
		Aelric.Stats.Defense = 22;
		Aelric.Stats.MagicAttack = 14;
		Aelric.Stats.MagicDefense = 16;
		Aelric.Stats.Speed = 16;

		FHD2DSkillData CrossSlash;
		CrossSlash.SkillId = FName(TEXT("CrossSlash"));
		CrossSlash.DisplayName = FText::FromString(TEXT("Entaille Croisée"));
		CrossSlash.Description = FText::FromString(TEXT("Frappe 2 fois à l'épée un ennemi."));
		CrossSlash.SPCost = 7;
		CrossSlash.PowerMultiplier = 0.85f;
		CrossSlash.HitCount = 2;
		CrossSlash.WeaponType = EHD2DWeaponType::Sword;
		Aelric.Skills.Add(CrossSlash);

		FHD2DSkillData SpearThrust;
		SpearThrust.SkillId = FName(TEXT("SpearSweep"));
		SpearThrust.DisplayName = FText::FromString(TEXT("Balayage de Lance"));
		SpearThrust.Description = FText::FromString(TEXT("Attaque à la lance sur tous les ennemis."));
		SpearThrust.SPCost = 9;
		SpearThrust.PowerMultiplier = 1.15f;
		SpearThrust.HitCount = 1;
		SpearThrust.WeaponType = EHD2DWeaponType::Spear;
		SpearThrust.bTargetsAll = true;
		Aelric.Skills.Add(SpearThrust);

		PartyMembers.Add(Aelric);
	}

	// 2. Lyra — Clerc Solaire (Bâton / Lumière / Feu / Soin)
	{
		FHD2DCombatantData Lyra;
		Lyra.CombatantId = FName(TEXT("Hero_Lyra"));
		Lyra.DisplayName = FText::FromString(TEXT("Lyra"));
		Lyra.RoleTitle = FText::FromString(TEXT("Clerc Solaire"));
		Lyra.bIsEnemy = false;
		Lyra.DefaultWeapon = EHD2DWeaponType::Staff;
		Lyra.Stats.Level = 1;
		Lyra.Stats.MaxHP = 115;
		Lyra.Stats.CurrentHP = 115;
		Lyra.Stats.MaxSP = 65;
		Lyra.Stats.CurrentSP = 65;
		Lyra.Stats.Attack = 14;
		Lyra.Stats.Defense = 15;
		Lyra.Stats.MagicAttack = 30;
		Lyra.Stats.MagicDefense = 24;
		Lyra.Stats.Speed = 18;

		FHD2DSkillData SolarRay;
		SolarRay.SkillId = FName(TEXT("SolarRay"));
		SolarRay.DisplayName = FText::FromString(TEXT("Rayon Solaire"));
		SolarRay.Description = FText::FromString(TEXT("Magie de Lumière puissante sur tous les ennemis."));
		SolarRay.SPCost = 10;
		SolarRay.PowerMultiplier = 1.4f;
		SolarRay.HitCount = 1;
		SolarRay.ElementType = EHD2DElementType::Light;
		SolarRay.bTargetsAll = true;
		SolarRay.bIsMagical = true;
		Lyra.Skills.Add(SolarRay);

		FHD2DSkillData EmberBolt;
		EmberBolt.SkillId = FName(TEXT("EmberBolt"));
		EmberBolt.DisplayName = FText::FromString(TEXT("Braise Ardente"));
		EmberBolt.Description = FText::FromString(TEXT("Enflamme un ennemi avec 2 éclats de Feu."));
		EmberBolt.SPCost = 8;
		EmberBolt.PowerMultiplier = 0.8f;
		EmberBolt.HitCount = 2;
		EmberBolt.ElementType = EHD2DElementType::Fire;
		EmberBolt.bIsMagical = true;
		Lyra.Skills.Add(EmberBolt);

		FHD2DSkillData HealAll;
		HealAll.SkillId = FName(TEXT("DawnBlessing"));
		HealAll.DisplayName = FText::FromString(TEXT("Grâce de l'Aube"));
		HealAll.Description = FText::FromString(TEXT("Restaure les PV de toute l'équipe."));
		HealAll.SPCost = 11;
		HealAll.PowerMultiplier = 1.8f;
		HealAll.bTargetsAll = true;
		HealAll.bIsHealing = true;
		HealAll.bIsMagical = true;
		Lyra.Skills.Add(HealAll);

		PartyMembers.Add(Lyra);
	}

	// 3. Kael — Rôdeur d'Émeraude (Arc / Dague / Glace)
	{
		FHD2DCombatantData Kael;
		Kael.CombatantId = FName(TEXT("Hero_Kael"));
		Kael.DisplayName = FText::FromString(TEXT("Kael"));
		Kael.RoleTitle = FText::FromString(TEXT("Rôdeur"));
		Kael.bIsEnemy = false;
		Kael.DefaultWeapon = EHD2DWeaponType::Bow;
		Kael.Stats.Level = 1;
		Kael.Stats.MaxHP = 130;
		Kael.Stats.CurrentHP = 130;
		Kael.Stats.MaxSP = 45;
		Kael.Stats.CurrentSP = 45;
		Kael.Stats.Attack = 25;
		Kael.Stats.Defense = 17;
		Kael.Stats.MagicAttack = 20;
		Kael.Stats.MagicDefense = 16;
		Kael.Stats.Speed = 24;

		FHD2DSkillData ArrowRain;
		ArrowRain.SkillId = FName(TEXT("ArrowRain"));
		ArrowRain.DisplayName = FText::FromString(TEXT("Pluie de Flèches"));
		ArrowRain.Description = FText::FromString(TEXT("Crible tous les ennemis de flèches (Arc)."));
		ArrowRain.SPCost = 9;
		ArrowRain.PowerMultiplier = 1.15f;
		ArrowRain.HitCount = 1;
		ArrowRain.WeaponType = EHD2DWeaponType::Bow;
		ArrowRain.bTargetsAll = true;
		Kael.Skills.Add(ArrowRain);

		FHD2DSkillData FrostDagger;
		FrostDagger.SkillId = FName(TEXT("FrostDagger"));
		FrostDagger.DisplayName = FText::FromString(TEXT("Dague de Givre"));
		FrostDagger.Description = FText::FromString(TEXT("Frappe rapide (Dague + Glace) brisant les boucliers."));
		FrostDagger.SPCost = 7;
		FrostDagger.PowerMultiplier = 1.35f;
		FrostDagger.HitCount = 1;
		FrostDagger.WeaponType = EHD2DWeaponType::Dagger;
		FrostDagger.ElementType = EHD2DElementType::Ice;
		Kael.Skills.Add(FrostDagger);

		PartyMembers.Add(Kael);
	}

	// Starting medieval RPG items
	FHD2DItemData Potion;
	Potion.ItemId = FName(TEXT("HerbPotion"));
	Potion.DisplayName = FText::FromString(TEXT("Onguent d'Émeraude"));
	Potion.Description = FText::FromString(TEXT("Restaure 85 PV à un allié."));
	Potion.HealHP = 85;
	Potion.Quantity = 5;
	Inventory.Add(Potion);

	FHD2DItemData Ether;
	Ether.ItemId = FName(TEXT("SolarDew"));
	Ether.DisplayName = FText::FromString(TEXT("Rosée Solaire"));
	Ether.Description = FText::FromString(TEXT("Restaure 30 PM à un allié."));
	Ether.HealSP = 30;
	Ether.Quantity = 3;
	Inventory.Add(Ether);

	FHD2DItemData PhoenixLeaf;
	PhoenixLeaf.ItemId = FName(TEXT("GoldenOlive"));
	PhoenixLeaf.DisplayName = FText::FromString(TEXT("Feuille d'Or"));
	PhoenixLeaf.Description = FText::FromString(TEXT("Ranime un allié KO avec 60 PV."));
	PhoenixLeaf.HealHP = 60;
	PhoenixLeaf.bRevives = true;
	PhoenixLeaf.Quantity = 2;
	Inventory.Add(PhoenixLeaf);

	UE_LOG(LogChronicles2DHD, Log, TEXT("Default HD-2D party initialized (%d heroes)."), PartyMembers.Num());
}

void UHD2DGameInstance::HealPartyFull()
{
	for (FHD2DCombatantData& Hero : PartyMembers)
	{
		Hero.Stats.CurrentHP = Hero.Stats.MaxHP;
		Hero.Stats.CurrentSP = Hero.Stats.MaxSP;
		Hero.BoostPoints = 1;
		Hero.bIsBroken = false;
		Hero.bIsDefending = false;
	}
}

void UHD2DGameInstance::GrantPartyRewards(int32 TotalXP, int32 TotalGold, TArray<FString>& OutLevelUpMessages)
{
	Gold += TotalGold;
	for (FHD2DCombatantData& Hero : PartyMembers)
	{
		if (Hero.Stats.CurrentHP <= 0)
		{
			Hero.Stats.CurrentHP = 1; // Revive with 1 HP after victory
		}

		Hero.Stats.Experience += TotalXP;
		while (Hero.Stats.Experience >= Hero.Stats.NextLevelXP)
		{
			Hero.Stats.Experience -= Hero.Stats.NextLevelXP;
			Hero.Stats.Level++;
			Hero.Stats.NextLevelXP = FMath::RoundToInt(Hero.Stats.NextLevelXP * 1.45f);
			Hero.Stats.MaxHP += 18;
			Hero.Stats.CurrentHP = Hero.Stats.MaxHP;
			Hero.Stats.MaxSP += 6;
			Hero.Stats.CurrentSP = Hero.Stats.MaxSP;
			Hero.Stats.Attack += 3;
			Hero.Stats.Defense += 2;
			Hero.Stats.MagicAttack += 3;
			Hero.Stats.MagicDefense += 2;
			Hero.Stats.Speed += 2;

			OutLevelUpMessages.Add(FString::Printf(TEXT("%s passe au niveau %d !"), *Hero.DisplayName.ToString(), Hero.Stats.Level));
		}
	}
}

void UHD2DGameInstance::AddItem(const FHD2DItemData& ItemToAdd)
{
	for (FHD2DItemData& Existing : Inventory)
	{
		if (Existing.ItemId == ItemToAdd.ItemId)
		{
			Existing.Quantity += FMath::Max(1, ItemToAdd.Quantity);
			return;
		}
	}
	Inventory.Add(ItemToAdd);
}

bool UHD2DGameInstance::ConsumeItem(FName ItemId, FHD2DItemData& OutConsumedItem)
{
	for (int32 i = 0; i < Inventory.Num(); ++i)
	{
		if (Inventory[i].ItemId == ItemId && Inventory[i].Quantity > 0)
		{
			OutConsumedItem = Inventory[i];
			Inventory[i].Quantity--;
			if (Inventory[i].Quantity <= 0)
			{
				Inventory.RemoveAt(i);
			}
			return true;
		}
	}
	return false;
}

bool UHD2DGameInstance::IsChestOpened(FName ChestId) const
{
	return OpenedChests.Contains(ChestId);
}

void UHD2DGameInstance::MarkChestOpened(FName ChestId)
{
	OpenedChests.Add(ChestId);
}

FHD2DCombatantData UHD2DGameInstance::CreateEnemyFromTemplate(FName EnemyId, int32 SuffixNumber) const
{
	FHD2DCombatantData Enemy;
	Enemy.CombatantId = EnemyId;
	Enemy.bIsEnemy = true;

	const FString Suffix = SuffixNumber > 0 ? FString::Printf(TEXT(" %c"), TEXT('A') + (SuffixNumber - 1)) : FString();

	if (EnemyId == FName(TEXT("Enemy_Goblin")))
	{
		Enemy.DisplayName = FText::FromString(TEXT("Gobelin Sylvestre") + Suffix);
		Enemy.Stats.Level = 2;
		Enemy.Stats.MaxHP = 125;
		Enemy.Stats.CurrentHP = 125;
		Enemy.Stats.Attack = 24;
		Enemy.Stats.Defense = 12;
		Enemy.Stats.MagicAttack = 14;
		Enemy.Stats.MagicDefense = 10;
		Enemy.Stats.Speed = 19;
		Enemy.MaxShieldPoints = 3;
		Enemy.CurrentShieldPoints = 3;
		Enemy.WeaponWeaknesses = { EHD2DWeaponType::Sword, EHD2DWeaponType::Bow };
		Enemy.ElementWeaknesses = { EHD2DElementType::Fire };
		Enemy.XPReward = 42;
		Enemy.GoldReward = 35;

		FHD2DSkillData Ambush;
		Ambush.SkillId = FName(TEXT("GoblinSlash"));
		Ambush.DisplayName = FText::FromString(TEXT("Coup Vicieux"));
		Ambush.PowerMultiplier = 1.25f;
		Ambush.HitCount = 1;
		Enemy.Skills.Add(Ambush);
	}
	else if (EnemyId == FName(TEXT("Enemy_Skeleton")))
	{
		Enemy.DisplayName = FText::FromString(TEXT("Chevalier Squelette") + Suffix);
		Enemy.Stats.Level = 3;
		Enemy.Stats.MaxHP = 175;
		Enemy.Stats.CurrentHP = 175;
		Enemy.Stats.Attack = 30;
		Enemy.Stats.Defense = 18;
		Enemy.Stats.MagicAttack = 16;
		Enemy.Stats.MagicDefense = 14;
		Enemy.Stats.Speed = 15;
		Enemy.MaxShieldPoints = 4;
		Enemy.CurrentShieldPoints = 4;
		Enemy.WeaponWeaknesses = { EHD2DWeaponType::Spear, EHD2DWeaponType::Staff };
		Enemy.ElementWeaknesses = { EHD2DElementType::Light };
		Enemy.XPReward = 65;
		Enemy.GoldReward = 55;

		FHD2DSkillData BoneCleave;
		BoneCleave.SkillId = FName(TEXT("BoneCleave"));
		BoneCleave.DisplayName = FText::FromString(TEXT("Lame Sépulcrale"));
		BoneCleave.PowerMultiplier = 1.3f;
		BoneCleave.bTargetsAll = true;
		Enemy.Skills.Add(BoneCleave);
	}
	else if (EnemyId == FName(TEXT("Enemy_SolarGolem")))
	{
		Enemy.DisplayName = FText::FromString(TEXT("Golem Solaire Antique") + Suffix);
		Enemy.Stats.Level = 5;
		Enemy.Stats.MaxHP = 360;
		Enemy.Stats.CurrentHP = 360;
		Enemy.Stats.Attack = 36;
		Enemy.Stats.Defense = 22;
		Enemy.Stats.MagicAttack = 28;
		Enemy.Stats.MagicDefense = 18;
		Enemy.Stats.Speed = 14;
		Enemy.MaxShieldPoints = 6;
		Enemy.CurrentShieldPoints = 6;
		Enemy.WeaponWeaknesses = { EHD2DWeaponType::Spear, EHD2DWeaponType::Dagger };
		Enemy.ElementWeaknesses = { EHD2DElementType::Ice, EHD2DElementType::Light };
		Enemy.XPReward = 180;
		Enemy.GoldReward = 200;

		FHD2DSkillData Quake;
		Quake.SkillId = FName(TEXT("SolarQuake"));
		Quake.DisplayName = FText::FromString(TEXT("Séisme Runique"));
		Quake.PowerMultiplier = 1.35f;
		Quake.bTargetsAll = true;
		Enemy.Skills.Add(Quake);
	}
	else // Default: Enemy_Slime
	{
		Enemy.CombatantId = FName(TEXT("Enemy_Slime"));
		Enemy.DisplayName = FText::FromString(TEXT("Slime d'Émeraude") + Suffix);
		Enemy.Stats.Level = 1;
		Enemy.Stats.MaxHP = 90;
		Enemy.Stats.CurrentHP = 90;
		Enemy.Stats.Attack = 18;
		Enemy.Stats.Defense = 10;
		Enemy.Stats.MagicAttack = 14;
		Enemy.Stats.MagicDefense = 12;
		Enemy.Stats.Speed = 13;
		Enemy.MaxShieldPoints = 2;
		Enemy.CurrentShieldPoints = 2;
		Enemy.WeaponWeaknesses = { EHD2DWeaponType::Sword, EHD2DWeaponType::Dagger };
		Enemy.ElementWeaknesses = { EHD2DElementType::Fire, EHD2DElementType::Ice };
		Enemy.XPReward = 28;
		Enemy.GoldReward = 22;
	}

	return Enemy;
}
