#pragma once

/** The self test of the characters that Unfinished Business puts into profile
 * slots of Jagged Alliance 2. See SelfTest.h, only for builds with unit tests. */
namespace SelfTest
{
	/** The rules that Jagged Alliance 2 has for the characters of some profile
	 * slots don't touch the characters of Unfinished Business in these slots.
	 * Biggens (61) is not set up to move around like Devin, and he doesn't
	 * leave the team when he has learned to hate a merc. Tex (64) has no
	 * contract like Slay and doesn't leave the team one day. When John Kulba
	 * (62) is on the team, nothing of the robot of Jagged Alliance 2 happens.
	 * The things Morris (75) carries are not shown when he dies, unlike the
	 * things of Deidranna. The tables of quotes per profile hold the values of
	 * the original for Gaston, Stogie, Biggens and Tex. In Jagged Alliance 2
	 * all of these rules still hold for Devin, Slay, the robot and Deidranna,
	 * and Carlos, Ira, Devin and Slay keep their values. Called once per frame,
	 * returns true at the end. */
	bool CharactersStep();
}
