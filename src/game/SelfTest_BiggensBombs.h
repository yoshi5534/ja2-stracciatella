#pragma once

/** The self test of Biggens' bombs in Unfinished Business. See SelfTest.h,
 * only for builds with unit tests. */
namespace SelfTest
{
	/** With Unfinished Business the squad enters I13: the exits 12422 and
	 * 12423 lead to I13-1, remote bombs with frequency 51 lie by the mine,
	 * and the squad may not take either exit. A merc on the warning item
	 * (action item 26) stops and Biggens says his record 16, once. Biggens
	 * on 15621 with his record 15 (action 305) sets off the bombs: the
	 * entrance collapses, the exits are gone and rubble lies on 12745, also
	 * after leaving and entering I13 and after saving and loading; the map
	 * temp file of I13 removes both exits (SLM_REMOVE_EXIT_GRID). In I13-1
	 * the exit on 12897 is gone and the tunnel ends in the decorations 5 and
	 * 6, also after saving and loading there. A second explosion changes
	 * nothing. From the save before: a merc's
	 * explosive on 12421 leaves the entrance standing, and with Biggens on
	 * the team for his fee the squad may take both exits. Without Unfinished
	 * Business I13 has no such lock, action items 25 and 26 do not stop a
	 * merc and the map temp file has no entry of type 22. Called once per
	 * frame, returns true at the end. */
	bool BiggensBombsStep();
}
