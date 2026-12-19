#pragma once

/** The self test of the strength of the enemies. See SelfTest.h, only for
 * builds with unit tests. */
namespace SelfTest
{
	/** The squad enters H9, full of elite soldiers, on the given difficulty
	 * level. In Unfinished Business their stats and experience levels are those
	 * of the original game, in Jagged Alliance 2 they are as they always were.
	 * The squad leaves and comes back: the enemies are as they were. Troops the
	 * strategic AI creates keep their stats. Called once per frame, returns
	 * true at the end. */
	bool StrengthStep(int difficulty);
}
