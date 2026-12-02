#include "Combat/HD2DBattleManager.h"
#include "Core/HD2DGameInstance.h"
#include "Chronicles2DHD.h"

void UHD2DBattleManager::StartBattle(UHD2DGameInstance* InGameInstance, const TArray<FName>& EnemyIds)
{
	GameInstance = InGameInstance;
	if (!GameInstance)
	{
		return;
	}

	Enemies.Empty();
	BattleLog.Empty();
	TurnOrder.Empty();
	RoundNumber = 1;
	PendingBoostLevel = 0;
	SelectedEnemyIndex = 0;
	bIsBattleActive = true;
	bWaitingForPlayerInput = false;

	// Count duplicate enemy types to assign A/B/C suffixes
	TMap<FName, int32> TypeTotals;
	for (const FName& Id : EnemyIds)
	{
		TypeTotals.FindOrAdd(Id)++;
	}

	TMap<FName, int32> SeenCounts;
	for (const FName& Id : EnemyIds)
	{
		const int32 Total = TypeTotals[Id];
		const int32 Suffix = (Total > 1) ? (++SeenCounts.FindOrAdd(Id)) : 0;
		Enemies.Add(GameInstance->CreateEnemyFromTemplate(Id, Suffix));
	}

	if (Enemies.Num() == 0)
	{
		Enemies.Add(GameInstance->CreateEnemyFromTemplate(FName(TEXT("Enemy_Slime")), 0));
	}

	// Reset battle-scoped hero flags
	for (FHD2DCombatantData& Hero : GameInstance->PartyMembers)
	{
		Hero.BoostPoints = FMath::Clamp(Hero.BoostPoints, 1, Hero.MaxBoostPoints);
		Hero.bIsDefending = false;
		Hero.bIsBroken = false;
		Hero.bSkippedBoostGainThisTurn = false;
	}

	PushLog(TEXT("Des ennemis surgissent dans la clairière !"));
	BuildRoundTurnOrder();
	AdvanceToNextTurn();
}

void UHD2DBattleManager::AdjustBoostLevel(int32 Delta)
{
	if (!IsWaitingForPlayerInput() || !GameInstance)
	{
		return;
	}

	const int32 HeroIdx = GetActiveHeroIndex();
	if (!GameInstance->PartyMembers.IsValidIndex(HeroIdx))
	{
		return;
	}

	const int32 MaxSpendable = FMath::Min(3, GameInstance->PartyMembers[HeroIdx].BoostPoints);
	PendingBoostLevel = FMath::Clamp(PendingBoostLevel + Delta, 0, MaxSpendable);
	OnBattleUpdated.Broadcast();
}

void UHD2DBattleManager::SelectTargetEnemy(int32 NewTargetIndex)
{
	if (Enemies.IsValidIndex(NewTargetIndex) && Enemies[NewTargetIndex].IsAlive())
	{
		SelectedEnemyIndex = NewTargetIndex;
		OnBattleUpdated.Broadcast();
	}
}

bool UHD2DBattleManager::ExecuteAttack(int32 TargetEnemyIndex)
{
	if (!IsWaitingForPlayerInput() || !GameInstance)
	{
		return false;
	}

	const int32 HeroIdx = GetActiveHeroIndex();
	if (!GameInstance->PartyMembers.IsValidIndex(HeroIdx))
	{
		return false;
	}

	if (!Enemies.IsValidIndex(TargetEnemyIndex) || !Enemies[TargetEnemyIndex].IsAlive())
	{
		EnsureValidSelectedEnemy();
		TargetEnemyIndex = SelectedEnemyIndex;
	}
	if (!Enemies.IsValidIndex(TargetEnemyIndex) || !Enemies[TargetEnemyIndex].IsAlive())
	{
		return false;
	}

	FHD2DCombatantData& Hero = GameInstance->PartyMembers[HeroIdx];
	const int32 SpentBP = FMath::Min(PendingBoostLevel, Hero.BoostPoints);
	Hero.BoostPoints -= SpentBP;
	Hero.bSkippedBoostGainThisTurn = (SpentBP > 0);
	PendingBoostLevel = 0;

	const int32 TotalHits = 1 + SpentBP;
	PushLog(FString::Printf(TEXT("%s attaque %s (%s%s) !"),
		*Hero.DisplayName.ToString(),
		*Enemies[TargetEnemyIndex].DisplayName.ToString(),
		*WeaponToShortLabel(Hero.DefaultWeapon),
		SpentBP > 0 ? *FString::Printf(TEXT(" x%d BOOST"), TotalHits) : TEXT("")));

	ApplyDamageToEnemy(Hero, Enemies[TargetEnemyIndex], 1.0f, TotalHits, Hero.DefaultWeapon, EHD2DElementType::None, false);

	bWaitingForPlayerInput = false;
	if (!CheckBattleEnd())
	{
		CurrentTurnCursor++;
		AdvanceToNextTurn();
	}
	return true;
}

bool UHD2DBattleManager::ExecuteSkill(int32 SkillIndex, int32 TargetIndex)
{
	if (!IsWaitingForPlayerInput() || !GameInstance)
	{
		return false;
	}

	const int32 HeroIdx = GetActiveHeroIndex();
	if (!GameInstance->PartyMembers.IsValidIndex(HeroIdx))
	{
		return false;
	}

	FHD2DCombatantData& Hero = GameInstance->PartyMembers[HeroIdx];
	if (!Hero.Skills.IsValidIndex(SkillIndex))
	{
		return false;
	}

	const FHD2DSkillData& Skill = Hero.Skills[SkillIndex];
	if (Hero.Stats.CurrentSP < Skill.SPCost)
	{
		PushLog(FString::Printf(TEXT("PM insuffisants pour %s (%d PM requis)."), *Skill.DisplayName.ToString(), Skill.SPCost));
		OnBattleUpdated.Broadcast();
		return false;
	}

	const int32 SpentBP = FMath::Min(PendingBoostLevel, Hero.BoostPoints);
	Hero.BoostPoints -= SpentBP;
	Hero.bSkippedBoostGainThisTurn = (SpentBP > 0);
	Hero.Stats.CurrentSP -= Skill.SPCost;
	PendingBoostLevel = 0;

	const float BoostMultiplier = 1.0f + (SpentBP * 0.45f);

	PushLog(FString::Printf(TEXT("%s lance %s%s !"),
		*Hero.DisplayName.ToString(),
		*Skill.DisplayName.ToString(),
		SpentBP > 0 ? *FString::Printf(TEXT(" [BOOST +%d]"), SpentBP) : TEXT("")));

	if (Skill.bIsHealing)
	{
		const int32 HealAmount = FMath::RoundToInt((Hero.Stats.MagicAttack * 1.9f + 25.0f) * Skill.PowerMultiplier * BoostMultiplier);
		if (Skill.bTargetsAll)
		{
			for (FHD2DCombatantData& Ally : GameInstance->PartyMembers)
			{
				if (Ally.IsAlive())
				{
					Ally.Stats.CurrentHP = FMath::Min(Ally.Stats.MaxHP, Ally.Stats.CurrentHP + HealAmount);
				}
			}
			PushLog(FString::Printf(TEXT("Toute l'équipe récupère +%d PV !"), HealAmount));
		}
		else if (GameInstance->PartyMembers.IsValidIndex(TargetIndex) && GameInstance->PartyMembers[TargetIndex].IsAlive())
		{
			FHD2DCombatantData& Ally = GameInstance->PartyMembers[TargetIndex];
			Ally.Stats.CurrentHP = FMath::Min(Ally.Stats.MaxHP, Ally.Stats.CurrentHP + HealAmount);
			PushLog(FString::Printf(TEXT("%s récupère +%d PV !"), *Ally.DisplayName.ToString(), HealAmount));
		}
	}
	else if (Skill.bTargetsAll)
	{
		for (FHD2DCombatantData& Enemy : Enemies)
		{
			if (Enemy.IsAlive())
			{
				ApplyDamageToEnemy(Hero, Enemy, Skill.PowerMultiplier * BoostMultiplier, Skill.HitCount, Skill.WeaponType, Skill.ElementType, Skill.bIsMagical);
			}
		}
	}
	else
	{
		if (!Enemies.IsValidIndex(TargetIndex) || !Enemies[TargetIndex].IsAlive())
		{
			EnsureValidSelectedEnemy();
			TargetIndex = SelectedEnemyIndex;
		}
		if (Enemies.IsValidIndex(TargetIndex) && Enemies[TargetIndex].IsAlive())
		{
			ApplyDamageToEnemy(Hero, Enemies[TargetIndex], Skill.PowerMultiplier * BoostMultiplier, Skill.HitCount, Skill.WeaponType, Skill.ElementType, Skill.bIsMagical);
		}
	}

	bWaitingForPlayerInput = false;
	if (!CheckBattleEnd())
	{
		CurrentTurnCursor++;
		AdvanceToNextTurn();
	}
	return true;
}

bool UHD2DBattleManager::ExecuteItem(FName ItemId, int32 TargetPartyIndex)
{
	if (!IsWaitingForPlayerInput() || !GameInstance)
	{
		return false;
	}

	const int32 HeroIdx = GetActiveHeroIndex();
	if (!GameInstance->PartyMembers.IsValidIndex(HeroIdx))
	{
		return false;
	}

	// Default target: lowest HP alive ally (or KO ally if reviving)
	FHD2DItemData UsedItem;
	if (!GameInstance->ConsumeItem(ItemId, UsedItem))
	{
		PushLog(TEXT("Objet indisponible."));
		OnBattleUpdated.Broadcast();
		return false;
	}

	if (!GameInstance->PartyMembers.IsValidIndex(TargetPartyIndex))
	{
		TargetPartyIndex = HeroIdx;
		float LowestRatio = 2.0f;
		for (int32 i = 0; i < GameInstance->PartyMembers.Num(); ++i)
		{
			const FHD2DCombatantData& Member = GameInstance->PartyMembers[i];
			if (UsedItem.bRevives && !Member.IsAlive())
			{
				TargetPartyIndex = i;
				break;
			}
			if (Member.IsAlive())
			{
				const float Ratio = static_cast<float>(Member.Stats.CurrentHP) / FMath::Max(1, Member.Stats.MaxHP);
				if (Ratio < LowestRatio)
				{
					LowestRatio = Ratio;
					TargetPartyIndex = i;
				}
			}
		}
	}

	FHD2DCombatantData& Target = GameInstance->PartyMembers[TargetPartyIndex];
	if (UsedItem.bRevives && !Target.IsAlive())
	{
		Target.Stats.CurrentHP = FMath::Clamp(UsedItem.HealHP, 1, Target.Stats.MaxHP);
		PushLog(FString::Printf(TEXT("%s utilise %s : %s est ranimé avec %d PV !"),
			*GameInstance->PartyMembers[HeroIdx].DisplayName.ToString(),
			*UsedItem.DisplayName.ToString(),
			*Target.DisplayName.ToString(),
			Target.Stats.CurrentHP));
	}
	else
	{
		if (UsedItem.HealHP > 0)
		{
			Target.Stats.CurrentHP = FMath::Min(Target.Stats.MaxHP, Target.Stats.CurrentHP + UsedItem.HealHP);
		}
		if (UsedItem.HealSP > 0)
		{
			Target.Stats.CurrentSP = FMath::Min(Target.Stats.MaxSP, Target.Stats.CurrentSP + UsedItem.HealSP);
		}
		PushLog(FString::Printf(TEXT("%s utilise %s sur %s !"),
			*GameInstance->PartyMembers[HeroIdx].DisplayName.ToString(),
			*UsedItem.DisplayName.ToString(),
			*Target.DisplayName.ToString()));
	}

	PendingBoostLevel = 0;
	bWaitingForPlayerInput = false;
	CurrentTurnCursor++;
	AdvanceToNextTurn();
	return true;
}

bool UHD2DBattleManager::ExecuteDefend()
{
	if (!IsWaitingForPlayerInput() || !GameInstance)
	{
		return false;
	}

	const int32 HeroIdx = GetActiveHeroIndex();
	if (!GameInstance->PartyMembers.IsValidIndex(HeroIdx))
	{
		return false;
	}

	FHD2DCombatantData& Hero = GameInstance->PartyMembers[HeroIdx];
	Hero.bIsDefending = true;
	Hero.bSkippedBoostGainThisTurn = false;
	PendingBoostLevel = 0;

	PushLog(FString::Printf(TEXT("%s se met en garde (dégâts subis réduits de 50%%)."), *Hero.DisplayName.ToString()));

	bWaitingForPlayerInput = false;
	CurrentTurnCursor++;
	AdvanceToNextTurn();
	return true;
}

bool UHD2DBattleManager::ExecuteFlee()
{
	if (!IsWaitingForPlayerInput())
	{
		return false;
	}

	if (FMath::FRand() < 0.72f)
	{
		PushLog(TEXT("L'équipe prend la fuite avec succès !"));
		FinishBattle(true, true);
	}
	else
	{
		PushLog(TEXT("Impossible de fuir ! Les ennemis bloquent le passage."));
		PendingBoostLevel = 0;
		bWaitingForPlayerInput = false;
		CurrentTurnCursor++;
		AdvanceToNextTurn();
	}
	return true;
}

int32 UHD2DBattleManager::GetActiveHeroIndex() const
{
	if (TurnOrder.IsValidIndex(CurrentTurnCursor) && !TurnOrder[CurrentTurnCursor].bIsEnemy)
	{
		return TurnOrder[CurrentTurnCursor].Index;
	}
	return INDEX_NONE;
}

TArray<FString> UHD2DBattleManager::GetTurnOrderNames() const
{
	TArray<FString> Result;
	if (!GameInstance)
	{
		return Result;
	}

	for (int32 i = CurrentTurnCursor; i < TurnOrder.Num(); ++i)
	{
		const FTurnSlot& Slot = TurnOrder[i];
		if (Slot.bIsEnemy && Enemies.IsValidIndex(Slot.Index) && Enemies[Slot.Index].IsAlive())
		{
			Result.Add(FString::Printf(TEXT("[E] %s"), *Enemies[Slot.Index].DisplayName.ToString()));
		}
		else if (!Slot.bIsEnemy && GameInstance->PartyMembers.IsValidIndex(Slot.Index) && GameInstance->PartyMembers[Slot.Index].IsAlive())
		{
			Result.Add(GameInstance->PartyMembers[Slot.Index].DisplayName.ToString());
		}
	}
	return Result;
}

void UHD2DBattleManager::BuildRoundTurnOrder()
{
	TurnOrder.Empty();
	CurrentTurnCursor = 0;

	if (!GameInstance)
	{
		return;
	}

	// Start-of-round updates: BP gain, defend reset, broken enemy shield recovery
	for (int32 i = 0; i < GameInstance->PartyMembers.Num(); ++i)
	{
		FHD2DCombatantData& Hero = GameInstance->PartyMembers[i];
		Hero.bIsDefending = false;
		if (Hero.IsAlive())
		{
			if (RoundNumber > 1 && !Hero.bSkippedBoostGainThisTurn)
			{
				Hero.BoostPoints = FMath::Min(Hero.MaxBoostPoints, Hero.BoostPoints + 1);
			}
			Hero.bSkippedBoostGainThisTurn = false;

			FTurnSlot Slot;
			Slot.bIsEnemy = false;
			Slot.Index = i;
			Slot.Speed = Hero.Stats.Speed + FMath::RandRange(0, 3);
			TurnOrder.Add(Slot);
		}
	}

	for (int32 i = 0; i < Enemies.Num(); ++i)
	{
		FHD2DCombatantData& Enemy = Enemies[i];
		if (Enemy.IsAlive())
		{
			if (Enemy.bIsBroken)
			{
				Enemy.bIsBroken = false;
				Enemy.CurrentShieldPoints = Enemy.MaxShieldPoints;
				PushLog(FString::Printf(TEXT("%s récupère sa garde (%d boucliers)."), *Enemy.DisplayName.ToString(), Enemy.MaxShieldPoints));
			}

			FTurnSlot Slot;
			Slot.bIsEnemy = true;
			Slot.Index = i;
			Slot.Speed = Enemy.Stats.Speed + FMath::RandRange(0, 3);
			TurnOrder.Add(Slot);
		}
	}

	TurnOrder.Sort([](const FTurnSlot& A, const FTurnSlot& B)
	{
		return A.Speed > B.Speed;
	});
}

void UHD2DBattleManager::AdvanceToNextTurn()
{
	if (!bIsBattleActive || !GameInstance)
	{
		return;
	}

	while (bIsBattleActive)
	{
		if (CurrentTurnCursor >= TurnOrder.Num())
		{
			RoundNumber++;
			BuildRoundTurnOrder();
			if (TurnOrder.Num() == 0)
			{
				FinishBattle(false, false);
				return;
			}
		}

		const FTurnSlot& Slot = TurnOrder[CurrentTurnCursor];
		FHD2DCombatantData* Actor = GetCombatant(Slot);
		if (!Actor || !Actor->IsAlive())
		{
			CurrentTurnCursor++;
			continue;
		}

		if (Slot.bIsEnemy)
		{
			if (Actor->bIsBroken)
			{
				PushLog(FString::Printf(TEXT("%s est BRISE et perd son tour !"), *Actor->DisplayName.ToString()));
				CurrentTurnCursor++;
				continue;
			}

			ExecuteEnemyTurn(Slot.Index);
			if (CheckBattleEnd())
			{
				return;
			}
			CurrentTurnCursor++;
		}
		else
		{
			PendingBoostLevel = 0;
			EnsureValidSelectedEnemy();
			bWaitingForPlayerInput = true;
			OnBattleUpdated.Broadcast();
			return;
		}
	}
}

void UHD2DBattleManager::ExecuteEnemyTurn(int32 EnemyIndex)
{
	if (!GameInstance || !Enemies.IsValidIndex(EnemyIndex))
	{
		return;
	}

	FHD2DCombatantData& Enemy = Enemies[EnemyIndex];

	TArray<int32> LivingHeroes;
	for (int32 i = 0; i < GameInstance->PartyMembers.Num(); ++i)
	{
		if (GameInstance->PartyMembers[i].IsAlive())
		{
			LivingHeroes.Add(i);
		}
	}
	if (LivingHeroes.Num() == 0)
	{
		return;
	}

	// 40% chance to use a special skill if available
	if (Enemy.Skills.Num() > 0 && FMath::FRand() < 0.40f)
	{
		const FHD2DSkillData& Skill = Enemy.Skills[FMath::RandRange(0, Enemy.Skills.Num() - 1)];
		PushLog(FString::Printf(TEXT("%s déchaîne %s !"), *Enemy.DisplayName.ToString(), *Skill.DisplayName.ToString()));

		if (Skill.bTargetsAll)
		{
			for (int32 HeroIdx : LivingHeroes)
			{
				ApplyDamageToHero(Enemy, GameInstance->PartyMembers[HeroIdx], Skill.PowerMultiplier * 0.78f, Skill.bIsMagical);
			}
		}
		else
		{
			const int32 TargetIdx = LivingHeroes[FMath::RandRange(0, LivingHeroes.Num() - 1)];
			ApplyDamageToHero(Enemy, GameInstance->PartyMembers[TargetIdx], Skill.PowerMultiplier, Skill.bIsMagical);
		}
	}
	else
	{
		const int32 TargetIdx = LivingHeroes[FMath::RandRange(0, LivingHeroes.Num() - 1)];
		PushLog(FString::Printf(TEXT("%s attaque %s !"),
			*Enemy.DisplayName.ToString(),
			*GameInstance->PartyMembers[TargetIdx].DisplayName.ToString()));
		ApplyDamageToHero(Enemy, GameInstance->PartyMembers[TargetIdx], 1.0f, false);
	}
}

void UHD2DBattleManager::ApplyDamageToEnemy(FHD2DCombatantData& Attacker, FHD2DCombatantData& Target, float Multiplier, int32 Hits, EHD2DWeaponType Weapon, EHD2DElementType Element, bool bMagical)
{
	const bool bWeakWeapon = (Weapon != EHD2DWeaponType::None) && Target.WeaponWeaknesses.Contains(Weapon);
	const bool bWeakElement = (Element != EHD2DElementType::None) && Target.ElementWeaknesses.Contains(Element);
	const bool bHitWeakness = bWeakWeapon || bWeakElement;

	if (bWeakWeapon)
	{
		Target.RevealedWeaponWeaknesses.AddUnique(Weapon);
	}
	if (bWeakElement)
	{
		Target.RevealedElementWeaknesses.AddUnique(Element);
	}

	int32 TotalDamage = 0;
	bool bJustBroke = false;

	for (int32 Hit = 0; Hit < FMath::Max(1, Hits); ++Hit)
	{
		const float AtkStat = bMagical ? static_cast<float>(Attacker.Stats.MagicAttack) : static_cast<float>(Attacker.Stats.Attack);
		const float DefStat = bMagical ? static_cast<float>(Target.Stats.MagicDefense) : static_cast<float>(Target.Stats.Defense);

		float BaseDmg = FMath::Max(5.0f, (AtkStat * 1.65f) - (DefStat * 0.75f)) * Multiplier;
		if (Target.bIsBroken)
		{
			BaseDmg *= 2.0f;
		}
		else if (bHitWeakness)
		{
			BaseDmg *= 1.35f;
		}

		BaseDmg *= FMath::FRandRange(0.92f, 1.08f);
		const int32 HitDamage = FMath::Max(1, FMath::RoundToInt(BaseDmg));
		Target.Stats.CurrentHP = FMath::Max(0, Target.Stats.CurrentHP - HitDamage);
		TotalDamage += HitDamage;

		if (bHitWeakness && !Target.bIsBroken && Target.CurrentShieldPoints > 0)
		{
			Target.CurrentShieldPoints = FMath::Max(0, Target.CurrentShieldPoints - 1);
			if (Target.CurrentShieldPoints == 0)
			{
				Target.bIsBroken = true;
				bJustBroke = true;
			}
		}
	}

	FString Detail = FString::Printf(TEXT("  -> %s subit %d dégâts%s%s."),
		*Target.DisplayName.ToString(),
		TotalDamage,
		bHitWeakness ? TEXT(" [FAIBLESSE!]") : TEXT(""),
		bJustBroke ? TEXT(" >>> BREAK ! <<<") : TEXT(""));
	PushLog(Detail);

	if (!Target.IsAlive())
	{
		PushLog(FString::Printf(TEXT("  %s est vaincu !"), *Target.DisplayName.ToString()));
	}
}

void UHD2DBattleManager::ApplyDamageToHero(FHD2DCombatantData& Attacker, FHD2DCombatantData& Target, float Multiplier, bool bMagical)
{
	const float AtkStat = bMagical ? static_cast<float>(Attacker.Stats.MagicAttack) : static_cast<float>(Attacker.Stats.Attack);
	const float DefStat = bMagical ? static_cast<float>(Target.Stats.MagicDefense) : static_cast<float>(Target.Stats.Defense);

	float BaseDmg = FMath::Max(4.0f, (AtkStat * 1.45f) - (DefStat * 0.72f)) * Multiplier;
	if (Target.bIsDefending)
	{
		BaseDmg *= 0.5f;
	}
	BaseDmg *= FMath::FRandRange(0.92f, 1.08f);

	const int32 FinalDmg = FMath::Max(1, FMath::RoundToInt(BaseDmg));
	Target.Stats.CurrentHP = FMath::Max(0, Target.Stats.CurrentHP - FinalDmg);

	PushLog(FString::Printf(TEXT("  -> %s subit %d dégâts%s."),
		*Target.DisplayName.ToString(),
		FinalDmg,
		Target.IsAlive() ? TEXT("") : TEXT(" (KO !)")));
}

bool UHD2DBattleManager::CheckBattleEnd()
{
	bool bAnyEnemyAlive = false;
	for (const FHD2DCombatantData& Enemy : Enemies)
	{
		if (Enemy.IsAlive())
		{
			bAnyEnemyAlive = true;
			break;
		}
	}

	if (!bAnyEnemyAlive)
	{
		FinishBattle(true, false);
		return true;
	}

	bool bAnyHeroAlive = false;
	if (GameInstance)
	{
		for (const FHD2DCombatantData& Hero : GameInstance->PartyMembers)
		{
			if (Hero.IsAlive())
			{
				bAnyHeroAlive = true;
				break;
			}
		}
	}

	if (!bAnyHeroAlive)
	{
		FinishBattle(false, false);
		return true;
	}

	return false;
}

void UHD2DBattleManager::FinishBattle(bool bPlayerWon, bool bFled)
{
	bIsBattleActive = false;
	bWaitingForPlayerInput = false;

	if (bPlayerWon && !bFled && GameInstance)
	{
		int32 TotalXP = 0;
		int32 TotalGold = 0;
		for (const FHD2DCombatantData& Enemy : Enemies)
		{
			TotalXP += Enemy.XPReward;
			TotalGold += Enemy.GoldReward;
		}

		TArray<FString> LevelUpMsgs;
		GameInstance->GrantPartyRewards(TotalXP, TotalGold, LevelUpMsgs);
		PushLog(FString::Printf(TEXT("VICTOIRE ! +%d XP, +%d Or !"), TotalXP, TotalGold));
		for (const FString& Msg : LevelUpMsgs)
		{
			PushLog(Msg);
		}
	}
	else if (!bPlayerWon)
	{
		PushLog(TEXT("Toute l'équipe a été vaincue... Retour au sanctuaire de Valdor."));
		if (GameInstance)
		{
			GameInstance->HealPartyFull();
		}
	}

	OnBattleUpdated.Broadcast();
	OnBattleEnded.Broadcast(bPlayerWon);
}

void UHD2DBattleManager::PushLog(const FString& Message)
{
	BattleLog.Add(Message);
	if (BattleLog.Num() > 6)
	{
		BattleLog.RemoveAt(0);
	}
	UE_LOG(LogChronicles2DHD, Log, TEXT("[Battle] %s"), *Message);
}

void UHD2DBattleManager::EnsureValidSelectedEnemy()
{
	if (Enemies.IsValidIndex(SelectedEnemyIndex) && Enemies[SelectedEnemyIndex].IsAlive())
	{
		return;
	}

	for (int32 i = 0; i < Enemies.Num(); ++i)
	{
		if (Enemies[i].IsAlive())
		{
			SelectedEnemyIndex = i;
			return;
		}
	}
	SelectedEnemyIndex = 0;
}

FHD2DCombatantData* UHD2DBattleManager::GetCombatant(const FTurnSlot& Slot)
{
	if (Slot.bIsEnemy)
	{
		return Enemies.IsValidIndex(Slot.Index) ? &Enemies[Slot.Index] : nullptr;
	}
	if (GameInstance && GameInstance->PartyMembers.IsValidIndex(Slot.Index))
	{
		return &GameInstance->PartyMembers[Slot.Index];
	}
	return nullptr;
}

FString UHD2DBattleManager::WeaponToShortLabel(EHD2DWeaponType Weapon)
{
	switch (Weapon)
	{
	case EHD2DWeaponType::Sword:  return TEXT("Épée");
	case EHD2DWeaponType::Spear:  return TEXT("Lance");
	case EHD2DWeaponType::Bow:    return TEXT("Arc");
	case EHD2DWeaponType::Staff:  return TEXT("Bâton");
	case EHD2DWeaponType::Dagger: return TEXT("Dague");
	default:                      return TEXT("-");
	}
}

FString UHD2DBattleManager::ElementToShortLabel(EHD2DElementType Element)
{
	switch (Element)
	{
	case EHD2DElementType::Fire:      return TEXT("Feu");
	case EHD2DElementType::Ice:       return TEXT("Glace");
	case EHD2DElementType::Lightning: return TEXT("Foudre");
	case EHD2DElementType::Light:     return TEXT("Lumière");
	case EHD2DElementType::Dark:      return TEXT("Ombre");
	default:                          return TEXT("-");
	}
}
