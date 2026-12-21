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
	 * Without Unfinished Business the squad lands by helicopter and nobody
	 * lies on the ground. Called once per frame, returns true at the end. */
	bool CrashSceneStep();
}
