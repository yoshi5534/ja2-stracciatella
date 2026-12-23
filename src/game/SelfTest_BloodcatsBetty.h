#pragma once

/** The self test of the bloodcats at Betty's in Unfinished Business. See
 * SelfTest.h, only for builds with unit tests. */
namespace SelfTest
{
	/** A bloodcat that dies in the landing sector changes nothing. The
	 * squad enters I10, whose map has the bloodcats of the strategic map,
	 * quest 25 runs as Betty's record 14 starts it, Tex joins there. The
	 * bloodcats die one after the other: only the last one brings fact 420,
	 * Betty's first aid kits and medikits, and the quote of a merc with the
	 * quotes of Unfinished Business who is not Tex, never Tex in 20 more
	 * tries with him and one other such merc. A day later Betty still has the
	 * goods. Talking to Betty then, her record 15 ends quest 25 with
	 * experience for the squad, the history names the quest of Unfinished
	 * Business, and the game goes on. Without Unfinished Business the dead
	 * bloodcat neither sets fact 420 nor changes the goods of Devin. Called
	 * once per frame, returns true at the end. */
	bool BloodcatsBettyStep();
}
