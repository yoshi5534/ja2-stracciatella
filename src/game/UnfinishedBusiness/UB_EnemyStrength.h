#pragma once

#include "Types.h"

#include <vector>

struct SOLDIERCREATE_STRUCT;

/** How strong the enemies of Unfinished Business are (PATCH136 of the original). */
namespace UB
{
	/** Shares of the difficulty modifier of a soldier, in place of those of
	 * Jagged Alliance 2 (30 and 20). The progress keeps its 50. */
	constexpr int LOCATION_FACTOR   = 40;
	constexpr int DIFFICULTY_FACTOR = 10;

	/** How hard the enemies of a sector are, from 0 to LOCATION_FACTOR. It
	 * replaces the distance to the palace of Jagged Alliance 2. 0 outside the campaign. */
	UINT8 LocationModifier(SGPSector const& sector);

	/** A stat of an enemy, 10% less on easy and 10% more on hard, from 0 to 100. */
	INT8 ScaleStat(INT8 stat, UINT8 difficulty);

	/** Scale the stats the original scales with ScaleStat(): agility, dexterity,
	 * life, marksmanship, strength, wisdom and leadership. Soldiers with a
	 * profile stay as they are. Call it once per soldier. */
	void ScaleStats(SOLDIERCREATE_STRUCT& pp, UINT8 difficulty);

	/** By how many levels all enemies of a sector change, given the experience
	 * levels of the player's team and of the enemies: on easy down towards the
	 * mercs (at most 2), on hard up by 1 if the best merc is better than the best
	 * enemy. 0 without enemies. */
	INT8 ExpLevelShift(UINT8 difficulty, std::vector<UINT8> const& mercs, std::vector<UINT8> const& enemies);

	/** The experience level after the shift, from 1 to 10. Who was above 2 stays at 2 at least. */
	UINT8 ShiftedExpLevel(UINT8 old, INT8 shift);

	/** Shift the experience levels of the enemies of the sector that has been
	 * loaded, see ExpLevelShift(). Enemies who come back to the sector from its
	 * temp file keep theirs: each enemy is shifted only once. */
	void ShiftEnemyExpLevels();
}
