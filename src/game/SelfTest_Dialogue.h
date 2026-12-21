#pragma once

/** The self test of the scripts of the characters. See SelfTest.h, only for
 * builds with unit tests. */
namespace SelfTest
{
	/** With Unfinished Business the scripts keep its facts 400-431, also after
	 * saving and loading: Rudy's record 7 can only come while the fan has not
	 * been stopped (fact 422). Fact 402 (Tex is in Betty's store) is set at the
	 * start of a game, the facts of the import of a game of Jagged Alliance 2
	 * are not, and quest 26 exists. Action 304 sets fact 413, the other
	 * actions 301-309 change nothing yet. In a conversation with Betty, Buy/Sell
	 * brings her record 14, which starts quest 25 and opens her trade screen
	 * (action 310). With fact 413 set, the player's own character, who stands
	 * next to Betty, says something about her when the player leaves the
	 * trade screen. A delayed quote (event 80) comes at its time, also after
	 * saving and loading in between. The actions of Jagged Alliance 2 that the
	 * scripts of Unfinished Business use stay with Jagged Alliance 2.
	 * Without Unfinished Business the scripts have no facts
	 * above 368, fact 402 is not set and action 304 does nothing. Called once
	 * per frame, returns true at the end. */
	bool DialogueStep();
}
