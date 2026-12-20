#pragma once

/** The self test of the items. See SelfTest.h, only for builds with unit
 * tests. */
namespace SelfTest
{
	/** Unfinished Business has the items of the original, with its numbers,
	 * values, names and images, and the item rules of its patches that need no
	 * game, Jagged Alliance 2 its own. Returns true at the end. */
	bool ItemsStep();

	/** Mercs fire the guns of Unfinished Business at the numbers of creature
	 * attacks and the flamethrower of Jagged Alliance 2 as ordinary guns.
	 * Jagged Alliance 2 keeps its creature attacks and the flamethrower.
	 * Also the item rules that need a game: the canteen of Che Guevara, no
	 * knives and miscellaneous items for enemies. Returns true at the end. */
	bool ShootingStep();
}
