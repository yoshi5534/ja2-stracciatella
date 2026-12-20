#pragma once

/** The self tests of the attacks of the strategic AI of Unfinished Business
 * on the complex underground. See SelfTest.h, only for builds with unit tests. */
namespace SelfTest
{
	/** The squad holds K15-1 while the crash site is loaded. The attackers
	 * stand in K15-1 at once, the prebattle interface comes up, and in the
	 * battle they come from above (tile 11443) and seek the mercs. Once the
	 * player owns K15 they come from below to the big door (11739), also
	 * while K15-1 is loaded with an enemy in it. Called once per frame,
	 * returns true at the end. */
	bool AttackK15_1Step();

	/** No attack on L15-2 while the mercs go from one sector to another, it
	 * comes at the check afterwards. The attackers come from the south (17522).
	 * Called once per frame, returns true at the end. */
	bool AttackL15_2Step();

	/** Nobody is in K15-2: its enemies come back without a group, the sectors
	 * on the surface keep theirs, and they seek the squad when it comes.
	 * Called once per frame, returns true at the end. */
	bool AttackUndergroundEmptyStep();

	/** A game saved while the mercs face the attackers in K15-1 goes on with
	 * the same group, the prebattle interface and no group after the battle.
	 * Called once per frame, returns true at the end. */
	bool AttackUndergroundSaveLoadStep();
}
