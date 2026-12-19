#pragma once

/** The self tests of the attacks of the strategic AI of Unfinished Business.
 * See SelfTest.h, only for builds with unit tests. */
namespace SelfTest
{
	/** The squad takes H8 and waits there. The enemies attack from H9, and later
	 * they take the empty sector back and seek the squad when it returns. In
	 * Jagged Alliance 2 nothing of this happens. Called once per frame, returns
	 * true at the end. */
	bool CounterattackStep();

	/** An attack while all mercs are on their way is dropped. */
	bool AttackWhileTravellingStep();

	/** A game saved while the attackers are on their way goes on as before. */
	bool AttackSaveLoadStep();

	/** If nobody can stand on the tile of the attack, the attackers come from the edge. */
	bool AttackFromTheEdgeStep();

	/** Nobody attacks I11 when it is the furthest sector of the player. */
	bool QuietFrontStep();
}
