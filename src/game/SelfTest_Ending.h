#pragma once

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
}
