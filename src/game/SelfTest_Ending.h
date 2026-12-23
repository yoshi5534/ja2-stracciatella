#pragma once

#include "JA2Types.h"

/** The self tests of the end of Unfinished Business in L15-3. See SelfTest.h,
 * only for builds with unit tests. */
namespace SelfTest
{
	/** Morris (profile 75) stands on 14752 in L15-3 and carries his note,
	 * item 336, whose graphics and name come from the data of Unfinished
	 * Business. He keeps exactly one after saving and loading and when the
	 * squad enters L15-3 again. He doesn't greet a squad of mercs of A.I.M.
	 * When a merc kills him, the note lies on his tile where the squad sees
	 * it, also after saving and loading, the mercs of A.I.M. say nothing,
	 * and the death of profile 75 neither starts the end of Jagged Alliance
	 * 2 nor changes the morale of the mercs. In a new game with the player's
	 * own character in the squad, Morris greets it in the talk menu once it
	 * sees him; once the menu is closed that merc answers, the mercs of
	 * A.I.M. don't, Morris says his record 2 and turns hostile, and seeing
	 * him again brings nothing. In turn-based combat Morris hurts the merc,
	 * which is kept in the save, and threatens him in his next turn with his
	 * record 6, once. A merc he hurts and kills before his turn gets no
	 * threat. When Morris dies, the merc says something about it. In Jagged
	 * Alliance 2 there is no item 336, profile 75 stays where it is and
	 * nothing of this happens when a merc sees it or it hurts him, and Mike
	 * greets the mercs of A.I.M. as ever. Called once per frame, returns true
	 * at the end. */
	bool MorrisStep();

	/** A merc picks up Morris' note from the ground in L15-3. Before, the
	 * switch of the missiles on 15231 is hidden and trapped and the control
	 * panel is closed. With only mercs of A.I.M. a message tells after 1 s
	 * what the note says, and once it is closed the switch shows without its
	 * trap and the panel is open, the state of the note being 1 as in stage
	 * 3c. It stays so after saving and loading and when the squad enters
	 * L15-3 again. When the note goes on to another merc, is dropped and
	 * picked up again, there is no other message. In a new game with the
	 * player's own character in the squad, a merc of A.I.M. picks it up: the
	 * player's character asks for it at once and 10 s later again, 3 s in
	 * turn-based combat, the panel stays closed. After saving and loading,
	 * taking it up again brings nothing; given to the player's character, he
	 * reads it out 1 s later, then the panel opens, without a message. In
	 * Jagged Alliance 2 an item placed into a pocket shows no message.
	 * Called once per frame, returns true at the end. */
	bool ControlPanelStep();

	/** The switch on 15231 in L15-3, used as the player does once the
	 * control panel is open, destroys the missiles: quest 23 ends with one
	 * entry in the history, the elevator doors open, the interface is locked,
	 * the mercs run to the nearer of 14268 and 15708, and 2 s of game time
	 * later the end begins. The same in turn-based combat with an enemy in
	 * sight. Pressing it again does nothing. Action 29 does nothing in J13.
	 * The pressure switch on 12068 arms the 16 mines of the corridor once,
	 * not when a merc walks over it again. In Jagged Alliance 2 action 29
	 * does nothing. Called once per frame, returns true at the end. */
	bool MissileSwitchStep();

	/** Nobody but Morris waits for the squad in L15-3 */
	void RemoveEnemiesInL15_3();

	/** The note has been picked up and the control panel is open, as the
	 * test controlpanel shows */
	void OpenControlPanel();

	/** The first merc uses the switch the way the player does: he picks it
	 * up and the player is asked whether to use it. */
	void UseMissileSwitch();

	/** An enemy next to the squad, who sees it and whom it sees, in
	 * turn-based combat */
	SOLDIERTYPE& EnemyInSight();
}
