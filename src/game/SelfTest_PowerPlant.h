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
	 * the merc who cuts it. On the action item of the fan the player's
	 * character says something while it stands still, once, and at the
	 * running fan only Manuel near him does. The alarm of the stopped fan
	 * rings every 4 s, with the second ring a merc who is not Biggens
	 * wonders about it, with fact 424 a merc knows it, and after Biggens has
	 * explained it nobody says anything. The sound of the fan plays once
	 * while it runs, in J13 and in J14-1, also after loading and going from
	 * one to the other. In J13 it is silent while the fan stands still, in
	 * J14-1 it plays then as well, as in the original. In Jagged Alliance 2
	 * nothing of this happens. Called once per frame, returns true at the
	 * end. */
	bool FanStep(int difficulty);

	/** The squad blows up the fan of the power plant. The way to the tunnel
	 * J14-1 stays open, also after saving, loading and coming back, and enemies
	 * come into the tunnels J14-1 and K14-1. Into the tunnel where mercs are
	 * they come later and wait at its entrance. Going through, the squad notes
	 * that it blew the fan up, and a merc says something about it 2 s after
	 * the explosion. The sound of the fan is gone with it. In Jagged Alliance
	 * 2 the explosion has only its usual effects. Called once per frame, returns true at the end. */
	bool FanBlastStep(int difficulty);
}
