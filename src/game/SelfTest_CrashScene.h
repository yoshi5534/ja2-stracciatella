#pragma once

/** The self test of the crash at the start of Unfinished Business. See
 * SelfTest.h, only for builds with unit tests. */
namespace SelfTest
{
	/** After the video of the crash the mercs lie on the ground in H7, on the
	 * tiles of the original, hurt by 3 to 7 points, out of breath and without
	 * action points. They get up one after the other, after the delays of the
	 * original, the player's own character says why on the way up, and the
	 * interface stays locked until all of them stand. A game saved in the
	 * middle of it goes on after loading, also when an enemy turns up: nobody
	 * stays on the ground. The interface is free once everybody stands, also
	 * in a game without the crash loaded in the middle of it, and the keys of
	 * the map, saving, loading and the options do nothing while it is locked. "Brr, it's cold" only comes in H7 on the surface.
	 * Jerry lies on tile 15109, unhurt, and gets up after the squad, 6430 to
	 * 6829 ms after the landing; the antenna crunches under him, quest 24
	 * runs from the landing on. 4 seconds after the last one got up a
	 * message says that the antenna is broken. Once the player has read it,
	 * Jerry talks (record 10, action 301), the player's own character says
	 * something about the crash, Jerry answers (record 11, action 302), one
	 * merc finds it a lame excuse and another one is going to say in 15
	 * seconds that it is cold. A game saved during this talk ends it at
	 * once after loading. Leaving H7 takes Jerry off the map: he is no
	 * longer there when the squad comes back.
	 * Without Unfinished Business the squad lands by helicopter and nobody
	 * lies on the ground. Called once per frame, returns true at the end. */
	bool CrashSceneStep();
}
