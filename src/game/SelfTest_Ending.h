#pragma once

#include "JA2Types.h"

/** The self tests of the end of Unfinished Business in L15-3. See SelfTest.h,
 * only for builds with unit tests. */
namespace SelfTest
{
	/** Morris (profile 75) stands on 14752 in L15-3 and carries his note,
	 * item 336, whose graphics and name come from the data of Unfinished
	 * Business. He keeps exactly one after saving and loading and when the
	 * squad enters L15-3 again. When a merc kills him, the note lies on his
	 * tile where the squad sees it, also after saving and loading, and the
	 * death of profile 75 neither starts the end of Jagged Alliance 2 nor
	 * changes the morale of the mercs. In Jagged Alliance 2 there is no item
	 * 336 and profile 75 stays where it is. Called once per frame, returns
	 * true at the end. */
	bool MorrisStep();

	/** A merc picks up Morris' note from the ground in L15-3. Before, the
	 * switch of the missiles on 15231 is hidden and trapped and the control
	 * panel is closed. A message tells what the note says, and once it is
	 * closed the switch shows without its trap and the panel is open. It stays
	 * so after saving and loading and when the squad enters L15-3 again. When
	 * the note goes on to another merc, is dropped and picked up again, there
	 * is no other message. In Jagged Alliance 2 an item placed into a pocket
	 * shows no message. Called once per frame, returns true at the end. */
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
