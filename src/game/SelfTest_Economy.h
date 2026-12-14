#pragma once

/** The self test of money, contracts and the landing zone. See SelfTest.h, only
 * for builds with unit tests. */
namespace SelfTest
{
	/** There is no income, loyalty, militia, Bobby Ray's, insurance, medical
	 * deposit and Skyrider in Unfinished Business, but all of them in Jagged
	 * Alliance 2. Called once per frame, returns true at the end. */
	bool EconomyStep();
}
