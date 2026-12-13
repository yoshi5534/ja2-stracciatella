#pragma once

#include "JA2Types.h"
#include "Types.h"

#include <vector>

/** The squad of a new Unfinished Business game doesn't arrive by helicopter in
 * Omerta, it starts at the crash site in H7. */
namespace UB
{
	/** Version of the Unfinished Business data in the saved game states. */
	constexpr int32_t STATE_VERSION = 1;

	/** The first tile of the crash site that is not taken yet.
	 *
	 * When all are taken it is the same spare tile for everybody, and the mercs
	 * spread out around it when they enter the sector. */
	INT16 PickCrashGridNo(std::vector<INT16> const& taken);

	/** Let a merc who was hired before the game started arrive on a tile of the
	 * crash site that no other merc of the team uses. */
	void PlaceAtCrashSite(SOLDIERTYPE& s);

	/** Start playing at the crash site, once the squad has arrived there.
	 * Takes the place of the helicopter flight. */
	void BeginAtCrashSite();

	/** Set up the Unfinished Business data in the game states of a new game. */
	void InitNewGameState();
}
