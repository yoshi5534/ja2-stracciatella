#pragma once

/** The self tests of a restart with saves of both games in one folder, as on
 * the iPad. tools/selftest.sh runs them as the test restart, in four
 * processes with one home: Jagged Alliance 2 saves, Unfinished Business
 * saves, then each loads in a new process. See SelfTest.h, only for builds
 * with unit tests. */
namespace SelfTest
{
	/** A new game, the squad lands, the game is saved as restart-ub with
	 * Unfinished Business, else as restart-ja2. Then a tap on Save of the
	 * touch bar writes the quick save of this game (UBQuickSave or
	 * QuickSave) and leaves that of the other game as it was. Called once
	 * per frame, returns true at the end. */
	bool RestartSaveStep();

	/** A new process in the main menu loads the save of the other game
	 * first, which is refused with the message of GetLoadRefusal(), and the
	 * game stays where it was; then its own. In touch mode both go through
	 * the load screen as a player on the iPad does: a tap on Load Game in
	 * the main menu, on the slot, on the button to load and on OK of the
	 * message. The loaded game goes on for an hour of game time and can be
	 * saved as restart-ub-2 or restart-ja2-2. At last a tap on Load of the
	 * touch bar and on Yes loads the quick save of this game. Called once
	 * per frame, returns true at the end. */
	bool RestartLoadStep();
}
