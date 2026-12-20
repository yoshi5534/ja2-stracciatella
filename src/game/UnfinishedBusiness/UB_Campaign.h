#pragma once

#include "Types.h"

#include <array>
#include <span>
#include <vector>

/** The enemies of Unfinished Business and how far the player has got.
 *
 * There is no strategic AI with garrisons and patrols. Every sector starts with
 * its own soldiers, and progress depends only on the sectors the player owns. */
namespace UB
{
	/** From base up to, but not including, base + random. Always base if random is 0. */
	struct EnemyRange
	{
		UINT8 base;
		UINT8 random;
	};

	/** Enemies of a sector at the start of a game. The index is the difficulty level - 1. */
	struct SectorEnemies
	{
		SGPSector sector;
		std::array<EnemyRange, 3> admins;
		std::array<EnemyRange, 3> troops;
		std::array<EnemyRange, 3> elites;
	};

	/** The sectors on the surface. Those below are in strategic-map-underground-sectors.json. */
	std::span<SectorEnemies const> SurfaceEnemies();

	/** Put the enemies of a new game into the sectors on the surface. */
	void InitSurfaceEnemies();

	/** The sectors that count for the progress, in the order of the campaign. */
	std::span<SGPSector const> CampaignOrder();

	/** Progress in percent when the player owns the given sectors. Only the one
	 * that comes last in the campaign counts. */
	UINT8 ProgressFor(std::vector<SGPSector> const& owned);

	/** Remember whether the player owns a sector. As in the original game this does
	 * nothing while there are enemies in the sector, or if it doesn't count for the
	 * progress. Either way the strategic AI learns of it, see NoteOwnerChanged(). */
	void SetSectorOwned(SGPSector const& sector, bool owned);

	/** Has the player ever taken this sector of CampaignOrder() with no enemies
	 * left in it? It stays so when the enemies take it back. */
	bool WasSectorLiberated(SGPSector const& sector);

	/** The sectors of CampaignOrder() that the player owns. */
	std::vector<SGPSector> OwnedSectors();

	/** Progress of the running game in percent. */
	UINT8 CampaignProgress();

	/** Can mercs arrive in this sector? Nobody flies them in, so it has to be a
	 * passable sector on the surface that belongs to the player. */
	bool CanArriveIn(SGPSector const& sector);
}
