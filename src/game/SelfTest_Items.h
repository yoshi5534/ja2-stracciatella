#pragma once

/** The self test of the items. See SelfTest.h, only for builds with unit
 * tests. */
namespace SelfTest
{
	/** Unfinished Business has the items of the original, with its numbers,
	 * values, names and images, Jagged Alliance 2 its own. Returns true at the
	 * end. */
	bool ItemsStep();

	/** Mercs fire the guns of Unfinished Business at the numbers of creature
	 * attacks and the flamethrower of Jagged Alliance 2 as ordinary guns.
	 * Jagged Alliance 2 keeps its creature attacks and the flamethrower.
	 * Returns true at the end. */
	bool ShootingStep();
}
