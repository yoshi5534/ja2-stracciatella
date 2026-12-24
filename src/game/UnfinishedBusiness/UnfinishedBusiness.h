#pragma once

#include "Types.h"

#include <string_theory/string>

#include <utility>
#include <vector>

class SavedGameStates;
struct SOLDIERTYPE;

/** Everything specific to the Unfinished Business campaign. */
namespace UB
{
	/** The only place in C++ that knows the id of the Unfinished Business mod. */
	constexpr char MOD_ID[] = "unfinished-business";

	using ModList = std::vector<std::pair<ST::string, ST::string>>;

	/** Is the Unfinished Business mod part of the given mod list? */
	bool IsEnabledIn(ModList const& mods);

	/** Is Unfinished Business active in the running game? */
	bool IsActive();

	/** Can a game saved with the given mods be loaded?
	 *
	 * The campaigns don't share their maps and quests, so each one only loads its
	 * own saves. Old saves have no mod list, they belong to Jagged Alliance 2. */
	bool CanLoadSave(ModList const& save_mods, bool ub_active);

	enum class SaveAge { READABLE, OLDER, NEWER };

	/** How the Unfinished Business data of a save compares with the running game.
	 *
	 * The version in the game states of the save decides. Saves from
	 * OLDEST_READABLE_STATE_VERSION to STATE_VERSION are readable, older and
	 * newer ones are not. If the version cannot be read, the version of the mod
	 * in the mod list of the save tells whether the save is older, or newer
	 * than the mod in the running mod list. */
	SaveAge AgeOfSave(SavedGameStates const& save_states, ModList const& save_mods, ModList const& running_mods);

	/** The version of the Unfinished Business data in the game states of a
	 * readable save. A save whose version cannot be read is taken as the oldest
	 * readable one. */
	int32_t StateVersionOf(SavedGameStates const& save_states);

	/** Bring the Unfinished Business data of a loaded game from the version of
	 * its save to the current version, one step after the other.
	 *
	 * Runs after the game states and the NPC scripts of the save are loaded.
	 * A key that a save doesn't have yet needs no step, every reader has a
	 * default for it. A one-time setup that a later version does at a new game
	 * or at a one-time trigger, and whose result the save holds outside ub.*
	 * (profiles, facts, quests, dealer stock, events, placements of NPCs), does
	 * need a step for saves that are past that point. */
	void MigrateLoadedState(int32_t save_version);

	/** Virtual path of a map file of the Unfinished Business campaign. */
	ST::string MapResourcePath(ST::string const& mapName);

	/** Name of the game data file to read instead of the given one.
	 *
	 * Unfinished Business keeps some of its data in files of its own, next to
	 * the files of the same kind that it shares with Jagged Alliance 2, such as
	 * binarydata/ja25prof.dat next to binarydata/prof.dat. The names compare
	 * without regard to case. Without Unfinished Business, and for every other
	 * file, the name stays. */
	ST::string DataFile(ST::string const& name, bool ub_active);

	/** Enrico's background file in the laptop's files: the file with its
	 * texts, how many clauses of 400 characters it has, the map on its first
	 * page and whether pages 4 and 5 show the pictures of Enrico's son and of
	 * his wedding. Unfinished Business has 39 clauses in ris25.edt and the map
	 * of Tracona, without the pictures (Laptop/files.c of the original). */
	struct EnricoFile
	{
		ST::string  text;
		size_t      clauses;
		char const* map;
		bool        family_pictures;
	};
	EnricoFile EnricoBackgroundFile(bool ub_active);

	/** The mercs that Unfinished Business adds to M.E.R.C., in profile slots
	 * that Jagged Alliance 2 gives to Carlos and Ira. */
	constexpr UINT8 GASTON = 58;
	constexpr UINT8 STOGIE = 59;

	/** Biggens, in the profile slot of Devin. He takes a one-time fee, no
	 * daily salary. */
	constexpr UINT8 BIGGENS = 61;

	/** Manuel, in the profile slot of Dimitri, and Tex, in the one of Slay */
	constexpr UINT8 MANUEL = 60;
	constexpr UINT8 TEX = 64;

	/** The fourth voice for men on the I.M.P. site, which Unfinished Business
	 * adds. Its speech and battle sounds are named after profile 57. */
	constexpr UINT8 IMP_VOICE_4 = 57;

	/** Does a battle sound of the given voice come from the old recordings,
	 * the files ending in _1? Unfinished Business recorded the six I.M.P.
	 * voices of Jagged Alliance 2, 51 to 56, anew and plays their old
	 * recordings half of the time. roll is a Random(100). */
	bool PlaysOldBattleSound(UINT8 voice, UINT32 roll);

	/** Does a merc with the given voice say that he is under heavy fire?
	 * The new voice of Unfinished Business has no such quote. */
	bool SaysUnderHeavyFire(UINT8 voice, bool ub_active);

	/** Can the merc be dismissed? In Unfinished Business nobody leaves the
	 * team from map column 14 on, in or past the tunnels, on every level. */
	bool CanMercLeaveTeam(SOLDIERTYPE const&);

	/** Is the merc dismissed on the way? Only Unfinished Business lets the
	 * player dismiss a merc who hasn't arrived. */
	bool IsDismissedBeforeArrival(SOLDIERTYPE const&);

	/** The one-time fee of the merc, which the map and personnel show:
	 * the profile for the player's own character, the weekly salary for
	 * A.I.M. and M.E.R.C., the salary for everybody else. */
	INT32 FeeOf(SOLDIERTYPE const&);
}
