#pragma once

/** The self test of the end of the campaign, from the switch of the missiles
 * to the main menu. See SelfTest.h, only for builds with unit tests. */
namespace SelfTest
{
	/** In Unfinished Business the switch in L15-3, used in turn-based combat
	 * with an enemy in sight, ends the campaign. From the switch on nobody
	 * can save and the map stays closed. The screen fades out, no video of
	 * Jagged Alliance 2 plays, and every merc in K15 or L15, on any level,
	 * stands in K16, with K16 loaded and selected on the map. Mercs elsewhere
	 * stay where they are. After 2 s there the credits of Unfinished Business
	 * follow, without the laptop, and ESC leads to the main menu. In Jagged
	 * Alliance 2 the end plays its videos as before, then come its credits
	 * and the main menu. Called once per frame, returns true at the end.
	 *
	 * The end runs twice, the second time from a save. If the video of the
	 * end is there, it plays centred: the first time to its end, the second
	 * time SPACE stops it. Without the video SPACE and ESC come on the first
	 * frame of the intro screen the second time. require_video: the test data
	 * must have the test clip as the video of the end. */
	bool EndingStep(bool require_video);
}
