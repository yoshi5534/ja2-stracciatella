#pragma once

/** The self tests of the power plant J13 of Unfinished Business. See
 * SelfTest.h, only for builds with unit tests. */
namespace SelfTest
{
	/** The squad enters the power plant and fights. The fan stops when the
	 * marked enemies are dead, opens the way to the tunnel J14-1 and runs again
	 * after some turns or when the battle ends. It stops only once in a game,
	 * also after saving and loading. Mercs on their way through it get through,
	 * a merc who stays in it does not get stuck, and when the squad comes back
	 * after going through, the fan runs. The fence gives an electric shock to
	 * the merc who cuts it. In Jagged Alliance 2 nothing of this happens.
	 * Called once per frame, returns true at the end. */
	bool FanStep(int difficulty);
}
