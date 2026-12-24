#pragma once

#include "GameSettings.h"
#include "Input.h"
#include "JA2Types.h"
#include "ScreenIDs.h"

#include <string_theory/string>

#include <vector>

/** Steps that several self tests share. See SelfTest.h, only for builds with unit tests. */
namespace SelfTest
{
	/** More mercs than there are crash site tiles */
	constexpr int NUM_HIRED = 8;

	void StartNewGame(int difficulty = DIF_LEVEL_EASY, bool sci_fi = false);

	/** Hire mercs of A.I.M., from the first profile up to but not including the last. */
	void HireMercs(int first, int last, int days = 7);

	void CheckProgress(int expected);

	/** The squad of a new game has arrived: at the crash site in Unfinished
	 * Business, by helicopter in Jagged Alliance 2. */
	void CheckArrival(int mercs = NUM_HIRED);

	/** The quest to destroy the missiles runs in Unfinished Business only.
	 * Jagged Alliance 2 has no quest 23, no fact 422 and no state of
	 * Unfinished Business. */
	void CheckMainQuest();

	/** What the data hold as the video of the helicopter crash of Unfinished
	 * Business: tools/selftest.sh puts a broken file there for most tests,
	 * the test clip for helicrash. With the test clip, SPACE starts the time
	 * compression, is released on the intro screen and pressed once more
	 * there to stop the video after 700 ms. In touch mode a tap on the
	 * button of the map that compresses the time more starts the flight, and
	 * a tap on the intro screen stops the video. */
	enum class HeliCrashVideo { Broken, TestClip };

	/** Let the squad of a new game arrive, starting in the map screen. In
	 * Unfinished Business the intro screen comes once on the way, and plays
	 * the video of the crash if it is there, and the squad lies on the
	 * ground until everybody is up. Then the test closes the message about
	 * the antenna (in touch mode with a tap on OK), skips the lines of
	 * Jerry's talk and lets the time pass to "brr, it's cold". Before that,
	 * Jerry's talk on the map is skipped, unless he has greeted the squad
	 * and heads off at the next try to go. Returns true once the given
	 * number of mercs has arrived as it should, and is ready for the next
	 * new game of the test then. */
	bool Land(HeliCrashVideo video = HeliCrashVideo::Broken, int mercs = NUM_HIRED);
	/** In Unfinished Business, let Jerry's talk on the map before the flight
	 * count as over: he has greeted the player and is ready to go. For the
	 * tests that are not about it. With more than 6 mercs he still refuses,
	 * and Land() goes without him. */
	void SkipJerrysMapTalk();

	/** Fails the test in touch mode (SelfTest::IsTouchOnly()) */
	void PressKey(SDL_Keycode key, SDL_Keymod mod = SDL_KMOD_NONE);

	/** Has the given screen been shown without interruption for some frames? */
	bool IsSettledIn(ScreenID screen);

	/** The talk menu is open and waits for the player. In touch mode its
	 * entries can be tapped. */
	bool TalkMenuWaits();

	/** The talk and what comes after it are over, the tactical view is back
	 * and waits for the player. Closes a talk menu that waits and stops a
	 * face that still talks. */
	bool TalkIsOver();

	/** Clicks the subtitle of the line being said in the talk menu, as a
	 * player does to skip it, in touch mode with a tap. Without sound a line
	 * lasts as long as its subtitle is long. */
	void SkipLine();

	/** Moves the pointer onto the entry of the talk menu and clicks it, as
	 * the mouse system does. In touch mode a tap on the entry. */
	void ClickTalkMenu(unsigned entry);

	/** Select the merc of the profile once he can be, after the helicopter
	 * of Jagged Alliance 2 has dropped him. Returns true once he is
	 * selected. */
	bool SelectMerc(ProfileID, int& frames);

	/** The character, alive in the loaded sector and not on the team */
	SOLDIERTYPE* CharacterOnMap(UINT8 profile);

	/** The character stands in the loaded sector, which his profile has,
	 * alive and not on the team */
	void CheckCharacterOnMap(UINT8 profile, ST::string const& who);

	/** An entry of the finances */
	struct FinanceRecord { UINT8 code; UINT8 second_code; INT32 amount; };
	constexpr UINT32 FINANCE_RECORD_SIZE = 1 + 1 + 4 + 4 + 4;
	/** The balance in front of the entries */
	constexpr UINT32 FINANCE_HEADER_SIZE = 4;

	/** The size of the finances, to find the records that come later */
	UINT32 FinanceFileSize();

	/** The entries of the finances from the given size of the file on */
	std::vector<FinanceRecord> FinanceRecordsSince(UINT32 size);
}
