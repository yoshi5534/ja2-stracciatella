#pragma once

/** The self test of the I.M.P. site. See SelfTest.h, only for builds with unit tests. */
namespace SelfTest
{
	/** A character is made on the I.M.P. site, button by button, and hired.
	 * In Unfinished Business the site asks for the portrait first, then the
	 * voice, the specialties and the attributes, and offers a fourth male
	 * voice; the character starts at level 4 with a Calico 950 in the hand
	 * and no magazine. Jagged Alliance 2 keeps its personality quiz, its
	 * order, its three male voices, level 1 and its pistols. The character
	 * is the same after a savegame. Returns true at the end. */
	bool IMPStep();
}
