#include "UB_EnemyStrength.h"

#include "Campaign_Types.h"
#include "GameSettings.h"
#include "Overhead.h"
#include "Soldier_Create.h"
#include "Soldier_Init_List.h"

#include <algorithm>

namespace
{

/** Change of the stats of the enemies in percent, by difficulty level */
int StatChange(UINT8 const difficulty)
{
	switch (difficulty)
	{
		case DIF_LEVEL_EASY: return -10;
		case DIF_LEVEL_HARD: return +10;
		default:             return 0;
	}
}


/** No enemy goes below this level, unless he was at it or below before */
constexpr int MIN_LEVEL_AFTER_SHIFT = 2;
/** On easy the enemies go down this many levels at most */
constexpr int MAX_DECREASE = -2;


int Highest(std::vector<UINT8> const& levels)
{
	return levels.empty() ? 0 : *std::max_element(levels.begin(), levels.end());
}


/** The best level, or one below if only one merc has it, so that one strong
 * merc doesn't make all enemies weak */
int SecondHighestOfMercs(std::vector<UINT8> const& levels)
{
	int const highest = Highest(levels);
	return std::count(levels.begin(), levels.end(), highest) >= 2 ? highest : highest - 1;
}


/** The best level if more than two enemies have it, otherwise the next lower one */
int SecondHighestOfEnemies(std::vector<UINT8> const& levels)
{
	int const highest = Highest(levels);
	if (std::count(levels.begin(), levels.end(), highest) > 2) return highest;
	int second = 0;
	for (int const level : levels)
	{
		if (level < highest) second = std::max(second, level);
	}
	return second;
}

}


UINT8 UB::LocationModifier(SGPSector const& sector)
{
	// The underground levels only count where the original tells them apart
	switch (sector.AsByte())
	{
		case SEC_H7:  return 4;
		case SEC_H8:  return 8;
		case SEC_H9:  return 14;
		case SEC_H10:
		case SEC_I9:  return 12;
		case SEC_I10: return 16;
		// H11 has no value in the original. It is next to I11.
		case SEC_H11:
		case SEC_I11: return 19;
		case SEC_I12:
		case SEC_J11:
		case SEC_I13:
		case SEC_J12: return 22;
		case SEC_J13:
			switch (sector.z)
			{
				case 0:  return 26;
				case 1:  return 15;
				default: return 0;
			}
		case SEC_J14:
		case SEC_K14: return 35;
		case SEC_K15:
			switch (sector.z)
			{
				case 0:  return 30;
				case 1:  return 28;
				case 2:  return 35;
				default: return 0;
			}
		// K16 has no value in the original. It is next to K15.
		case SEC_K16: return 30;
		case SEC_L15:
			switch (sector.z)
			{
				case 2:
				case 3:  return 40;
				default: return 0;
			}
		default: return 0;
	}
}


INT8 UB::ScaleStat(INT8 const stat, UINT8 const difficulty)
{
	// The original rounds half away from zero: it adds 0.5, or subtracts it if
	// the change is negative, and then truncates.
	int const change = stat * StatChange(difficulty);
	int const rounded = (change + (change > 0 ? 50 : -50)) / 100;
	return static_cast<INT8>(std::clamp(stat + rounded, 0, 100));
}


void UB::ScaleStats(SOLDIERCREATE_STRUCT& pp, UINT8 const difficulty)
{
	if (pp.ubProfile != NO_PROFILE) return;

	pp.bAgility      = ScaleStat(pp.bAgility,      difficulty);
	pp.bDexterity    = ScaleStat(pp.bDexterity,    difficulty);
	pp.bLifeMax      = ScaleStat(pp.bLifeMax,      difficulty);
	pp.bLife         = pp.bLifeMax;
	pp.bMarksmanship = ScaleStat(pp.bMarksmanship, difficulty);
	pp.bStrength     = ScaleStat(pp.bStrength,     difficulty);
	pp.bWisdom       = ScaleStat(pp.bWisdom,       difficulty);
	pp.bLeadership   = ScaleStat(pp.bLeadership,   difficulty);
}


INT8 UB::ExpLevelShift(UINT8 const difficulty, std::vector<UINT8> const& mercs, std::vector<UINT8> const& enemies)
{
	if (enemies.empty()) return 0;

	switch (difficulty)
	{
		case DIF_LEVEL_EASY:
		{
			int const difference = SecondHighestOfMercs(mercs) - SecondHighestOfEnemies(enemies);
			return difference < 0 ? static_cast<INT8>(std::max(difference, MAX_DECREASE)) : 0;
		}

		case DIF_LEVEL_HARD:
			return Highest(mercs) > Highest(enemies) ? 1 : 0;

		default:
			// Only with mercs imported from Jagged Alliance 2, which this game can't do
			return 0;
	}
}


UINT8 UB::ShiftedExpLevel(UINT8 const old, INT8 const shift)
{
	int const level = old + shift;
	if (level > 10) return 10;
	if (level < 1) return 1;
	if (old > MIN_LEVEL_AFTER_SHIFT && level < MIN_LEVEL_AFTER_SHIFT) return MIN_LEVEL_AFTER_SHIFT;
	return static_cast<UINT8>(level);
}


void UB::ShiftEnemyExpLevels()
{
	if (NumEnemyInSector() == 0) return;

	// As in the original all active soldiers count, wherever the mercs are
	std::vector<UINT8> mercs;
	CFOR_EACH_IN_TEAM(s, OUR_TEAM) mercs.push_back(s->bExpLevel);
	std::vector<UINT8> enemies;
	CFOR_EACH_IN_TEAM(s, ENEMY_TEAM) enemies.push_back(s->bExpLevel);

	INT8 const shift = ExpLevelShift(gGameOptions.ubDifficultyLevel, mercs, enemies);
	if (shift == 0) return;

	// Unlike the original, soldiers who come back to the sector keep their level,
	// it has been shifted already
	std::vector<SOLDIERTYPE const*> restored;
	CFOR_EACH_SOLDIERINITNODE(i)
	{
		if (i->restored && i->pSoldier) restored.push_back(i->pSoldier);
	}
	FOR_EACH_IN_TEAM(s, ENEMY_TEAM)
	{
		if (std::find(restored.begin(), restored.end(), s) != restored.end()) continue;
		s->bExpLevel = ShiftedExpLevel(s->bExpLevel, shift);
	}
}
