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

	/** Let the squad of a new game arrive, starting in the map screen.
	 * Returns true once it has arrived as it should. */
	bool Land();

	void PressKey(SDL_Keycode key, SDL_Keymod mod = SDL_KMOD_NONE);

	/** Has the given screen been shown without interruption for some frames? */
	bool IsSettledIn(ScreenID screen);
}
