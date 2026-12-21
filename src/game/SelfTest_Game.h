#pragma once

#include "GameSettings.h"
#include "Input.h"
#include "ScreenIDs.h"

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
	void CheckArrival();

	/** What the data hold as the video of the helicopter crash of Unfinished
	 * Business: tools/selftest.sh puts a broken file there for most tests,
	 * the test clip for helicrash. With the test clip, SPACE starts the time
	 * compression, is released on the intro screen and pressed once more
	 * there to stop the video after 700 ms. */
	enum class HeliCrashVideo { Broken, TestClip };

	/** Let the squad of a new game arrive, starting in the map screen. In
	 * Unfinished Business the intro screen comes once on the way, and plays
	 * the video of the crash if it is there, and the squad lies on the
	 * ground until everybody is up. Then the test closes the message about
	 * the antenna, skips the lines of Jerry's talk and lets the time pass to
	 * "brr, it's cold". Returns true once the squad has arrived as it should. */
	bool Land(HeliCrashVideo video = HeliCrashVideo::Broken);

	void PressKey(SDL_Keycode key, SDL_Keymod mod = SDL_KMOD_NONE);

	/** Has the given screen been shown without interruption for some frames? */
	bool IsSettledIn(ScreenID screen);
}
