#pragma once

#include "JA2Types.h"
#include "Types.h"

#include <vector>

/** The squad of a new Unfinished Business game doesn't arrive by helicopter in
 * Omerta, it starts at the crash site in H7. */
namespace UB
{
	// These belong to the map of H7. They don't follow the start sector in game.json.
	constexpr SGPSector CRASH_SITE_SECTOR{7, 8, 0};
	/** Where the view starts */
	constexpr INT16 CRASH_SITE_VIEW_GRIDNO = 15427;
	/** One tile per merc. The original game lists a seventh one, 15272, but never
	 * hands it out. */
	constexpr INT16 CRASH_SITE_GRIDNOS[] = {14947, 15584, 15754, 16232, 16067, 16230};
	/** For everybody who comes after that */
	constexpr INT16 CRASH_SITE_SPARE_GRIDNO = 16233;

	/** Version of the Unfinished Business data in the saved game states.
	 * 2: Without income, militia and the web sites of Arulco.
	 * 3: With the attacks of the strategic AI.
	 * 4: With the main quest.
	 * 5: With the sectors the player has liberated.
	 * 6: With Morris' note.
	 * 7: With the video of the helicopter crash.
	 * 8: With the profiles and items of Unfinished Business.
	 * 9: With the account at M.E.R.C. from the start.
	 * 10: With the mails of Unfinished Business.
	 * 11: With the facts 400-431 in the NPC scripts, the NPC actions and the
	 *     delayed merc quotes.
	 *
	 * From 11 on, saves stay readable: a later version comes with a step of
	 * UB::MigrateLoadedState() and a default for each new key. */
	constexpr int32_t STATE_VERSION = 11;
	/** Saves of older versions are refused. Their scripts lack the facts of
	 * Unfinished Business. */
	constexpr int32_t OLDEST_READABLE_STATE_VERSION = 11;
	constexpr char STATE_VERSION_KEY[] = "ub.version";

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
