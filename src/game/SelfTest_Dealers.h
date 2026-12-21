#pragma once

/** The self test of the dealers. See SelfTest.h, only for builds with unit tests. */
namespace SelfTest
{
	/** Betty and Raul trade in Unfinished Business with the values and the
	 * goods of the original, in the slots of Devin and Perko, which keep their
	 * own in Jagged Alliance 2. Over several days of upkeep the two follow the
	 * rules of the original: the Barrett of Raul, the goods Betty keeps or
	 * sells only after the bloodcat quest, used goods, no new cash. Called once
	 * per frame, returns true at the end. */
	bool DealersStep();
}
