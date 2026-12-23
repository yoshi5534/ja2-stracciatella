#pragma once

/** The self test of the quotes of the mercs of Unfinished Business. See
 * SelfTest.h, only for builds with unit tests. */
namespace SelfTest
{
	/** With Unfinished Business a merc with its quotes says something on the
	 * first entry of H9, I9 or H10 (one quote for both), I10 (each of them),
	 * J13 (Manuel or Biggens, if in the sector) and J14-1 (after stopping the
	 * fan, whether the whole team made it), 2 s later through event 80, never
	 * after loading a game. Without such a merc nothing is said and the
	 * sector waits for a later entry. The first enemy in I9 or H10 brings
	 * quote 105 once in a game, from the merc who sees it if he is one of the
	 * first hire, else from another one; without one the usual quote. Five
	 * hours after the player has taken H8 a merc there warns not to wait,
	 * unless enemies are there, H9 is the player's or nobody is there.
	 * The first of the new guns of Unfinished Business that a merc with its
	 * quotes picks up brings his quote about it (one of its own for the
	 * musket), once in a game, also after loading; a merc of A.I.M. leaves
	 * it to a later one. Bought in a trade screen, the gun only counts as
	 * commented on. A battle won in I9, where Manuel waits to be recruited,
	 * brings the box about someone else in the sector 10 s later, once the
	 * mercs are quiet, also after saving and loading in between; not in H7
	 * of Jerry nor once Manuel is on the team. A merc who may not leave the
	 * team in J14-1 says why, with the quote of Unfinished Business if he
	 * has it. Without Unfinished Business entering sectors brings no
	 * delayed quote, the first enemy QUOTE_SEE_ENEMY_VARIATION and item 43
	 * no quote, and a battle won the box of Jagged Alliance 2. Called once
	 * per frame, returns true at the end. */
	bool QuotesStep();
}
