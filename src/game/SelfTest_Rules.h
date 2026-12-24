#pragma once

/** The self test of the rules that Unfinished Business changes. See
 * SelfTest.h, only for builds with unit tests. */
namespace SelfTest
{
	/** After the landing: a killed civilian costs the mercs as much morale as
	 * a strategic change of -1 in Unfinished Business, of -5 in Jagged
	 * Alliance 2. Camouflage wears off by 3 per hour (2 in Jagged Alliance
	 * 2), with a message when it is gone. A hostile civilian with a rock in
	 * his hand would throw it in Unfinished Business: the AI expects 100 of a
	 * throw from 6 tiles, 10 from 3. In Jagged Alliance 2 he has nothing to
	 * throw, as before. Without a rock no civilian has anything to throw.
	 * Called once per frame, returns true at the end. */
	bool RulesStep();

	/** Unfinished Business: a sector the player has liberated drops the
	 * detailed placements of the enemy team when the enemies come back
	 * (PATCH127), the enemies stand there with the basic placements. A
	 * sector never liberated keeps them. Jagged Alliance 2 has nothing to
	 * check. Called once per frame, returns true at the end. */
	bool DetailPlacementsStep();
}
