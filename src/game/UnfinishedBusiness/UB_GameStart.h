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
	 * 12: With the crash at the landing, Jerry's talks and the broken laptop.
	 * 13: With the mails and gifts that follow quest 24, Betty's bloodcats
	 *     (fact 420) and Raul's musket.
	 * 14: With Manuel and Tex on their sectors, Biggens' fee and bombs.
	 * 15: With the quotes of the mercs, Morris' talk and Jerry gone from H7
	 *     once left.
	 *
	 * From 11 on, saves stay readable: a later version comes with a step of
	 * UB::MigrateLoadedState() and a default for each new key. */
	constexpr int32_t STATE_VERSION = 15;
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

	/** How long the mercs lie on the ground after the crash, in milliseconds,
	 * as in the original (Merc Hiring.c). The first six go to the squad, the
	 * seventh belongs to Jerry. */
	constexpr UINT16 GET_UP_DELAYS[] = {1300, 2000, 2750, 3400, 4160, 4700, 5630};
	constexpr size_t NUM_SQUAD_GET_UP_DELAYS = 6;

	/** The mercs who lie on the ground after the crash, by profile number:
	 * the milliseconds until they get up, or GETTING_UP while they say why on
	 * the way up. Without the key, or with an empty map, nobody lies there. */
	constexpr char CRASH_SCENE_KEY[] = "ub.crash.getup";
	constexpr int32_t GETTING_UP = -1;

	/** Jerry, the pilot, lies on this tile after the crash and gets up after
	 * the squad, GET_UP_DELAYS[6] + 800 + Random(400) ms after the landing
	 * (UpdateJerryMiloInInitialSector of the original). Getting up he breaks
	 * the antenna of the laptop. */
	constexpr ProfileID JERRY = 76;
	constexpr INT16 JERRY_GRIDNO = 15109;
	constexpr char ANTENNA_SOUND[] = "sounds/metal antenna crunch.wav";
	/** Seconds of the game clock between the last one getting up and the
	 * message that the antenna is broken */
	constexpr UINT32 TRANSMITTER_MESSAGE_DELAY = 4;

	/** What has happened since Jerry got up. Without the key, as in Jagged
	 * Alliance 2 and in a game saved before the crash, it is None. */
	enum class JerryTalk : int32_t
	{
		None = 0,
		/** Everybody is up, the message about the antenna comes */
		Waiting = 1,
		/** The message is due, in the tactical view of H7 with Jerry there,
		 * after any battle. Elsewhere the talk ends without it. */
		Message = 2,
		/** The player has read it, Jerry and the mercs talk (actions 301 and 302) */
		Talking = 3,
		Done = 4
	};
	constexpr char JERRY_TALK_KEY[] = "ub.crash.jerry";
	/** Milliseconds of the clock of the program in which nothing of Jerry's
	 * talk goes on before it ends anyway: his records were cut off. */
	constexpr UINT32 JERRY_TALK_TIMEOUT = 3000;
	JerryTalk GetJerryTalk();
	void SetJerryTalk(JerryTalk);

	/** Is the message about the antenna or the talk after it still to come? */
	bool IsJerryTalkPending();

	/** The time for the message about the antenna has come (the delayed
	 * quote DQ_JERRY_BROKE_TRANSMITTER). The tactical view shows it, if the
	 * squad is still with Jerry in H7; else the talk ends at once without a
	 * word, the laptop stays broken. */
	void JerryBrokeTransmitter();

	/** The delays for a squad of the given size, drawn as the original draws
	 * them: the first six of GET_UP_DELAYS in random order, then 1000 to
	 * 2999 ms for everybody who comes after that. */
	std::vector<UINT32> PickGetUpDelays(size_t mercs);

	/** Start playing at the crash site, once the squad has arrived there.
	 * Takes the place of the helicopter flight. The mercs lie on the ground,
	 * hurt and out of breath, and the interface stays locked until all of
	 * them have got up. */
	void BeginAtCrashSite();

	/** Is the merc lying on the ground after the crash, or saying why on the
	 * way up? The ordinary rules don't let such a merc get up. */
	bool IsLyingAfterCrash(SOLDIERTYPE const&);

	/** Are mercs still lying on the ground after the crash? */
	bool IsCrashSceneRunning();

	/** Let the mercs get up after the crash, one after the other, and keep
	 * the interface locked until all of them are up. Call it once per frame
	 * of the tactical view while Unfinished Business is active. */
	void HandleCrashScene();

	/** A game has been loaded. If mercs were lying on the ground after the
	 * crash, they lie on the ground again, and a merc who was already saying
	 * why gets up at once. If not, a lock of the interface that the scene of
	 * the game before had left ends. Jerry's talk ends if it was going on,
	 * and without a word if its message was due away from him. Call it once
	 * the loaded sector is set up while Unfinished Business is active. */
	void ResumeCrashSceneAfterLoad();

	/** Jerry comes to his tile at the crash site through his profile, when
	 * the squad lands. InitJerryMiloInfo of the original. */
	void PlaceJerryAtCrashSite();

	/** Set up the Unfinished Business data in the game states of a new game. */
	void InitNewGameState();
}
