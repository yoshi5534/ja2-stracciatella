#pragma once

/** The self test of the scripts of the characters. See SelfTest.h, only for
 * builds with unit tests. */
namespace SelfTest
{
	/** With Unfinished Business the scripts keep its facts 400-431, also after
	 * saving and loading: Rudy's record 7 can only come while the fan has not
	 * been stopped (fact 422). Fact 402 (Tex is in Betty's store) is set at the
	 * start of a game, the facts of the import of a game of Jagged Alliance 2
	 * are not, and quest 26 exists. Without Unfinished Business the scripts
	 * have no facts above 368 and fact 402 is not set. Called once per frame,
	 * returns true at the end. */
	bool DialogueStep();
}
