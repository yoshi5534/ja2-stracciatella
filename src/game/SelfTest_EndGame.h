#pragma once

/** The self test of the end of the campaign, from the switch of the missiles
 * to the main menu. See SelfTest.h, only for builds with unit tests. */
namespace SelfTest
{
	/** What the data holds as the video of the end, intro/missileending.mpg.
	 * tools/selftest.sh puts the file into the data folder of the temporary
	 * home, which comes before any real video. */
	enum class EndingVideoData
	{
		/** A file that is not a video */
		Broken,
		/** No file at all */
		Missing,
		/** The test clip, assets/unittests/video/testclip.mpg */
		TestClip,
	};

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
	 * The end runs twice, the second time from a save. With the test clip the
	 * video plays centred: the first time to its end, the second time SPACE
	 * stops it in its first frame. Without a playable video the end goes on
	 * without one, and the second time SPACE and ESC come on the first frame
	 * of the intro screen. */
	bool EndingStep(EndingVideoData data);
}
