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

	/** The squad stays at the crash site after the landing. At 7:10 some of the
	 * enemies of H8 attack it. After the battle nobody tells of someone else
	 * at the crash site, where Jerry stands. Jagged Alliance 2 has no such
	 * attack. */
	bool StartSectorAttackStep();

	/** The squad leaves the crash site before 7:10: no attack. */
	bool StartSectorAttackWhileTravellingStep();

	/** The attackers of 7:10 arrive at the crash site while a merc hands
	 * Raul something and another one walks up to Betty to talk. The merc
	 * warns of them and finishes giving, the trade screen does not open, the
	 * merc keeps the thing, both are free to act, and the prebattle
	 * interface comes up. Betty's talk menu opens during the warning, a
	 * click on Buy/Sell opens no trade screen, and the prebattle interface
	 * closes the menu. Only with Unfinished Business. */
	bool TradeBeforeBattleStep();

	/** Nobody attacks I11 when it is the furthest sector of the player. */
	bool QuietFrontStep();
}
